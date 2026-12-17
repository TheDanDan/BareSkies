#!/usr/bin/env python3
"""
Generate gen_data and gen_survival C sources and headers from vanilla data.

Usage:
  java -DbundlerMainClass=net.minecraft.data.Main -jar server.jar --reports --server
  npm install --prefix tools
  python tools/gen_data.py <path/to/generated>

The output is committed, so building BareSkies never needs Java or the server jar.
Everything here ends up in flash (const), not RAM.
"""
import json, os, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MC_VERSION = "1.21.8"

# ---- World constants shared with C (keep in sync with config.h) ----
WORLD_MIN_Y = 0
WORLD_HEIGHT = 256
CLOUD_HEIGHT = 16          # vanilla clouds render far *below* the deepest keels: the "sea of clouds"
AMBIENT_LIGHT = 1.0        # blocks stay lit at night; only the sky darkens

# Biomes we send, in registry order. Index == network biome id.
BIOMES = ["sky_meadow", "forest", "cloud_sea", "ember_isle", "cherry_grove",
          "sunlit_highlands", "world_tree", "sky_ruins", "badlands", "crystal_grove",
          "mushroom_fields", "lush_caves", "ice_spikes"]

# Network biome codec. Vanilla entries come from the client's known core pack.
#                     grass     foliage   water     water fog sky       fog
SKY_COLORS = {
    "sky_meadow":      (0xcddd91, 0x62ba79, 0x32d9c8, 0x157c95, 0x75cffa, 0xffefce),
    "cloud_sea":       (0xeaf8fc, 0xcddfff, 0x85cdfa, 0x456dc2, 0x7aafff, 0xf2f7ff),
    "ember_isle":      (0xb85838, 0xec823d, 0xb35444, 0x612527, 0xe48261, 0xf9bb86),
    "sunlit_highlands": (0x67b9df, 0xffce48, 0x408cec, 0x283c99, 0x7691f6, 0xffedba),
    "world_tree":      (0x78aa50, 0x37a577, 0x3aaaa3, 0x185868, 0x73c8d8, 0xd1f0bd),
    "sky_ruins":       (0x96ad75, 0x7a9764, 0x5e9eac, 0x325671, 0x9bbbd5, 0xd7ded3),
    "crystal_grove":   (0xb7a3f0, 0xf4b9ff, 0x8165ef, 0x42209d, 0x9180f6, 0xf7ceff),
}
WOODS = ["oak", "birch", "spruce", "cherry", "dark_oak", "acacia", "jungle"]

# Internal block palette: name -> (C enum name, blockstate selector or None for default)
BLOCKS = [
    ("air", "B_AIR", None),
    ("stone", "B_STONE", None),
    ("grass_block", "B_GRASS", None),
    ("grass_block", "B_GRASS_SNOWY", {"snowy": "true"}),
    ("dirt", "B_DIRT", None),
    ("coarse_dirt", "B_COARSE_DIRT", None),
    ("cobblestone", "B_COBBLESTONE", None),
    ("mossy_cobblestone", "B_MOSSY_COBBLESTONE", None),
    ("andesite", "B_ANDESITE", None),
    ("sand", "B_SAND", None),
    ("sandstone", "B_SANDSTONE", None),
    ("gravel", "B_GRAVEL", None),
    ("clay", "B_CLAY", None),
    ("coal_ore", "B_COAL_ORE", None),
    ("iron_ore", "B_IRON_ORE", None),
    ("copper_ore", "B_COPPER_ORE", None),
    ("gold_ore", "B_GOLD_ORE", None),
    ("diamond_ore", "B_DIAMOND_ORE", None),
    *[(wood + "_log", "B_" + wood.upper() + "_LOG", None) for wood in WOODS],
    *[(wood + "_leaves", "B_" + wood.upper() + "_LEAVES",
       {"distance": "1", "persistent": "true", "waterlogged": "false"}) for wood in WOODS],
    *[(name, "B_" + name.upper(), None) for name in """
        mycelium mushroom_stem red_mushroom_block brown_mushroom_block red_mushroom
        brown_mushroom moss_block azalea flowering_azalea podzol red_sand terracotta
        white_terracotta orange_terracotta red_terracotta yellow_terracotta
        lily_of_the_valley white_wool calcite quartz_block purple_stained_glass
        sea_lantern stone_bricks mossy_stone_bricks cracked_stone_bricks magma_block
    """.split()],
    ("vine", "B_VINE", {"north": "true", "south": "false", "west": "false",
                         "east": "false", "up": "false"}),
    ("glow_lichen", "B_GLOW_LICHEN", {"down": "true", "up": "false", "north": "false",
                                      "east": "false", "west": "false", "south": "false",
                                      "waterlogged": "false"}),
    ("short_grass", "B_SHORT_GRASS", None),
    ("fern", "B_FERN", None),
    ("dandelion", "B_DANDELION", None),
    ("poppy", "B_POPPY", None),
    ("cornflower", "B_CORNFLOWER", None),
    ("azure_bluet", "B_AZURE_BLUET", None),
    ("pink_petals", "B_PINK_PETALS", None),
    ("cactus", "B_CACTUS", None),
    ("dead_bush", "B_DEAD_BUSH", None),
    ("snow", "B_SNOW_LAYER", None),
    ("snow_block", "B_SNOW_BLOCK", None),
    ("ice", "B_ICE", None),
    ("packed_ice", "B_PACKED_ICE", None),
    ("water", "B_WATER", None),
    ("glowstone", "B_GLOWSTONE", None),
    ("netherrack", "B_NETHERRACK", None),
    ("crimson_nylium", "B_CRIMSON_NYLIUM", None),
    ("warped_nylium", "B_WARPED_NYLIUM", None),
    ("crimson_fungus", "B_CRIMSON_FUNGUS", None),
    ("warped_fungus", "B_WARPED_FUNGUS", None),
    ("crimson_roots", "B_CRIMSON_ROOTS", None),
    ("warped_roots", "B_WARPED_ROOTS", None),
    ("soul_sand", "B_SOUL_SAND", None),
    ("soul_soil", "B_SOUL_SOIL", None),
    ("basalt", "B_BASALT", None),
    ("blackstone", "B_BLACKSTONE", None),
    ("nether_quartz_ore", "B_NETHER_QUARTZ_ORE", None),
    ("nether_gold_ore", "B_NETHER_GOLD_ORE", None),
    ("shroomlight", "B_SHROOMLIGHT", None),
    ("crimson_stem", "B_CRIMSON_STEM", None),
    ("warped_stem", "B_WARPED_STEM", None),
    ("nether_wart_block", "B_NETHER_WART_BLOCK", None),
    ("warped_wart_block", "B_WARPED_WART_BLOCK", None),
    ("amethyst_block", "B_AMETHYST", None),
    ("bedrock", "B_BEDROCK", None),
    # Generator v5: strata, undersides and signature resources.
    *[(name, "B_" + name.upper(), None) for name in """
        tuff diorite granite deepslate dripstone_block smooth_basalt rooted_dirt
        pearlescent_froglight ochre_froglight lodestone chiseled_stone_bricks blue_ice
        sponge lapis_ore spore_blossom weeping_vines_plant
    """.split()],
    ("pointed_dripstone", "B_DRIP_TIP", {"thickness": "tip", "vertical_direction": "down",
                                         "waterlogged": "false"}),
    ("pointed_dripstone", "B_DRIP_BODY", {"thickness": "frustum", "vertical_direction": "down",
                                          "waterlogged": "false"}),
    ("hanging_roots", "B_HANGING_ROOTS", {"waterlogged": "false"}),
    ("amethyst_cluster", "B_AMETHYST_CLUSTER", {"facing": "down", "waterlogged": "false"}),
    ("flowering_azalea_leaves", "B_FLOWERING_AZALEA_LEAVES",
     {"distance": "1", "persistent": "true", "waterlogged": "false"}),
    ("azalea_leaves", "B_AZALEA_LEAVES", {"distance": "1", "persistent": "true", "waterlogged": "false"}),
    ("cave_vines", "B_CAVE_VINES", {"age": "0", "berries": "true"}),
    ("cave_vines_plant", "B_CAVE_VINES_PLANT", {"berries": "true"}),
    ("weeping_vines", "B_WEEPING_VINES", {"age": "0"}),
    ("chain", "B_CHAIN", {"axis": "y", "waterlogged": "false"}),
    ("oak_log", "B_OAK_LOG_X", {"axis": "x"}),
    ("oak_log", "B_OAK_LOG_Z", {"axis": "z"}),
]

# Mob variant registries: the client only needs one valid entry each.
VARIANT_REGISTRIES = ["cat_variant", "chicken_variant", "cow_variant", "frog_variant",
                      "painting_variant", "pig_variant", "wolf_sound_variant", "wolf_variant"]


# ---------------- protocol encoders ----------------
def varint(v):
    v &= 0xFFFFFFFF
    out = bytearray()
    while True:
        b = v & 0x7F
        v >>= 7
        if v:
            out.append(b | 0x80)
        else:
            out.append(b)
            return bytes(out)


def mcstr(s):
    b = s.encode("utf-8")
    return varint(len(b)) + b


def packet(pid, payload):
    body = varint(pid) + payload
    return varint(len(body)) + body


# ---------------- network NBT (nameless root compound) ----------------
TAG_END, TAG_BYTE, TAG_INT, TAG_LONG, TAG_FLOAT, TAG_DOUBLE, TAG_STRING, TAG_COMPOUND = 0, 1, 3, 4, 5, 6, 8, 10


def nbt_str(s):
    b = s.encode("utf-8")
    return struct.pack(">H", len(b)) + b


def nbt_compound_body(fields):
    """fields: list of (name, tag, value)"""
    out = bytearray()
    for name, tag, val in fields:
        out.append(tag)
        out += nbt_str(name)
        if tag == TAG_BYTE:
            out += struct.pack(">b", int(val))
        elif tag == TAG_INT:
            out += struct.pack(">i", val)
        elif tag == TAG_LONG:
            out += struct.pack(">q", val)
        elif tag == TAG_FLOAT:
            out += struct.pack(">f", val)
        elif tag == TAG_DOUBLE:
            out += struct.pack(">d", val)
        elif tag == TAG_STRING:
            out += nbt_str(val)
        elif tag == TAG_COMPOUND:
            out += nbt_compound_body(val)
        else:
            raise ValueError(tag)
    out.append(TAG_END)
    return bytes(out)


def nbt_root(fields):
    return bytes([TAG_COMPOUND]) + nbt_compound_body(fields)


def biome_entry(name):
    if name not in SKY_COLORS:
        return name, None
    keys = ("grass_color", "foliage_color", "water_color", "water_fog_color",
            "sky_color", "fog_color")
    return "bareskies:" + name, nbt_root([
        ("has_precipitation", TAG_BYTE, False),
        ("temperature", TAG_FLOAT, 0.8),
        ("downfall", TAG_FLOAT, 0.4),
        ("effects", TAG_COMPOUND, [(k, TAG_INT, v) for k, v in zip(keys, SKY_COLORS[name])]),
    ])


def dimension_type_nbt(src):
    d = dict(src)
    d["min_y"] = WORLD_MIN_Y
    d["height"] = WORLD_HEIGHT
    d["logical_height"] = WORLD_HEIGHT
    d["cloud_height"] = CLOUD_HEIGHT
    d["ambient_light"] = AMBIENT_LIGHT
    msl = d["monster_spawn_light_level"]
    f = [
        ("ambient_light", TAG_FLOAT, d["ambient_light"]),
        ("bed_works", TAG_BYTE, d["bed_works"]),
        ("cloud_height", TAG_INT, d["cloud_height"]),
        ("coordinate_scale", TAG_DOUBLE, d["coordinate_scale"]),
        ("effects", TAG_STRING, d["effects"]),
        ("has_ceiling", TAG_BYTE, d["has_ceiling"]),
        ("has_raids", TAG_BYTE, d["has_raids"]),
        ("has_skylight", TAG_BYTE, d["has_skylight"]),
        ("height", TAG_INT, d["height"]),
        ("infiniburn", TAG_STRING, d["infiniburn"]),
        ("logical_height", TAG_INT, d["logical_height"]),
        ("min_y", TAG_INT, d["min_y"]),
        ("monster_spawn_block_light_limit", TAG_INT, d["monster_spawn_block_light_limit"]),
        ("monster_spawn_light_level", TAG_COMPOUND, [
            ("type", TAG_STRING, msl["type"]),
            ("max_inclusive", TAG_INT, msl["max_inclusive"]),
            ("min_inclusive", TAG_INT, msl["min_inclusive"]),
        ]),
        ("natural", TAG_BYTE, d["natural"]),
        ("piglin_safe", TAG_BYTE, d["piglin_safe"]),
        ("respawn_anchor_works", TAG_BYTE, d["respawn_anchor_works"]),
        ("ultrawarm", TAG_BYTE, d["ultrawarm"]),
    ]
    if "fixed_time" in d:
        f.append(("fixed_time", TAG_LONG, d["fixed_time"]))
    return nbt_root(f)


# ---------------- helpers ----------------
def list_registry(data_dir, reg):
    base = os.path.join(data_dir, "minecraft", reg)
    names = []
    for dp, _, files in os.walk(base):
        for fn in files:
            if fn.endswith(".json"):
                rel = os.path.relpath(os.path.join(dp, fn), base)[:-5].replace("\\", "/")
                names.append(rel)
    return sorted(names)


def registry_packet(reg, entries):
    """entries: list of (name, nbt_bytes_or_None)"""
    p = mcstr("minecraft:" + reg) + varint(len(entries))
    for name, data in entries:
        p += mcstr(name if ":" in name else "minecraft:" + name)
        if data is None:
            p += b"\x00"
        else:
            p += b"\x01" + data
    return packet(0x07, p)


def c_bytes(name, data):
    lines = []
    for i in range(0, len(data), 16):
        lines.append("    " + ", ".join("0x%02x" % b for b in data[i:i + 16]) + ",")
    return "const uint8_t %s[%d] = {\n%s\n};\n" % (name, len(data), "\n".join(lines))


# ---------------- survival gameplay (flash tables) ----------------
def survival_data(gen, regs, blocks, damage, tags):
    items = {k[10:]: v["protocol_id"] for k, v in regs["minecraft:item"]["entries"].items()}
    components = json.load(open(os.path.join(gen, "reports", "items.json")))
    # One row per block, including every orientation and waterlogged variant.
    js = f"console.log(JSON.stringify(require('minecraft-data')('{MC_VERSION}').blocksArray))"
    rows = json.loads(subprocess.check_output(["node", "-e", js], cwd=os.path.join(ROOT, "tools")))
    assert len(rows) == len(blocks)
    names = [w + suffix for w in WOODS for suffix in ["_log", "_planks", "_sapling"]]
    names += """stick apple wheat_seeds crafting_table furnace chest torch ladder coal raw_iron
                raw_copper raw_gold diamond cobblestone dirt stone grass_block""".split()
    materials = [("wooden", 2, 1), ("stone", 4, 2), ("golden", 12, 1),
                 ("iron", 6, 3), ("diamond", 8, 4), ("netherite", 9, 4)]
    kinds = ["pickaxe", "axe", "shovel", "hoe", "sword"]
    tools = []
    for material, speed, tier in materials:
        for kind in kinds:
            name = material + "_" + kind
            names.append(name)
            tools.append((items[name], kinds.index(kind) + 1, 15 if kind == "sword" else speed, tier))
    header = ["// Generated by tools/gen_data.py. Do not edit.", "#pragma once", "#include <stdint.h>",
              f"#define DAMAGE_GENERIC {damage.index('generic')}",
              f"#define DAMAGE_FALL {damage.index('fall')}",
              f"#define DAMAGE_VOID {damage.index('out_of_world')}",
              "#define MENU_CRAFTING %d" % regs["minecraft:menu"]["entries"]["minecraft:crafting"]["protocol_id"]]
    header += [f"#define I_{n.upper()} {items[n]}" for n in names]
    leaves = [b for b in rows if b["name"].endswith("_leaves")]
    first = min(b["minStateId"] for b in leaves)
    last = max(b["maxStateId"] for b in leaves)
    assert last - first + 1 == sum(b["maxStateId"] - b["minStateId"] + 1 for b in leaves)
    header += [f"#define FIRST_LEAF_STATE {first}", f"#define LAST_LEAF_STATE {last}",
               "#define B_CRAFTING_TABLE %d" % next(b["defaultState"] for b in rows if b["name"] == "crafting_table")]
    for name in ("ladder", "vine", "scaffolding", "water", "cave_vines", "cave_vines_plant",
                 "weeping_vines", "weeping_vines_plant"):
        block = next(b for b in rows if b["name"] == name)
        header += [f"#define FIRST_{name.upper()}_STATE {block['minStateId']}",
                   f"#define LAST_{name.upper()}_STATE {block['maxStateId']}"]
    header += ["typedef struct { uint8_t limit, armor_slot; } item_info_t;",
               "typedef struct { uint16_t item; uint8_t kind, speed, tier; } tool_info_t;",
               "typedef struct { uint16_t last_state, drop; int16_t hardness20; uint8_t kind, tier; } mining_info_t;"]
    source = ['// Generated by tools/gen_data.py. Do not edit.', '#include "gen_survival.h"']

    def table(name, ctype, values):
        header.append(f"extern const {ctype} {name}[{len(values)}];")
        source.append(f"const {ctype} {name}[{len(values)}] = {{")
        for i in range(0, len(values), 8):
            source.append("    " + " ".join("{" + ",".join(map(str, row)) + "}," for row in values[i:i+8]))
        source.append("};")

    item_rows = [None] * len(items)
    for n, i in items.items():
        c = components["minecraft:" + n]["components"]
        slot = c.get("minecraft:equippable", {}).get("slot")
        item_rows[i] = (c["minecraft:max_stack_size"], {"head": 5, "chest": 6, "legs": 7, "feet": 8}.get(slot, 0))
    table("ITEM_INFO", "item_info_t", item_rows)
    table("TOOL_INFO", "tool_info_t", tools)

    def block_tag(name):
        path = os.path.join(gen, "data", "minecraft", "tags", "block", name + ".json")
        result = set()
        for value in json.load(open(path))["values"]:
            if value.startswith("#"):
                result.update(block_tag(value[11:]))
            else:
                result.add(value[10:])
        return result

    preferred = {}
    for name in ["mineable/" + k for k in kinds[:-1]] + [
            "incorrect_for_" + m.replace("golden", "gold") + "_tool" for m, _, _ in materials]:
        members = block_tag(name)
        tags["block"][name] = [b["id"] for b in rows if b["name"] in members]
        if name.startswith("mineable/"):
            preferred.update(dict.fromkeys(members, kinds.index(name.split("/")[1]) + 1))
    preferred["cobweb"] = kinds.index("sword") + 1
    drops = dict(stone="cobblestone", grass_block="dirt", coal_ore="coal", iron_ore="raw_iron",
                 copper_ore="raw_copper", gold_ore="raw_gold", diamond_ore="diamond")
    mining = []
    for b in sorted(rows, key=lambda b: b["minStateId"]):
        n = b["name"]
        assert b["maxStateId"] == blocks["minecraft:" + n]["states"][-1]["id"]
        drop = items[drops[n]] if n in drops else (b["drops"] or [0])[0]
        if n.endswith("_leaves"):
            drop = items.get(n[:-7] + "_sapling", 0)
        hardness = round(20 * b["hardness"]) if b["diggable"] and n not in ("water", "lava") else -1
        harvest = b.get("harvestTools")
        tier = min((t for i, _, _, t in tools if str(i) in harvest), default=255) if harvest else 0
        mining.append((b["maxStateId"], drop, hardness, preferred.get(n, 0), tier))
    table("MINING_INFO", "mining_info_t", mining)
    for path, lines in [("include/gen_survival.h", header), ("src/gen_survival.c", source)]:
        with open(os.path.join(ROOT, path), "w", newline="\n") as f:
            f.write("\n".join(lines) + "\n")


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(1)
    gen = sys.argv[1]
    data_dir = os.path.join(gen, "data")
    blocks = json.load(open(os.path.join(gen, "reports", "blocks.json")))
    regs = json.load(open(os.path.join(gen, "reports", "registries.json")))

    # ---- block states ----
    def state_id(name, props):
        e = blocks["minecraft:" + name]
        for s in e["states"]:
            if props is None and s.get("default"):
                return s["id"]
            if props is not None and all(s.get("properties", {}).get(k) == v for k, v in props.items()):
                return s["id"]
        raise KeyError(name, props)

    block_rows = [(enum, name, state_id(name, props)) for name, enum, props in BLOCKS]
    max_state = max(s["id"] for e in blocks.values() for s in e["states"])

    # ---- registries for the configuration phase ----
    reg_packets = b""
    for reg in VARIANT_REGISTRIES:
        names = list_registry(data_dir, reg)
        pick = "temperate" if "temperate" in names else sorted(names, key=len)[0]
        reg_packets += registry_packet(reg, [(pick, None)])
    damage = list_registry(data_dir, "damage_type")
    reg_packets += registry_packet("damage_type", [(n, None) for n in damage])
    # Keep the vanilla client's default for empty chunk sections registered
    # even though none of the islands uses plains.
    reg_packets += registry_packet("worldgen/biome", [biome_entry(n) for n in BIOMES + ["plains"]])
    ow = json.load(open(os.path.join(data_dir, "minecraft", "dimension_type", "overworld.json")))
    reg_packets += registry_packet("dimension_type", [("overworld", dimension_type_nbt(ow))])

    # ---- tags (fluids + a few block tags so tools/physics behave) ----
    fluid_ids = {k.split(":")[1]: v["protocol_id"] for k, v in regs["minecraft:fluid"]["entries"].items()}
    block_reg = {k.split(":")[1]: v["protocol_id"] for k, v in regs["minecraft:block"]["entries"].items()}

    def tagset(names):
        return [block_reg[n] for n in names if n in block_reg]

    tags = {
        "fluid": {
            "water": [fluid_ids["water"], fluid_ids["flowing_water"]],
            "lava": [fluid_ids["lava"], fluid_ids["flowing_lava"]],
        },
        "block": {
            "leaves": tagset([w + "_leaves" for w in WOODS]),
            "logs": tagset([w + "_log" for w in WOODS]),
            "dirt": tagset(["grass_block", "dirt", "coarse_dirt", "mycelium", "moss_block", "podzol"]),
            "climbable": tagset(["ladder", "vine", "cave_vines", "cave_vines_plant",
                                 "weeping_vines", "weeping_vines_plant"]),
        },
    }
    survival_data(gen, regs, blocks, damage, tags)
    tp = varint(len(tags))
    for reg, tl in tags.items():
        tp += mcstr("minecraft:" + reg) + varint(len(tl))
        for tname, ids in tl.items():
            tp += mcstr("minecraft:" + tname) + varint(len(ids)) + b"".join(varint(i) for i in ids)
    tags_packet = packet(0x0D, tp)

    known_packs = packet(0x0E, varint(1) + mcstr("minecraft") + mcstr("core") + mcstr(MC_VERSION))

    # ---- item -> block state (for placing blocks in creative) ----
    items = regs["minecraft:item"]["entries"]
    item_block = []
    for iname, ie in items.items():
        if iname in blocks:
            sid = [s for s in blocks[iname]["states"] if s.get("default")][0]["id"]
            if sid != 0:
                item_block.append((ie["protocol_id"], sid))
    item_block.sort()

    player_type = regs["minecraft:entity_type"]["entries"]["minecraft:player"]["protocol_id"]

    # ---- write header ----
    hdr = [
        "// AUTO-GENERATED by tools/gen_data.py from vanilla %s data. Do not edit." % MC_VERSION,
        "#pragma once",
        "#include <stdint.h>",
        "",
        "#define MC_MAX_STATE_ID %d" % max_state,
        "#define MC_DIRECT_BPE %d   // bits per entry for direct block palettes" % max_state.bit_length(),
        "#define MC_ENTITY_PLAYER %d" % player_type,
        "#define MC_BIOME_COUNT %d  // island biomes, excluding the empty sky default" % len(BIOMES),
        "",
        "// Network biome ids (registry order)",
    ]
    for i, b in enumerate(BIOMES + ["plains"]):
        hdr.append("#define BIOME_%s %d" % (b.upper(), i))
    hdr += ["", "// Block state ids (internal palette)"]
    for enum, name, sid in block_rows:
        hdr.append("#define %-22s %5d  // minecraft:%s" % (enum, sid, name))
    hdr += [
        "",
        "// Pre-framed configuration packets (length-prefixed, ready to send)",
        "extern const uint8_t GEN_KNOWN_PACKS[%d];" % len(known_packs),
        "extern const uint8_t GEN_REGISTRIES[%d];" % len(reg_packets),
        "extern const uint8_t GEN_TAGS[%d];" % len(tags_packet),
        "",
        "// Sorted (item id, block state) pairs",
        "typedef struct { uint16_t item; uint16_t state; } item_block_t;",
        "#define GEN_ITEM_BLOCK_COUNT %d" % len(item_block),
        "extern const item_block_t GEN_ITEM_BLOCK[GEN_ITEM_BLOCK_COUNT];",
        "",
    ]
    open(os.path.join(ROOT, "include", "gen_data.h"), "w", newline="\n").write("\n".join(hdr))

    src = ["// AUTO-GENERATED by tools/gen_data.py. Do not edit.", '#include "gen_data.h"', ""]
    src.append(c_bytes("GEN_KNOWN_PACKS", known_packs))
    src.append(c_bytes("GEN_REGISTRIES", reg_packets))
    src.append(c_bytes("GEN_TAGS", tags_packet))
    src.append("const item_block_t GEN_ITEM_BLOCK[GEN_ITEM_BLOCK_COUNT] = {")
    for i in range(0, len(item_block), 8):
        src.append("    " + " ".join("{%d,%d}," % t for t in item_block[i:i + 8]))
    src.append("};\n")
    open(os.path.join(ROOT, "src", "gen_data.c"), "w", newline="\n").write("\n".join(src))
    print("registries %d B, tags %d B, item->block %d entries, max state %d"
          % (len(reg_packets), len(tags_packet), len(item_block), max_state))


if __name__ == "__main__":
    main()
