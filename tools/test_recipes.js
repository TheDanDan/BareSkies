// Recipe protocol test: node test_recipes.js [host] [port]
// Run against a fresh world (no story flags). Uses creative mode to stock the
// hotbar, crafts through real window clicks and removes the table it placed.
// Furnace menus belong to the inventory stream and are not covered here.
const assert = require('node:assert/strict')
const fs = require('node:fs')
const path = require('node:path')
const { once } = require('node:events')
const mineflayer = require('mineflayer')
const bot = mineflayer.createBot({
  host: process.argv[2] || '127.0.0.1', port: +(process.argv[3] || 25565),
  username: 'RecipeTest', version: '1.21.8', auth: 'offline', physicsEnabled: false
})
// As in test_bot.js, the client doesn't implement data-less known packs.
const load = bot.registry.loadDimensionCodec.bind(bot.registry)
bot.registry.loadDimensionCodec = codec => {
  if (codec?.entries) {
    codec = { ...codec, entries: codec.entries.filter(e => e.value) }
    if (!codec.entries.length) return
  }
  load(codec)
}

const client = bot._client
let window, step = 'join', sequence = 1
client.on('window_items', packet => { window = packet })
const fail = error => { console.error('FAIL', step, error); process.exit(1) }
const timeout = setTimeout(() => fail('timeout'), 60000)
bot.on('error', fail)
bot.on('kicked', fail)

const id = name => {
  const item = bot.registry.itemsByName[name]
  assert(item, 'unknown item ' + name)
  return item.id
}

// The ids the firmware hand-writes must match the client's registry.
function checkIds () {
  step = 'hand-written item ids'
  const sourceFile = path.join(__dirname, '..', 'src', 'recipes.inc')
  const source = fs.readFileSync(fs.existsSync(sourceFile) ? sourceFile : 'src/recipes.inc', 'utf8')
  const ids = [...source.matchAll(/RI_([A-Z_]+)=(\d+)/g)]
  assert(ids.length >= 15)
  for (const [, name, value] of ids) assert.equal(+value, id(name.toLowerCase()), name)
  // armor() relies on consecutive ids
  for (const metal of ['iron', 'diamond']) {
    const helmet = id(metal + '_helmet')
    ;['chestplate', 'leggings', 'boots'].forEach((part, i) => assert.equal(id(`${metal}_${part}`), helmet + 1 + i))
  }
}

async function sync (send) {
  const reply = once(client, 'window_items')
  send()
  await reply
}
// Omit predictions so that every click is answered with the server's state.
const click = (slot, mouseButton = 0, mode = 0) => sync(() => client.write('window_click', {
  windowId: window.windowId, stateId: window.stateId, slot, mouseButton, mode,
  changedSlots: [], cursorItem: null
}))

const stack = (itemId, itemCount) => itemCount
  ? { itemCount, itemId, addedComponentCount: 0, removedComponentCount: 0, components: [], removeComponents: [] }
  : { itemCount: 0 }
const set = (slot, name, count = 1) =>
  client.write('set_creative_slot', { slot, item: stack(name ? id(name) : 0, name ? count : 0) })
const clearHotbar = () => { for (let i = 0; i < 8; i++) set(36 + i) }

// Lay `cells` (grid index to item name) from hotbar slots into the open grid.
async function lay (cells, hotbar) {
  let n = 0
  for (const [cell, name] of Object.entries(cells)) {
    set(36 + n, name)
    await click(hotbar + n)
    await click(1 + +cell)
    n++
  }
}

// Throw away what a refused recipe left in the grid (Ctrl+Q).
async function sweep (size) {
  for (let cell = 1; cell <= size; cell++) {
    if (window.items[cell].itemCount) await click(cell, 1, 4)
  }
}

async function expect (size, hotbar, cells, name, count = 1) {
  step = `craft ${name || 'nothing'} from ${Object.values(cells)}`
  clearHotbar()
  await lay(cells, hotbar)
  const result = window.items[0]
  if (!name) {
    assert.equal(result.itemCount, 0)
    // Nothing can be taken. The click changes nothing, so claim a cursor the
    // server must correct to get its state back.
    await sync(() => client.write('window_click', {
      windowId: window.windowId, stateId: window.stateId, slot: 0, mouseButton: 0, mode: 0,
      changedSlots: [], cursorItem: { itemId: 1, itemCount: 1, components: [], removeComponents: [] }
    }))
    assert.equal(window.carriedItem.itemCount, 0)
  } else {
    assert.equal(result.itemId, id(name))
    assert.equal(result.itemCount, count)
    await click(0, 0, 1) // shift-craft: fills the hotbar from the right
    assert.equal(window.items[hotbar + 7].itemId, id(name))
    assert.equal(window.items[hotbar + 7].itemCount, count)
    assert.equal(window.items[0].itemCount, 0)
  }
  await sweep(size)
}

async function run () {
  checkIds()
  step = 'join'
  await once(client, 'position')
  const iron = 'iron_ingot'; const copper = 'copper_ingot'
  step = 'creative'
  await sync(() => bot.chat('/gamemode creative'))
  clearHotbar()

  const personal = async (names, result, count) => {
    const cells = {}
    names.forEach((name, i) => { cells[i] = name })
    await expect(4, 36, cells, result, count)
  }
  await personal([iron, iron, iron, 'stone_pickaxe'], 'iron_pickaxe', 1)
  await personal([iron, iron, 'stone_sword'], 'iron_sword', 1)
  await personal([iron, iron, copper, 'stick'], 'fishing_rod', 1)
  await personal(['fishing_rod', 'diamond'], 'warped_fungus_on_a_stick', 1)
  await personal(['pearlescent_froglight', copper, copper, copper], 'wind_charge', 1)
  await personal(['lodestone', iron, iron, iron], 'heavy_core', 1)
  await personal(['apple', 'crimson_fungus'], 'mushroom_stew', 4)
  await personal(['crimson_stem'], 'crimson_planks', 4)
  await personal(['warped_stem'], 'warped_planks', 4)
  // Gated on story flags a fresh world doesn't have.
  await personal([copper, copper, copper, iron], null)
  await personal(['glowstone_dust', copper, copper, copper], null)
  await personal(['fishing_rod', 'glowstone', 'glowstone'], null)

  step = 'open a crafting table'
  clearHotbar()
  set(36, 'crafting_table')
  client.write('held_item_slot', { slotId: 0 })
  const feet = bot.entity.position.floored()
  const ground = feet.offset(2, -1, 0)
  const above = ground.offset(0, 1, 0)
  const use = location => client.write('block_place', {
    hand: 0, location, direction: 1, cursorX: 0.5, cursorY: 1, cursorZ: 0.5,
    insideBlock: false, worldBorderHit: false, sequence: sequence++
  })
  await bot.waitForChunksToLoad()
  // Replace whatever is there, so the table can't depend on the terrain.
  const dig = async location => {
    const gone = once(client, 'block_change')
    client.write('block_dig', { status: 0, location, face: 1, sequence: sequence++ })
    await gone
  }
  if (bot.blockAt(above).name !== 'air') await dig(above)
  const placed = once(client, 'block_change')
  use(above)
  await placed
  const opened = once(client, 'open_window')
  use(above)
  await opened
  await once(client, 'window_items')
  await expect(9, 37, { 0: iron, 1: iron, 2: iron, 3: iron, 5: iron }, 'iron_helmet')
  await expect(9, 37, { 0: 'diamond', 2: 'diamond', 3: 'diamond', 4: 'diamond', 5: 'diamond', 6: 'diamond', 7: 'diamond', 8: 'diamond' }, 'diamond_chestplate')
  await expect(9, 37, { 0: iron, 1: iron, 2: iron, 4: 'stick', 7: 'stick' }, 'iron_pickaxe')
  await expect(9, 37, { 1: 'diamond', 4: 'diamond', 7: 'stick' }, 'diamond_sword')
  client.write('close_window', { windowId: window.windowId })
  await dig(above)

  step = 'leave survival empty handed'
  clearHotbar()
  await sync(() => bot.chat('/gamemode survival'))
  clearTimeout(timeout)
  console.log('PASS recipes over the protocol')
  process.exit(0)
}
run().catch(fail)
