// Run against a fresh PC world: node test_survival.js [host] [port]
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
let window, sequence = 1, step = 'join'
client.on('window_items', packet => { window = packet })
const timeout = setTimeout(() => fail('timeout during ' + step), 30000)
function fail (error) {
  console.error('FAIL', step, error)
  process.exit(1)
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

async function click (slot, mouseButton = 0, mode = 0) {
  // Omit predictions to exercise resync. Inspect only the server's result.
  const sync = once(client, 'window_items')
  client.write('window_click', {
    windowId: window.windowId, stateId: window.stateId, slot, mouseButton, mode,
    changedSlots: [], cursorItem: null
  })
  await sync
}

async function run () {
  await once(client, 'position')
  await bot.waitForChunksToLoad()
  assert.equal(bot.game.gameMode, 'survival')
  assert.equal(bot.health, 20)
  assert.equal(window.items.length, 46)
  const spawn = bot.entity.position.clone()
  const id = name => bot.registry.itemsByName[name].id
  const count = item => window.items.slice(9).reduce((sum, s) => sum + (s.itemId === item ? s.itemCount : 0), 0)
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
  move(pos.offset(1.5, 0, 0.5), true)
  step = 'reject early finish'
  const restored = once(client, 'block_change')
  for (const status of [0, 2]) client.write('block_dig', { status, location: pos, face: 1, sequence: sequence++ })
  assert.equal((await restored)[0].type, base.stateId)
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
    await click(window.items.findIndex(s => s.itemId === wood))
    assert.equal(window.carriedItem.itemId, wood)
    await click(1)
    assert.equal(window.items[0].itemId, planks)
    assert.equal(window.items[0].itemCount, 4)
    await click(0, 0, 1)
    assert.equal(count(planks), before + 4)
    assert.equal(window.items[1].itemCount, 0)
  }
  await harvest(base)
  step = 'verify hashed slot predictions'
  const predicted = {
    itemId: planks, itemCount: 4,
    components: [{ type: 'custom_data', hash: 12345 }], removeComponents: [{ type: 'lore' }]
  }
  const stateId = window.stateId
  const pickup = { windowId: 0, stateId, slot: 36, mode: 0, mouseButton: 0 }
  client.write('window_click', {
    ...pickup, changedSlots: [{ location: 36, item: null }], cursorItem: predicted
  })
  // A correct prediction doesn't need a reply. Deliberately mispredict the
  // placement back into the hotbar and check that the server corrects it.
  const corrected = once(client, 'window_items')
  client.write('window_click', {
    ...pickup, changedSlots: [{ location: 36, item: { ...predicted, itemCount: 64 } }], cursorItem: null
  })
  await corrected
  assert.equal(window.stateId, stateId + 1)
  assert.equal(window.carriedItem.itemCount, 0)
  assert.equal(count(planks), 4)
  await click(36, 0, 5)
  assert.equal(count(planks), 4)

  step = 'reject empty slot placement'
  const unchanged = once(client, 'block_change')
  const empty = once(client, 'window_items')
  client.write('held_item_slot', { slotId: 1 })
  use(pos.offset(0, -1, 0))
  assert.equal((await unchanged)[0].type, 0)
  await empty
  assert.equal(count(planks), 4)

  step = 'place planks'
  const placed = once(client, 'window_items')
  client.write('held_item_slot', { slotId: 0 })
  use(pos.offset(0, -1, 0))
  await placed
  assert.equal(bot.blockAt(pos).name, base.name.replace('_log', '_planks'))
  assert.equal(count(planks), 3)
  await harvest(bot.blockAt(pos.offset(0, 1, 0)))

  step = 'craft and open table'
  await click(36)
  for (let slot = 1; slot <= 4; slot++) await click(slot, 1)
  await click(36)
  await click(0, 0, 1)
  assert.equal(count(id('crafting_table')), 1)
  client.write('held_item_slot', { slotId: 1 })
  const table = once(client, 'window_items')
  use(pos)
  await table
  assert.equal(count(id('crafting_table')), 0)
  const opened = once(client, 'window_items')
  use(pos.offset(0, 1, 0))
  await opened
  assert.equal(window.windowId, 1)
  assert.equal(window.items[37].itemCount, 3)
  await click(37)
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
  move(pos.offset(1.5, 8, 0.5), false)
  move(pos.offset(1.5, 0, 0.5), true)
  assert.equal((await health)[0].health, 15)
  assert.equal((await hurt)[0].entityId, bot.entity.id)
  const fall = (await hit)[0].sourceTypeId
  step = 'void death'
  const abyss = once(client, 'damage_event')
  const death = once(client, 'death_combat_event')
  move(pos.offset(1.5, -pos.y - 20, 0.5), false)
  await death
  assert.notEqual((await abyss)[0].sourceTypeId, fall)
  assert.equal(bot.health, 0)
  step = 'respawn'
  const respawn = once(client, 'respawn')
  const teleport = once(client, 'position')
  const inventory = once(client, 'window_items')
  bot.respawn()
  await Promise.all([respawn, teleport, inventory])
  assert.equal(bot.health, 20)
  assert.equal(bot.food, 20)
  assert(bot.entity.position.equals(spawn))
  assert.equal(count(planks), 3)
  step = 'gamemode'
  for (const mode of ['creative', 'survival']) {
    const sync = once(client, 'window_items')
    bot.chat('/gamemode ' + mode)
    await sync
    assert.equal(bot.game.gameMode, mode)
    if (mode === 'creative') {
      const returned = once(client, 'position')
      move(spawn.offset(0, -spawn.y - 20, 0), false)
      await returned
      assert(bot.entity.position.equals(spawn))
      assert.equal(bot.health, 20)
    }
  }
  step = 'drop item and stack'
  client.write('held_item_slot', { slotId: 0 })
  for (const [status, expected] of [[4, 2], [3, 0]]) {
    const sync = once(client, 'window_items')
    client.write('block_dig', { status, location: pos, face: 1, sequence: sequence++ })
    await sync
    assert.equal(count(planks), expected)
  }
  console.log('PASS survival mining, crafting, placement, table, fall, void, respawn and gamemodes')
  clearTimeout(timeout)
  bot.quit()
}
run().catch(fail)
