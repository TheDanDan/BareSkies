// Needs a BARESKIES_TEST_COMMANDS server. node tools/test_fight.js [host] [port] [/fight argument]
const assert = require('node:assert/strict')
const mineflayer = require('mineflayer')
const arg = process.argv[4] || ''
const bot = mineflayer.createBot({
  host: process.argv[2] || '127.0.0.1', port: +(process.argv[3] || 25565), username: 'FightTest',
  version: '1.21.8', auth: 'offline'
})
const load = bot.registry.loadDimensionCodec.bind(bot.registry)
bot.registry.loadDimensionCodec = codec => {
  if (codec && codec.entries) {
    codec = { ...codec, entries: codec.entries.filter(e => e.value) }
    if (!codec.entries.length) return
  }
  load(codec)
}
let bar = null, hurt = false
const cues = new Set()
bot._client.on('boss_bar', p => { if (p.health !== undefined) bar = p.health })
bot._client.on('action_bar', p => cues.add(JSON.stringify(p.text)))
bot.on('health', () => { if (bot.health < 20) hurt = true })
bot.on('message', m => console.log('chat:', m.toString()))
const fail = e => { console.error('FAIL', e); process.exit(1) }
bot.on('error', fail); bot.on('kicked', fail)
const wait = ms => new Promise(resolve => setTimeout(resolve, ms))
bot.once('spawn', async () => {
  try {
    await wait(2500)
    for (const run of [1, 2]) { // a second use must restart cleanly
      bar = null; hurt = false; cues.clear()
      bot.chat(('/fight ' + arg).trim())
      await wait(6000)
      const items = bot.inventory.slots.filter(i => i && !i.name.endsWith('glass_pane')).map(i => `${i.slot}:${i.name}x${i.count}`)
      console.log(items.join(' '))
      assert(items.length >= 5)
      assert(bot.entity.position.y > 222, 'on the deck, at ' + bot.entity.position)
      await bot.look(0, 0)
      bot.setControlState('forward', true)
      await wait(1200)
      bot.setControlState('forward', false)
      for (let i = 0; i < 60 && bar === null; ++i) await wait(100)
      assert(bar !== null, 'no boss bar')
      const first = bar
      for (let i = 0; i < 80; ++i) {
        const w = Object.values(bot.entities).filter(e => e !== bot.entity && e.type !== 'player')
          .sort((a, b) => a.position.distanceTo(bot.entity.position) - b.position.distanceTo(bot.entity.position))[0]
        if (w) {
          await bot.lookAt(w.position.offset(0, 1.2, 0), true)
          bot.setControlState('forward', w.position.distanceTo(bot.entity.position) > 2.5)
          if (i % 4 === 0) bot.attack(w)
        }
        await wait(150)
      }
      bot.clearControlStates()
      console.log(`run ${run}: bar ${first} -> ${bar}, hurt ${hurt}, cues ${cues.size}`)
      assert(cues.size && hurt, 'Wick never attacked')
      assert(bar < first, 'Wick took no damage')
    }
    console.log('PASS fight command')
    bot.quit(); process.exit(0)
  } catch (e) { fail(e) }
})
