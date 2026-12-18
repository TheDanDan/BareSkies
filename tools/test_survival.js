// End-to-end survival test: node test_survival.js [host] [port]
// It mines, places and crafts near spawn, then switches to creative and puts
// every block it touched back, so the world is unchanged afterwards.
const assert = require('node:assert/strict')
const { once } = require('node:events')
const mineflayer = require('mineflayer')
const bot = mineflayer.createBot({
  host: process.argv[2] || '127.0.0.1', port: +(process.argv[3] || 25565),
  username: 'SurvivalTest', version: '1.21.8', auth: 'offline',
  physicsEnabled: false, respawn: false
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
let window, sequence = 1, step = 'join', contents = 0
const touched = [] // [position, original state, item to restore it]
client.on('window_items', packet => { window = packet; contents++ })
const timeout = setTimeout(() => fail('timeout during ' + step), 60000)
let failing = false
function fail (error) {
  if (failing) return
  failing = true
  console.error('FAIL', step, error)
  // Best effort: still put the world back.
  const stop = setTimeout(() => process.exit(1), 10000)
  restore().catch(e => console.error('restore failed', e)).finally(() => { clearTimeout(stop); process.exit(1) })
}
bot.on('error', fail)
bot.on('kicked', fail)

function move (pos, onGround) {
  bot.entity.position.set(pos.x, pos.y, pos.z)
  bot.entity.onGround = onGround
  client.write('position', { x: pos.x, y: pos.y, z: pos.z, flags: { onGround } })
}

function use (pos) {
  client.write('block_place', {
    hand: 0, location: pos, direction: 1, cursorX: 0.5, cursorY: 1, cursorZ: 0.5,
    insideBlock: false, worldBorderHit: false, sequence: sequence++
  })
}

const LOCKED = bot.registry.itemsByName.gray_stained_glass_pane.id
const hashed = s => s && s.itemCount ? { itemId: s.itemId, itemCount: s.itemCount, components: [], removeComponents: [] } : null

async function click (slot, mouseButton = 0, mode = 0) {
  // Omit predictions to exercise resync. Inspect only the server's result.
  const sync = once(client, 'window_items')
  client.write('window_click', {
    windowId: window.windowId, stateId: window.stateId, slot, mouseButton, mode,
    changedSlots: [], cursorItem: null
  })
  await sync
}

// A click with the vanilla client's predictions. A correct server sends nothing back.
function predicted (slot, mouseButton, mode, changes, cursor) {
  client.write('window_click', {
    windowId: window.windowId, stateId: window.stateId, slot, mouseButton, mode,
    changedSlots: Object.entries(changes).map(([location, item]) => ({ location: +location, item: hashed(item) })),
    cursorItem: hashed(cursor)
  })
}

// Read the server's state with a deliberately wrong no-op prediction.
async function resync () {
  const sync = once(client, 'window_items')
  client.write('window_click', {
    windowId: window.windowId, stateId: window.stateId, slot: -1, mouseButton: 0, mode: 0,
    changedSlots: [], cursorItem: { itemId: 1, itemCount: 1, components: [], removeComponents: [] }
  })
  await sync
}

async function chat (command) {
  const reply = once(client, 'system_chat')
  bot.chat(command)
  await reply
}

async function teleported (trigger) {
  const moved = once(bot, 'forcedMove') // after mineflayer confirms the teleport
  trigger()
  await moved
}

let restored = false
async function restore () {
  if (restored || !touched.length) return
  restored = true
  step = 'restore the world'
  const gm = once(client, 'window_items')
  bot.chat('/gamemode creative')
  await gm
  client.write('held_item_slot', { slotId: 0 })
  move(touched[0][0].offset(1.5, 0, 0.5), true) // within reach
  // Clear in reverse order, then put the originals back bottom-up.
  const seen = new Set()
  const blocks = touched.filter(([p]) => !seen.has(p.toString()) && seen.add(p.toString()))
  for (const [pos] of [...blocks].reverse()) {
    if (bot.blockAt(pos)?.name === 'air') continue
    const gone = once(client, 'block_change')
    client.write('block_dig', { status: 0, location: pos, face: 1, sequence: sequence++ })
    await gone
  }
  for (const [pos, state, item] of blocks) {
    if (bot.blockAt(pos)?.stateId === state) continue
    client.write('set_creative_slot', {
      slot: 36, item: { itemCount: 1, itemId: item, addedComponentCount: 0, removedComponentCount: 0, components: [], removeComponents: [] }
    })
    const placed = once(client, 'block_change')
    use(pos) // an air target is replaced in place
    await placed
    assert.equal(bot.blockAt(pos).stateId, state, 'restored ' + pos)
  }
  client.write('set_creative_slot', { slot: 36, item: { itemCount: 0 } })
  const back = once(client, 'window_items')
  bot.chat('/gamemode survival')
  await back
}

async function run () {
  await once(client, 'position')
  await bot.waitForChunksToLoad()
  assert.equal(bot.game.gameMode, 'survival')
  assert.equal(bot.health, 20)
  assert.equal(window.items.length, 46)
  step = 'locked slots'
  for (let slot = 5; slot <= 8; slot++) assert.equal(window.items[slot].itemCount, 0)
  for (let slot = 9; slot < 36; slot++) assert.equal(window.items[slot].itemId, LOCKED, 'slot ' + slot)
  const spawn = bot.entity.position.clone()
  const id = name => bot.registry.itemsByName[name].id
  const count = item => window.items.slice(1).reduce((sum, s) => sum + (s.itemId === item ? s.itemCount : 0), 0)
  const slotOf = item => window.items.findIndex((s, i) => i > 35 && s.itemId === item)
  const emptyHotbar = () => window.items.map((s, i) => i).filter(i => i >= 36 && i < 45 && !window.items[i].itemCount)
  step = 'reject creative slot'
  const rejected = once(client, 'window_items')
  client.write('set_creative_slot', {
    slot: 36, item: { itemCount: 64, itemId: id('diamond'), addedComponentCount: 0, removedComponentCount: 0, components: [], removeComponents: [] }
  })
  await rejected
  assert.equal(count(id('diamond')), 0)

  step = 'find two logs'
  const logs = ['oak', 'spruce', 'birch', 'cherry'].map(w => w + '_log')
  const base = bot.findBlock({
    maxDistance: 55,
    matching: b => logs.includes(b.name),
    useExtraInfo: b => bot.blockAt(b.position.offset(0, 1, 0))?.name === b.name &&
      !logs.includes(bot.blockAt(b.position.offset(0, -1, 0))?.name)
  })
  assert(base, 'no trunk near spawn')
  const wood = id(base.name)
  const planks = id(base.name.replace('_log', '_planks'))
  const pos = base.position
  touched.push([pos, base.stateId, wood], [pos.offset(0, 1, 0), bot.blockAt(pos.offset(0, 1, 0)).stateId, wood])
  move(pos.offset(1.5, 0, 0.5), true)
  step = 'reject early finish'
  const restoredBlock = once(client, 'block_change')
  for (const status of [0, 2]) client.write('block_dig', { status, location: pos, face: 1, sequence: sequence++ })
  assert.equal((await restoredBlock)[0].type, base.stateId)
  assert.equal(count(wood), 0)

  async function harvest (block) {
    step = 'mine ' + block.name
    const sync = once(client, 'window_items')
    await bot.dig(block, 'ignore')
    await sync
    assert.equal(count(wood), 1)
    assert.equal(bot.blockAt(block.position).name, 'air')
    step = 'craft planks'
    const before = count(planks)
    await click(slotOf(wood))
    assert.equal(window.carriedItem.itemId, wood)
    await click(1)
    assert.equal(window.items[0].itemId, planks)
    assert.equal(window.items[0].itemCount, 4)
    await click(0, 0, 1)
    assert.equal(count(planks), before + 4)
    assert.equal(window.items[window.items[44].itemId === id('book') ? 43 : 44].itemId, planks) // shift-crafting fills from the right
    assert.equal(window.items[1].itemCount, 0)
  }
  await harvest(base)
  step = 'verify hashed slot predictions'
  const home = slotOf(planks)
  const predictedStack = {
    itemId: planks, itemCount: 4,
    components: [{ type: 'custom_data', hash: 12345 }], removeComponents: [{ type: 'lore' }]
  }
  const stateId = window.stateId
  const pickup = { windowId: 0, stateId, slot: home, mode: 0, mouseButton: 0 }
  client.write('window_click', {
    ...pickup, changedSlots: [{ location: home, item: null }], cursorItem: predictedStack
  })
  // A correct prediction doesn't need a reply. Deliberately mispredict the
  // placement back into the hotbar and check that the server corrects it.
  const corrected = once(client, 'window_items')
  client.write('window_click', {
    ...pickup, changedSlots: [{ location: home, item: { ...predictedStack, itemCount: 64 } }], cursorItem: null
  })
  await corrected
  assert.equal(window.stateId, stateId + 1)
  assert.equal(window.carriedItem.itemCount, 0)
  assert.equal(count(planks), 4)

  step = 'drag and double-click'
  const plank = n => ({ itemId: planks, itemCount: n })
  const [a, b] = emptyHotbar()
  const before = contents
  predicted(home, 0, 0, { [home]: null }, plank(4))             // pick up 4
  predicted(-999, 4, 5, {}, plank(4))                           // right drag: one each
  predicted(a, 5, 5, {}, plank(4))
  predicted(b, 5, 5, {}, plank(4))
  predicted(-999, 6, 5, { [a]: plank(1), [b]: plank(1) }, plank(2))
  predicted(-999, 0, 5, {}, plank(2))                           // left drag: split evenly
  predicted(a, 1, 5, {}, plank(2))
  predicted(b, 1, 5, {}, plank(2))
  predicted(20, 1, 5, {}, plank(2))                             // locked: skipped
  predicted(0, 1, 5, {}, plank(2))                              // result: skipped
  predicted(-999, 2, 5, { [a]: plank(2), [b]: plank(2) }, null)
  predicted(a, 0, 0, { [a]: null }, plank(2))                   // double-click a
  predicted(a, 0, 6, { [b]: null }, plank(4))
  predicted(home, 0, 0, { [home]: plank(4) }, null)
  await resync()
  assert.equal(contents, before + 1, 'the server agreed with every prediction')
  assert.equal(window.items[home].itemCount, 4)
  assert.equal(count(planks), 4)

  step = 'reject empty slot placement'
  const unchanged = once(client, 'block_change')
  const empty = once(client, 'window_items')
  client.write('held_item_slot', { slotId: emptyHotbar()[0] - 36 })
  use(pos.offset(0, -1, 0))
  assert.equal((await unchanged)[0].type, 0)
  await empty
  assert.equal(count(planks), 4)

  step = 'place planks'
  const placed = once(client, 'window_items')
  client.write('held_item_slot', { slotId: home - 36 })
  use(pos.offset(0, -1, 0))
  await placed
  assert.equal(bot.blockAt(pos).name, base.name.replace('_log', '_planks'))
  assert.equal(count(planks), 3)
  await harvest(bot.blockAt(pos.offset(0, 1, 0)))

  step = 'craft and open table'
  await click(home)
  for (let slot = 1; slot <= 4; slot++) await click(slot, 1)
  await click(home)
  await click(0, 0, 1)
  assert.equal(count(id('crafting_table')), 1)
  client.write('held_item_slot', { slotId: slotOf(id('crafting_table')) - 36 })
  const table = once(client, 'window_items')
  use(pos)
  await table
  assert.equal(count(id('crafting_table')), 0)
  const opened = once(client, 'window_items')
  use(pos.offset(0, 1, 0))
  await opened
  assert.equal(window.windowId, 1)
  for (let slot = 10; slot < 37; slot++) assert.equal(window.items[slot].itemId, LOCKED)
  const inTable = window.items.findIndex((s, i) => i > 36 && s.itemId === planks)
  assert.equal(window.items[inTable].itemCount, 3)
  await click(inTable)
  await click(9)
  const closed = once(client, 'window_items')
  bot.closeWindow(bot.currentWindow)
  await closed
  assert.equal(window.windowId, 0)
  assert.equal(count(planks), 3)

  step = 'fall damage'
  const hit = once(client, 'damage_event')
  const hurt = once(client, 'hurt_animation')
  const health = once(client, 'update_health')
  move(pos.offset(1.5, 11, 0.5), false)
  move(pos.offset(1.5, 0, 0.5), true)
  assert.equal((await health)[0].health, 15) // (11 - 5) * 0.75 -> 5
  assert.equal((await hurt)[0].entityId, bot.entity.id)
  const fall = (await hit)[0].sourceTypeId

  step = 'void return'
  const abyss = once(client, 'damage_event')
  const lost = once(client, 'update_health')
  await teleported(() => move(pos.offset(1.5, -pos.y - 20, 0.5), false))
  assert.notEqual((await abyss)[0].sourceTypeId, fall)
  assert.equal((await lost)[0].health, 12) // 3 health
  const sky = bot.entity.position.clone()
  assert(sky.y > pos.y + 20, 'returned above the islands')
  step = 'no fall damage after the void'
  move(sky.offset(0, -10, 0), false)
  move(sky.offset(0, -32, 0), true) // the ground lies 32 blocks below the return point
  await chat('/seed')
  assert.equal(bot.health, 12)
  step = 'void streak'
  const second = once(client, 'update_health')
  await teleported(() => move(sky.offset(0, -sky.y - 20, 0), false))
  assert.equal((await second)[0].health, 6) // 6 health
  step = 'death and automatic respawn'
  const death = once(client, 'death_combat_event')
  const respawn = once(client, 'respawn')
  const inventory = once(client, 'window_items')
  const spawned = once(client, 'position')
  const settled = once(bot, 'forcedMove')
  move(sky.offset(0, -sky.y - 20, 0), false) // 12 more: lethal
  await Promise.all([death, respawn, spawned, inventory]) // no respawn request needed
  assert.equal(bot.health, 20)
  assert.equal(bot.food, 20)
  assert(bot.entity.position.equals(spawn))
  assert.equal(count(planks), 3)
  await settled

  step = 'gamemode'
  for (const mode of ['creative', 'survival']) {
    const sync = once(client, 'window_items')
    bot.chat('/gamemode ' + mode)
    await sync
    assert.equal(bot.game.gameMode, mode)
    if (mode === 'creative') {
      await teleported(() => move(spawn.offset(0, -spawn.y - 20, 0), false))
      assert(bot.entity.position.y > spawn.y + 20)
      assert.equal(bot.health, 20)
    }
  }
  step = 'drop item and stack'
  client.write('held_item_slot', { slotId: slotOf(planks) - 36 })
  for (const [status, expected] of [[4, 2], [3, 0]]) {
    const sync = once(client, 'window_items')
    client.write('block_dig', { status, location: pos, face: 1, sequence: sequence++ })
    await sync
    assert.equal(count(planks), expected)
  }
  await restore()
  console.log('PASS survival mining, crafting, drag, double-click, table, fall, void, respawn, gamemodes; world restored')
  clearTimeout(timeout)
  bot.quit()
}
run().catch(fail)
