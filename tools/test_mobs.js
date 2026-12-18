// Against tests/mob_wire_server.c only, in a fresh private world.
const mineflayer = require('mineflayer')
const bot = mineflayer.createBot({
  host: '127.0.0.1', port: Number(process.argv[3] || process.argv[2]), username: 'MobWire',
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
let sound = false
bot._client.on('sound_effect', p => {
  if (p.sound.soundId === bot.registry.soundsByName['entity.blaze.shoot'].id) sound = true
})
bot._client.on('world_particles', p => {
  if (sound && p.particle.type === 'flame' && p.amount === 2) {
    console.log('PASS Stoker sound and flame')
    bot.quit()
    process.exit(0)
  }
})
bot.on('error', e => { console.error(e); process.exit(1) })
setTimeout(() => { console.error('FAIL missing tell or bolt'); process.exit(1) }, 16000)
