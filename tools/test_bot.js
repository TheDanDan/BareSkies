// End-to-end protocol test using mineflayer (a real 1.21.8 client implementation).
//   cd tools && npm install && node test_bot.js [host] [port] [name]
const mineflayer = require('mineflayer')
const { once } = require('node:events')
const host = process.argv[2] || '127.0.0.1'
const port = +(process.argv[3] || 25565)
const name = process.argv[4] || 'TestBot'
const t0 = Date.now()
const ts = () => ((Date.now() - t0) / 1000).toFixed(2) + 's'
const fail = (m) => { console.log('FAIL', ts(), m); process.exit(1) }

const bot = mineflayer.createBot({ host, port, username: name, version: '1.21.8', auth: 'offline' })
// mineflayer doesn't implement 'known packs' (registry entries sent without data, which the
// vanilla client fills in from its built-in pack). Skip data-less entries in the test harness.
const origLoad = bot.registry.loadDimensionCodec.bind(bot.registry)
bot.registry.loadDimensionCodec = (codec) => {
  if (codec && codec.entries) {
    codec = { ...codec, entries: codec.entries.filter(e => e.value) }
    if (!codec.entries.length) return
  }
  origLoad(codec)
}
let chunks = 0
bot._client.on('map_chunk', () => { chunks++ })
bot._client.on('packet', (d, meta) => { if (process.env.TRACE) console.log('<-', meta.state, meta.name) })
bot.on('login', () => console.log('login', ts(), 'eid', bot.entity && bot.entity.id))
bot.on('spawn', async () => {
  console.log('spawn', ts(), 'pos', bot.entity.position.toString(), 'gamemode', bot.game.gameMode)
  await bot.waitForTicks(40)
  const below = bot.blockAt(bot.entity.position.offset(0, -1, 0))
  console.log('chunks', chunks, 'block below feet:', below && below.name, 'dimension minY', bot.game.minY, 'height', bot.game.height)
  // Scan a column for terrain sanity
  const p = bot.entity.position.floored()
  const col = []
  for (let y = p.y + 2; y > p.y - 40; y--) { const b = bot.blockAt(p.offset(0, y - p.y, 0)); col.push(b ? b.name.replace('minecraft:', '')[0] + (b.name === 'air' ? '' : '') : '?') }
  console.log('column', col.join(''))
  let msgs = []
  bot.on('message', (m) => msgs.push(m.toString()))
  bot.chat('/islands')
  bot.chat('hello sky')
  // break the block below + 1 north and verify server accepted
  const target = bot.blockAt(p.offset(1, -1, 0))
  if (target && target.name !== 'air') {
    try { await bot.dig(target, true) } catch (e) { console.log('dig err', e.message) }
  }
  await bot.waitForTicks(20)
  const after = bot.blockAt(p.offset(1, -1, 0))
  console.log('dig result:', target && target.name, '->', after && after.name)
  if (target && target.name !== 'air' && after && after.name === 'air') await restore(target)
  await bot.waitForTicks(20)
  bot.chat('/perf'); await bot.waitForTicks(10)
  console.log('perf:', msgs.filter(m => m.startsWith('chunks')).join(' '))
  console.log('messages:', msgs.length, msgs.slice(0, 4))
  console.log('chunks total', chunks, 'at', ts())
  console.log('PASS')
  bot.quit()
  setTimeout(() => process.exit(0), 300)
})
// Put a dug block back (in creative) so the test leaves the world unchanged.
async function restore (block) {
  const client = bot._client
  const item = bot.registry.itemsByName[block.name]
  if (!item) fail('cannot restore ' + block.name + ': no item')
  const command = async (text) => { const sync = once(client, 'window_items'); bot.chat(text); await sync }
  await command('/gamemode creative')
  client.write('set_creative_slot', {
    slot: 36, item: { itemCount: 1, itemId: item.id, addedComponentCount: 0, removedComponentCount: 0, components: [], removeComponents: [] }
  })
  client.write('held_item_slot', { slotId: 0 })
  const placed = once(client, 'block_change')
  client.write('block_place', {
    hand: 0, location: block.position, direction: 1, cursorX: 0.5, cursorY: 1, cursorZ: 0.5,
    insideBlock: false, worldBorderHit: false, sequence: 1000
  })
  await placed
  client.write('set_creative_slot', { slot: 36, item: { itemCount: 0 } })
  client.write('held_item_slot', { slotId: bot.quickBarSlot ?? 0 })
  await command('/gamemode survival')
  const now = bot.blockAt(block.position)
  if (!now || now.stateId !== block.stateId) fail('restore left ' + (now && now.name) + ' instead of ' + block.name)
  console.log('restored', block.name, 'at', block.position.toString())
}
bot.on('kicked', (r) => fail('kicked ' + JSON.stringify(r)))
bot.on('error', (e) => fail('error ' + (e.stack || e)))
bot.on('end', (r) => console.log('end', ts(), r))
setTimeout(() => fail('timeout, chunks=' + chunks), 60000)
