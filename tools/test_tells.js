// Every Wick move must announce itself: cue, pose, its own sound, floor markers.
// Needs a BARESKIES_TEST_COMMANDS server. node tools/test_tells.js [host] [port]
const assert = require('node:assert/strict')
const mineflayer = require('mineflayer')
const bot = mineflayer.createBot({
  host: process.argv[2] || '127.0.0.1', port: +(process.argv[3] || 25565), username: 'TellTest',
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
const MOVES = ['GUST BURST', 'SHOVE', 'PRESSURE LINE', 'GALE RING', 'KEEL RAM', 'UNDERTOW', 'SKYFALL', 'PINWHEEL']
const seen = {}
let now = null, yaws = new Set(), bytes = 0, peak = 0
const tick = setInterval(() => { peak = Math.max(peak, bytes); bytes = 0 }, 1000)
bot._client.on('raw', b => { bytes += b.length })
bot._client.on('action_bar', p => {
  const m = MOVES.find(n => JSON.stringify(p.text).includes(n))
  now = m ? (seen[m] ||= { n: 0, trails: 0, sounds: new Set(), poses: new Set(), radii: new Set() }) : null
  if (now) now.n++
})
bot._client.on('world_particles', p => {
  if (!now || p.particle.type !== 'trail') return
  const d = p.particle.data
  assert(Number.isFinite(d.target.x) && d.duration > 0 && d.duration < 60, JSON.stringify(p))
  now.trails++
})
bot._client.on('sound_effect', p => { if (now) now.sounds.add(bot.registry.sounds[p.sound.soundId]?.name || p.sound.soundId) })
bot._client.on('entity_metadata', p => {
  for (const m of p.metadata) if (now && m.type === 'pose') now.poses.add(m.value)
})
bot._client.on('entity_head_rotation', p => yaws.add(p.headYaw))
const fail = e => { console.error('FAIL', e); process.exit(1) }
bot.on('error', fail); bot.on('kicked', fail)
const wait = ms => new Promise(resolve => setTimeout(resolve, ms))
bot.once('spawn', async () => {
  try {
    await wait(2500)
    for (let run = 0; run < 8 && MOVES.some(m => !seen[m]); ++run) {
      bot.chat('/fight 2')
      await wait(3000)
      await bot.look(0, 0)
      bytes = peak = 0
      if (!run) bot.chat('/perf reset')
      bot.setControlState('forward', true)
      await wait(1200)
      bot.clearControlStates()
      for (let i = 0; i < 60 && MOVES.some(m => !seen[m]); ++i) {
        const w = Object.values(bot.entities).find(e => e.name === 'breeze')
        if (w) { // come in close, then back off to mid range
          await bot.lookAt(w.position.offset(0, 1, 0), true)
          const d = w.position.distanceTo(bot.entity.position), near = i % 20 < 8
          bot.setControlState('forward', d > (near ? 3 : 8)); bot.setControlState('back', !near && d < 5)
        }
        await wait(500)
      }
      bot.clearControlStates()
    }
    clearInterval(tick)
    bot.on('message', m => console.log(m.toString()))
    bot.chat('/perf')
    await wait(1000)
    for (const m of MOVES) {
      const s = seen[m]
      console.log(m, s ? `x${s.n} markers ${Math.round(s.trails / s.n)} poses ${[...s.poses]} sounds ${[...s.sounds].join(' ')}` : 'NOT SEEN')
    }
    for (const m of MOVES) assert(seen[m] && seen[m].trails && seen[m].sounds.size && seen[m].poses.size, m)
    assert(yaws.size > 8, 'Wick never turns')
    console.log(`PASS every move has a tell; peak ${peak} B/s`)
    process.exit(0)
  } catch (e) { fail(e) }
})
