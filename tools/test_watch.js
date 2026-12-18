// node test_watch.js [host] [port] [load]
// Default mode is safe against a production world. The load fixture needs a
// disposable BARESKIES_TEST_COMMANDS build and a fresh world.
const assert = require('node:assert/strict')
const { setTimeout: delay } = require('node:timers/promises')
const { once } = require('node:events')
const mineflayer = require('mineflayer')
const load = process.argv[4] === 'load'
const bot = mineflayer.createBot({
  host: process.argv[2] || '127.0.0.1', port: +(process.argv[3] || 25565),
  username: load ? 'WatchLoad' : 'WatchCheck', version: '1.21.8',
  auth: 'offline', physicsEnabled: false
})
const decode = bot.registry.loadDimensionCodec.bind(bot.registry)
bot.registry.loadDimensionCodec = codec => {
  if (codec?.entries) {
    codec = { ...codec, entries: codec.entries.filter(e => e.value) }
    if (!codec.entries.length) return
  }
  decode(codec)
}
const messages = []
bot.on('messagestr', message => messages.push(message))
const fail = error => { console.error('FAIL', error, messages.slice(-8)); process.exit(1) }
bot.on('error', fail)
bot.on('kicked', fail)
const timeout = setTimeout(() => fail('timeout'), 60000)
async function run () {
  await once(bot, 'forcedMove')
  await bot.waitForChunksToLoad()
  assert.equal(bot.game.gameMode, 'survival')
  if (load) {
    bot.chat('/perf reset')
    await delay(400)
    assert(messages.includes('Tick counters cleared'), 'test build required')
    bot.chat('/perf mobs')
    await delay(10000)
  } else {
    const start = bot.entity.position.clone()
    for (const cmd of ['/gamemode creative', '/island 1', '/spawn']) {
      bot.chat(cmd)
      await delay(300)
      assert.equal(bot.game.gameMode, 'survival')
      assert(bot.entity.position.equals(start))
    }
    assert(messages.filter(m => m.startsWith('Commands:')).length >= 3)
  }
  bot.chat('/perf')
  await delay(500)
  const report = messages.filter(m => /^(chunks|ticks|peaks) /.test(m))
  console.log(report.join('\n'))
  assert(report.some(m => /^chunks [1-9]/.test(m)))
  if (load) {
    assert(report.some(m => /hostiles 8, full [1-9]/.test(m)), 'no full-load tick')
    assert(report.some(m => /entity traffic [1-9]/.test(m)), 'no entity traffic')
  }
  clearTimeout(timeout)
  bot.quit()
  console.log('PASS', load ? 'full-load sampling' : 'survival command restrictions')
}
run().catch(fail)
