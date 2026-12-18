// cmake --build build_pc --target travel_fixture
// node tools/test_travel.js [path to travel_fixture executable]
// Start a private loopback server so a bad test can't touch a player's save.
const assert = require('node:assert/strict')
const { spawn } = require('node:child_process')
const { once } = require('node:events')
const fs = require('node:fs')
const net = require('node:net')
const os = require('node:os')
const path = require('node:path')
const { setTimeout: pause } = require('node:timers/promises')
const mineflayer = require('mineflayer')
const fixture = path.resolve(process.argv[2] || 'build_pc/travel_fixture' + (process.platform === 'win32' ? '.exe' : ''))

async function run () {
  const host = '127.0.0.1'
  const socket = net.createServer().listen(0, host)
  await once(socket, 'listening')
  const { port } = socket.address()
  await new Promise(resolve => socket.close(resolve))
  fs.accessSync(fixture)
  const cwd = fs.mkdtempSync(path.join(os.tmpdir(), 'bare-travel-'))
  const child = spawn(fixture, [String(port)], { cwd, windowsHide: true, stdio: 'ignore' })
  let bot, step = 'joining', error
  try {
    await pause(400)
    assert.equal(child.exitCode, null)
    bot = mineflayer.createBot({
      host, port, username: 'TravelTest', version: '1.21.8', auth: 'offline', physicsEnabled: false
    })
    const load = bot.registry.loadDimensionCodec.bind(bot.registry)
    bot.registry.loadDimensionCodec = codec => {
      if (codec?.entries) {
        codec = { ...codec, entries: codec.entries.filter(e => e.value) }
        if (!codec.entries.length) return
      }
      load(codec)
    }
    bot.on('error', err => { error = err })
    bot.on('kicked', reason => { error = new Error(JSON.stringify(reason)) })
    const client = bot._client
    let items, hp, pos, confirmed, seq = 0, sounds = 0
    bot.on('forcedMove', () => { confirmed = pos.teleportId })
    const gravity = []
    client.on('entity_update_attributes', p => {
      for (const a of p.properties) if (a.key === 'generic.gravity') gravity.push(a.value)
    })
    client.on('sound_effect', () => { ++sounds })
    client.on('window_items', p => { items = p.items })
    client.on('update_health', p => { hp = p })
    client.on('position', p => { pos = p })
    async function until (what, ok) {
      step = what
      for (let i = 0; i < 300; ++i) {
        if (error) throw error
        if (ok()) return
        await pause(20)
      }
      throw new Error('timeout ' + step)
    }
    function use (slot, pitch = 0) {
      client.write('held_item_slot', { slotId: slot })
      client.write('use_item', { hand: 0, sequence: ++seq, rotation: { x: 0, y: pitch } })
    }
    await until('fixture kit', () => pos?.y === 188 && confirmed === pos.teleportId && items?.[38]?.itemCount === 4)
    assert.equal(items[36].itemId, bot.registry.itemsByName.fishing_rod.id)
    assert.equal(hp.health, 7)
    use(2)
    await until('soup', () => hp.health === 15 && items[38].itemCount === 3)
    assert.equal(hp.food, 20)
    use(2)
    use(0) // facing +Z in the use packet, despite the original teleport yaw
    await until('first pull', () => pos.z === 17.5 && confirmed === pos.teleportId)
    assert.equal(pos.y, 190)
    assert.equal(items[38].itemCount, 3)
    use(1)
    await pause(200)
    assert.equal(pos.z, 17.5)
    await pause(1000)
    use(1)
    await until('long pull', () => pos.z === 42.5 && confirmed === pos.teleportId)
    assert.equal(pos.y, 192)
    client.write('position', { x: 0.5, y: 192, z: 42.5, flags: { onGround: true } })
    await pause(700)
    client.write('position', { x: 0.5, y: 182, z: 45.5, flags: { onGround: false } })
    const old = pos.teleportId
    use(1, -90)
    await until('sky catch', () => pos.teleportId !== old)
    assert.equal(pos.z, 42.5)
    assert.equal(pos.y, 192)
    await until('inhale', () => gravity.includes(0.012))
    assert.ok(gravity.includes(0.07) && sounds > 0)
    console.log('PASS travel packets, soup cooldown, hook ranges, sky catch and breath')
  } catch (err) {
    console.error(step)
    throw err
  } finally {
    if (bot) {
      const ended = once(bot, 'end')
      bot.quit()
      await Promise.race([ended, pause(500)])
    }
    if (child.exitCode === null) {
      const done = once(child, 'exit')
      child.kill()
      await done
    }
    fs.rmSync(cwd, { recursive: true, force: true })
  }
}
run().catch(e => { console.error(e); process.exitCode = 1 })
