// Reconnect and restart coverage: node test_records.js <bareskies executable> [port]
// Starts its own server in a temporary directory, so no world is touched.
const assert = require('node:assert/strict')
const { once } = require('node:events')
const { spawn } = require('node:child_process')
const fs = require('node:fs')
const os = require('node:os')
const path = require('node:path')
const mineflayer = require('mineflayer')

const exe = path.resolve(process.argv[2] || '')
const port = +(process.argv[3] || 25741)
const cwd = fs.mkdtempSync(path.join(os.tmpdir(), 'bareskies-records-'))
const sleep = ms => new Promise(resolve => setTimeout(resolve, ms))
let server, step = 'start'

async function start () {
  server = spawn(exe, [String(port)], { cwd, stdio: ['ignore', 'pipe', 'inherit'] })
  server.on('error', fail)
  let out = ''
  while (!out.includes('[BareSkies] world seed')) out += (await once(server.stdout, 'data'))[0]
  server.stdout.resume()
}
async function stop () {
  const exited = once(server, 'exit')
  server.kill('SIGKILL') // a crash, as far as the save is concerned
  await exited
}
function fail (error) {
  console.error('FAIL', step, error)
  server?.kill('SIGKILL')
  process.exit(1)
}
setTimeout(() => fail('timeout'), 90000).unref()

async function join () {
  const bot = mineflayer.createBot({
    host: '127.0.0.1', port, username: 'RecordsTest', version: '1.21.8', auth: 'offline',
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
  bot.on('error', fail)
  bot.on('kicked', fail)
  const seen = {}
  bot._client.on('window_items', packet => { seen.items = packet.items; seen.cursor = packet.carriedItem })
  bot._client.on('held_item_slot', packet => { seen.held = packet.slot })
  bot._client.on('update_health', packet => { seen.health = packet })
  const position = once(bot._client, 'position')
  await position
  while (!seen.items || seen.held === undefined) await sleep(50)
  return { bot, seen }
}
async function leave ({ bot }) {
  const ended = once(bot, 'end')
  bot.quit()
  await ended
  await sleep(200)
}

function check ({ seen }, apple) {
  const count = seen.items.reduce((n, item) => n + (item.itemId === apple ? item.itemCount : 0), 0)
  assert.equal(seen.items[38].itemId, apple)
  assert.equal(seen.items[38].itemCount, 7)
  assert.equal(seen.items[45].itemCount, 3)
  assert.equal(count, 10, 'items duplicated or lost')
  assert.equal(seen.held, 2)
  assert.equal(seen.health.health, 20)
  assert.equal(seen.health.food, 20)
}

async function main () {
  await start()
  step = 'first join'
  let player = await join()
  const apple = player.bot.registry.itemsByName.apple.id
  player.bot.chat('/gamemode creative')
  await sleep(300)
  for (const [slot, itemCount] of [[38, 7], [45, 3]]) {
    player.bot._client.write('set_creative_slot', {
      slot, item: { itemCount, itemId: apple, addedComponentCount: 0, removedComponentCount: 0, components: [], removeComponents: [] }
    })
  }
  player.bot._client.write('held_item_slot', { slotId: 2 })
  await sleep(300)
  await leave(player)

  step = 'reconnect'
  player = await join()
  check(player, apple)
  await leave(player)

  step = 'restart after a crash'
  await sleep(12000) // the disconnect save, at most one debounce after the previous save
  await stop()
  await start()
  player = await join()
  check(player, apple)
  await leave(player)
  await stop()
  fs.rmSync(cwd, { recursive: true, force: true })
  console.log('PASS records: reconnect and restart keep hotbar, offhand and held slot once')
  process.exit(0)
}
main().catch(fail)
