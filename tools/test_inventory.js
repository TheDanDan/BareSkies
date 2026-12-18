// Run only against a disposable local host with development creative enabled.
// NODE_PATH=... node tools/test_inventory.js [host] [port]
const assert = require('node:assert/strict')
const { once } = require('node:events')
const mineflayer = require('mineflayer')
const portOnly = /^\d+$/.test(process.argv[2])
const port = Number((portOnly ? process.argv[2] : process.argv[3]) || 25565)
assert(Number.isInteger(port) && port > 0)
const bot = mineflayer.createBot({
  host: (!portOnly && process.argv[2]) || '127.0.0.1', port, username: 'InvTest', version: '1.21.8',
  auth: 'offline', physicsEnabled: false, respawn: false
})
const client = bot._client
const load = bot.registry.loadDimensionCodec.bind(bot.registry)
bot.registry.loadDimensionCodec = codec => {
  if (codec?.entries) {
    codec = { ...codec, entries: codec.entries.filter(e => e.value) }
    if (!codec.entries.length) return
  }
  load(codec)
}
let menu, step = 'join', sequence = 1
client.on('window_items', p => { menu = p })
const fail = e => { console.error('FAIL', step, e); process.exit(1) }
bot.on('error', fail)
bot.on('kicked', fail)
const timeout = setTimeout(() => fail('timeout'), 60000)
const id = name => bot.registry.itemsByName[name].id
const count = slot => menu.items[slot].itemCount
const cursor = () => menu.carriedItem.itemCount
function set (slot, item, n = 1) {
  client.write('set_creative_slot', {
    slot, item: n ? { itemId: id(item), itemCount: n, addedComponentCount: 0, removedComponentCount: 0, components: [], removeComponents: [] } : { itemCount: 0 }
  })
}

async function click (slot, mouseButton = 0, mode = 0) {
  step = JSON.stringify({ menu: menu.windowId, slot, mouseButton, mode })
  const reply = once(client, 'window_items')
  const state = menu.stateId
  // Deliberately mispredict the locked main slot so even no-ops get a reply.
  client.write('window_click', {
    windowId: menu.windowId, stateId: state, slot, mouseButton, mode,
    changedSlots: [{ location: 20, item: null }], cursorItem: null
  })
  await reply
  // A furnace that starts smelting may push its own window update first (seen on the Pico).
  const advanced = (menu.stateId - state) & 32767
  assert.ok(advanced === 1 || advanced === 2, `state id advanced by ${advanced}`)
  assert.equal(menu.items[20].itemId, id('gray_stained_glass_pane'))
}
async function drag (type, a, b) {
  await click(-999, type * 4, 5)
  await click(a, type * 4 + 1, 5)
  await click(b, type * 4 + 1, 5)
  await click(-999, type * 4 + 2, 5)
}

function use (location) {
  client.write('block_place', {
    hand: 0, location, direction: 1, cursorX: 0.5, cursorY: 1, cursorZ: 0.5,
    insideBlock: false, worldBorderHit: false, sequence: sequence++
  })
}

async function exercise (win, hot, first) {
  assert.equal(menu.windowId, win)
  assert.equal(menu.items.length, win ? hot + 9 : 46)
  await click(hot, 1)
  assert.equal(cursor(), 6)
  await drag(0, first, hot + 1)
  assert.equal(count(first), 3)
  await click(hot)
  await drag(1, first, hot + 1)
  assert.equal(count(first), 4)
  assert.equal(cursor(), 4)
  await click(hot, 0, 6)
  assert.equal(cursor(), 12)
  await click(-999, 1)
  assert.equal(cursor(), 11)
  await click(first)
  await click(first, 40, 2)
  assert.equal(count(first), 0)
  await click(first, 40, 2)
  await click(first, 2, 2)
  assert.equal(count(hot + 2), 11)
  await click(hot + 2, 0, 4)
  assert.equal(count(hot + 2), 10)
  await click(hot + 2, 2, 3)
  assert.equal(cursor(), 64)
  await drag(2, first, hot + 1)
  assert.equal(count(first), 64)
  assert.equal(count(hot + 1), 64)
  await click(hot + 1, 1, 4)
  await click(hot + 2, 1, 4)
  await click(first, 0, 1)
  const dest = win === 2 ? hot + 8 : hot
  assert.equal(count(dest), 64)
  assert.equal(count(first), 0)
  await click(dest)
  await click(-999)
  assert.equal(cursor(), 0)
  console.log('PASS all modes in window', win)
}

async function run () {
  await once(client, 'position')
  await bot.waitForChunksToLoad()
  step = 'creative fixture setup'
  const gm = once(client, 'window_items')
  bot.chat('/gamemode creative')
  await gm
  assert.equal(bot.game.gameMode, 'creative')
  if (menu.items[44].itemId === id('book')) {
    await click(44)
    await click(42)
  }
  for (let i = 0; i < 4; ++i) {
    const name = 'iron_' + ['helmet', 'chestplate', 'leggings', 'boots'][i]
    set(36, name)
    await click(36, 0, 1)
    assert.equal(menu.items[5 + i].itemId, id(name))
    await click(5 + i, 0, 1)
    assert.equal(menu.items[36].itemId, id(name))
  }
  set(36, 'coal', 12)
  await exercise(0, 36, 1)
  client.write('held_item_slot', { slotId: 0 })
  for (const [win, name, type, hot, first] of [
    [1, 'crafting_table', 12, 37, 1], [2, 'chest', 0, 36, 0], [3, 'furnace', 14, 30, 1]
  ]) {
    step = 'place ' + name
    const pos = bot.entity.position.floored().offset(win - 2, 2, 1)
    assert.equal(bot.blockAt(pos).name, 'air')
    set(36, name)
    const placed = once(client, 'block_change')
    use(pos)
    assert.equal((await placed)[0].type, bot.registry.blocksByName[name].defaultState)
    step = 'open ' + name
    set(36, 'coal', 12)
    const opened = once(client, 'open_window')
    const contents = once(client, 'window_items')
    use(pos)
    assert.equal((await opened)[0].inventoryType, type)
    await contents
    await exercise(win, hot, first)
    if (win === 3) {
      step = 'smelt iron and collect exactly once'
      set(36, 'raw_iron')
      set(37, 'coal')
      await click(hot, 0, 1)
      await click(hot + 1, 0, 1)
      for (let i = 0; i < 150 && !count(2); ++i) await new Promise(resolve => setTimeout(resolve, 100))
      assert.equal(menu.items[2].itemId, id('iron_ingot'))
      assert.equal(count(2), 1)
      assert.equal(count(0) + count(1), 0)
      await click(2, 0, 1)
      await click(2, 0, 1)
      assert.equal(menu.items[hot + 8].itemId, id('iron_ingot'))
      assert.equal(count(hot + 8), 1)
      assert.equal(count(2), 0)
      console.log('PASS furnace conversion and repeated output click')
    }
    const closed = once(client, 'window_items')
    bot.closeWindow(bot.currentWindow)
    await closed
    assert.equal(menu.windowId, 0)
  }
  clearTimeout(timeout)
  bot.quit()
}
run().catch(fail)
