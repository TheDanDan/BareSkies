// node tools/test_wick.js [path/to/wick_tests] [private port]
// The test-only executable places a fresh player on deck after join.
const assert = require('node:assert/strict')
const { spawn } = require('node:child_process')
const fs = require('node:fs')
const os = require('node:os')
const path = require('node:path')
const mineflayer = require('mineflayer')
const bin = path.resolve(process.argv[2] || 'build_pc/wick_tests' + (process.platform === 'win32' ? '.exe' : ''))
const port = +(process.argv[3] || 28643)
const cwd = fs.mkdtempSync(path.join(os.tmpdir(), 'wick-'))
const server = spawn(bin, [String(port)], { cwd, stdio: 'inherit', windowsHide: true })
let done = false, bot
function finish (error) {
  if (done) return
  done = true
  if (error) console.error(error)
  bot?.quit()
  setTimeout(() => server.kill(), 350)
  process.exitCode = error ? 1 : 0
  if (!error) console.log('Wick deck, boss bar, telegraph, particles and void penalty passed')
  setTimeout(() => process.exit(process.exitCode), 500)
}
server.on('error', finish)
server.on('exit', code => {
  fs.rmSync(cwd, { recursive: true, force: true })
  if (!done) finish(new Error('fixture exited early: ' + code))
})
setTimeout(() => finish(new Error('timeout')), 24000)
setTimeout(() => {
  bot = mineflayer.createBot({
    host: '127.0.0.1', port, username: 'WatchTest', version: '1.21.8',
    auth: 'offline', physicsEnabled: false
  })
  const load = bot.registry.loadDimensionCodec.bind(bot.registry)
  bot.registry.loadDimensionCodec = codec => {
    if (codec?.entries) {
      codec = { ...codec, entries: codec.entries.filter(e => e.value) }
      if (!codec.entries.length) return
    }
    load(codec)
  }
  bot.on('error', finish)
  bot.on('kicked', finish)
  const client = bot._client
  let bar, cue, particles, fell, health
  client.on('boss_bar', p => {
    if (p.action === 0 && p.title.value.includes('Wick')) bar = p.health
  })
  client.on('action_bar', p => { cue = p.text.value })
  client.on('world_particles', () => { particles = true })
  client.on('position', p => {
    if (!fell || done) return
    try {
      assert.equal(p.y, 224)
      assert.ok(health <= fell - 3)
      finish()
    } catch (e) { finish(e) }
  })
  client.on('update_health', p => { health = p.health })
  setInterval(() => {
    if (done || fell || !cue || !particles || !bar) return
    try {
      assert.equal(bar, 1)
      const pos = bot.entity.position
      assert.equal(pos.y, 224)
      assert.ok(['sea_lantern', 'quartz_block', 'amethyst_block'].includes(bot.blockAt(pos.offset(0, -1, 0))?.name))
      fell = health
      client.write('position', { x: pos.x, y: 221, z: pos.z, flags: { onGround: false } })
    } catch (e) { finish(e) }
  }, 50)
}, 500)
