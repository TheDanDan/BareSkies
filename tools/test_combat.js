// Combat end-to-end against the PC demo server (tests/combat_demo.c):
//   node test_combat.js <path to combat_demo> [port]
// Starts the demo in a private temporary directory, joins two clients and
// checks entity spawn, metadata, 10 Hz relative motion, view filtering,
// melee (cooldown, damage events, death and removal), being hit (health,
// knockback, attribution), equipment and the per-player entity byte budget.
const assert = require('node:assert/strict')
const { once } = require('node:events')
const { spawn } = require('node:child_process')
const fs = require('node:fs')
const os = require('node:os')
const path = require('node:path')
const mineflayer = require('mineflayer')

const exe = path.resolve(process.argv[2] || '../build_pc/combat_demo')
const port = +(process.argv[3] || 25591)
const cwd = fs.mkdtempSync(path.join(os.tmpdir(), 'bareskies-combat-'))
const server = spawn(exe, [String(port)], { cwd, stdio: ['ignore', 'pipe', 'inherit'] })
let step = 'start server'
const sleep = ms => new Promise(resolve => setTimeout(resolve, ms))
function finish (code) {
  server.kill()
  try { fs.rmSync(cwd, { recursive: true, force: true }) } catch {}
  process.exit(code)
}
const timeout = setTimeout(() => { console.error('FAIL timeout during', step); finish(1) }, 90000)

function join (username) {
  const bot = mineflayer.createBot({
    host: '127.0.0.1', port, username, version: '1.21.8', auth: 'offline', physicsEnabled: false, respawn: false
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
  bot.on('error', e => { console.error('FAIL', step, e); finish(1) })
  bot.on('kicked', e => { console.error('FAIL kicked', step, e); finish(1) })
  return bot
}

// Wait for a packet matching a predicate, or fail after ms.
function expect (client, name, test = () => true, ms = 3000) {
  return new Promise((resolve, reject) => {
    const timer = setTimeout(() => { client.off(name, on); reject(new Error('no ' + name + ' during ' + step)) }, ms)
    function on (packet) {
      if (!test(packet)) return
      clearTimeout(timer)
      client.off(name, on)
      resolve(packet)
    }
    client.on(name, on)
  })
}
async function none (client, name, test, ms) {
  let seen = false
  const on = p => { if (test(p)) seen = true }
  client.on(name, on)
  await sleep(ms)
  client.off(name, on)
  assert(!seen, 'unexpected ' + name + ' during ' + step)
}

async function run () {
  await new Promise(resolve => server.stdout.on('data', d => { if (String(d).includes('world seed')) resolve() }))
  step = 'join'
  const bot = join('Fighter')
  const client = bot._client
  const entities = new Map() // eid -> { name, x, y, z, moves: [] }
  const ENTITY_PACKETS = new Set(['spawn_entity', 'rel_entity_move', 'entity_move_look', 'entity_look',
    'entity_head_rotation', 'sync_entity_position', 'entity_metadata', 'entity_destroy', 'entity_status',
    'entity_update_attributes', 'damage_event', 'animation', 'entity_velocity'])
  let entityBytes = 0
  client.on('packet', (data, meta, buffer) => {
    if (!ENTITY_PACKETS.has(meta.name)) return
    const ids = data.entityIds || [data.entityId]
    if (ids.some(id => entities.has(id))) entityBytes += buffer.length + 2 // + frame length and data length
  })
  client.on('spawn_entity', p => {
    const name = bot.registry.entities[p.type].name
    if (name !== 'player') entities.set(p.entityId, { name, x: p.x, y: p.y, z: p.z, moves: [] })
  })
  const moved = p => {
    const e = entities.get(p.entityId)
    if (!e) return
    e.x += p.dX / 4096; e.y += p.dY / 4096; e.z += p.dZ / 4096
    e.moves.push(Date.now())
  }
  client.on('rel_entity_move', moved)
  client.on('entity_move_look', moved)
  client.on('entity_destroy', p => p.entityIds.forEach(id => entities.delete(id)))
  const attrs = [], metas = []
  client.on('entity_update_attributes', p => attrs.push(p))
  client.on('entity_metadata', p => metas.push(p))
  const byName = name => [...entities].find(([, e]) => e.name === name)?.[0]

  await once(bot, 'forcedMove') // the join teleport is confirmed: moves count from here
  await bot.waitForChunksToLoad()
  const sx = Math.floor(bot.entity.position.x), sz = Math.floor(bot.entity.position.z)
  const go = (x, y, z) => { // mineflayer resends its own position, so move that too
    bot.entity.position.set(x, y, z)
    bot.entity.onGround = true
    client.write('position', { x, y, z, flags: { onGround: true } })
  }
  go(sx + 0.5, 230, sz + 0.5)

  step = 'spawn and metadata'
  for (let i = 0; i < 50 && !(byName('husk') && byName('breeze') && byName('blaze') && byName('block_display')); i++) await sleep(100)
  for (const n of ['husk', 'breeze', 'blaze', 'block_display']) assert(byName(n), n + ' spawned')
  assert.equal(entities.get(byName('husk')).x, sx + 2.5)
  assert(attrs.some(p => p.entityId === byName('breeze') && p.properties.some(a => a.key.endsWith('scale') && a.value === 2.5)))
  assert(metas.some(p => p.entityId === byName('block_display') && p.metadata.some(m => m.key === 23 && m.value === 8182)))
  assert(metas.some(p => p.entityId === byName('breeze') && p.metadata.some(m => m.key === 6 && m.value === 17)),
    'breeze pose ' + JSON.stringify(metas.filter(p => p.entityId === byName('breeze'))))
  assert.equal(bot.registry.blocksByStateId[8182].name, 'cauldron')

  step = 'telegraph'
  await expect(client, 'entity_metadata', p => p.entityId === byName('husk') && p.metadata.some(m => m.key === 15 && m.value === 4))

  step = 'motion at 10 Hz'
  const blaze = entities.get(byName('blaze'))
  blaze.moves = []
  const bytes0 = entityBytes
  await sleep(4000)
  const rate = blaze.moves.length / 4
  assert(rate >= 7 && rate <= 10.5, 'blaze moves per second ' + rate)
  assert(blaze.x >= sx + 0.5 - 2.6 && blaze.x <= sx + 0.5 + 2.6, 'blaze x ' + blaze.x)
  const perSecond = (entityBytes - bytes0) / 4
  console.log('entity traffic', perSecond.toFixed(0), 'B/s for', entities.size, 'entities')
  assert(perSecond <= 4096)

  step = 'melee'
  const hit = target => client.write('use_entity', { target, mouse: 1, sneaking: false })
  let husk = byName('husk')
  hit(husk)
  const first = await expect(client, 'damage_event', p => p.entityId === husk)
  assert.equal(first.sourceCauseId, bot.entity.id + 1)
  hit(husk) // inside the 12-tick gate
  await none(client, 'damage_event', p => p.entityId === husk, 300)
  await sleep(400)
  hit(husk)
  await expect(client, 'damage_event', p => p.entityId === husk)
  await sleep(650)
  const died = expect(client, 'entity_status', p => p.entityId === husk && p.entityStatus === 3)
  const gone = expect(client, 'entity_destroy', p => p.entityIds.includes(husk), 4000)
  hit(husk) // third iron-sword hit: 18 >= 16
  await died
  const poof = expect(client, 'entity_status', p => p.entityId === husk && p.entityStatus === 60, 3000)
  await gone
  await poof

  step = 'being hit'
  await expect(client, 'spawn_entity', p => bot.registry.entities[p.type].name === 'husk', 5000)
  husk = byName('husk')
  const before = bot.health
  const health = expect(client, 'update_health', p => p.health < before, 5000)
  const push = expect(client, 'entity_velocity', p => p.entityId === bot.entity.id, 5000)
  const damage = expect(client, 'damage_event', p => p.entityId === bot.entity.id, 5000)
  assert.equal((await health).health, before - 2)
  const v = (await push).velocity
  assert.equal(v.x, -3000); assert.equal(v.y, 3125)
  assert.equal((await damage).sourceCauseId, husk + 1)

  step = 'equipment'
  const watcher = join('Watcher')
  const gear = await expect(watcher._client, 'entity_equipment', p => p.entityId === bot.entity.id, 8000)
  const main = gear.equipments.find(e => e.slot === 0)
  assert.equal(bot.registry.items[main.item.itemId].name, 'iron_sword')

  step = 'view filtering'
  const breeze = byName('breeze')
  const hidden = expect(client, 'entity_destroy', p => p.entityIds.includes(breeze), 3000)
  go(sx + 0.5, 230, sz + 70.5)
  await hidden
  const shown = expect(client, 'spawn_entity', p => bot.registry.entities[p.type].name === 'breeze', 3000)
  go(sx + 0.5, 230, sz + 0.5)
  await shown

  clearTimeout(timeout)
  console.log('combat test passed')
  bot.quit(); watcher.quit()
  finish(0)
}
run().catch(e => { console.error('FAIL', step, e); finish(1) })
