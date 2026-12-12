import assert from 'node:assert/strict'
import {readFileSync,writeFileSync} from 'node:fs'
import {gunzipSync} from 'node:zlib'
import {createHash} from 'node:crypto'
import {loadMatch,tick} from './match.js'
import {Gamepads} from './pads.js'
const web=new URL('../docs/play/',import.meta.url)
const bytes=file=>readFileSync(new URL(file,web))
const wasm=bytes('match.wasm')
assert.deepEqual(WebAssembly.Module.imports(new WebAssembly.Module(wasm)),[])
const g=await loadMatch(wasm)
const digest=createHash('sha256')
for(const file of ['../Source/OtterRush/Match.cpp','../Source/OtterRush/Match.h','../Source/OtterRush/ChaseView.h','bridge.cpp']){
  digest.update(readFileSync(new URL(file,import.meta.url),'utf8').replaceAll('\r\n','\n'))
}
const signature=digest.update(wasm).digest('hex')
const file=new URL('./simulation.sha256',import.meta.url)
if(process.argv.includes('--stamp'))writeFileSync(file,signature+'\n')
assert.equal(signature,readFileSync(file,'utf8').trim(),'Run Tools/web.sh --code to rebuild the match')
function advance(frames,x=0,y=0,actions=0){
  for(let j=0;j<frames;j++){
    g.step(x,y,actions)
    if(j%2===0)assert(g.view(1/60).every(Number.isFinite))
  }
}
function kickoff(level=1){
  g.start(level,22)
  g.view(0,true)
  assert.equal(g.phase,0)
  advance(308)
  assert.equal(g.phase,1)
}
kickoff()
advance(50,0,0,4)
assert(g.me.down&&g.me.z< -200&&g.view(0)[2]<0)
advance(19)
assert(g.me.surge>0&&g.me.breach>0)
advance(1,1,0,1)
assert(g.me.dash>0)
kickoff()
advance(1,0,0,8)
assert(g.me.block>0)
advance(164)
advance(1,0,0,8)
advance(14)
assert(g.me.block>0&&g.me.blockCool>1.35)
kickoff()
advance(55)
advance(1,1,0,2)
advance(22,.8,.35)
assert(g.me.z>135)
advance(1,1,0,1)
assert(g.me.flip>0)
kickoff()
g.wide=true
advance(315,-.8,.6)
assert(g.me.ride&&g.me.z>300)
advance(540,-.8,.6)
assert(!g.me.ride && g.me.travel>=g.crossing-1)
g.wide=false
for(let level=0;level<3;level++){
  kickoff(level)
  let goal=false
  for(let i=0;i<36000&&g.phase!==3;i++){
    g.step(0,0,0,name=>{goal ||= name==='goal'})
    if(i%4===0)g.view(1/30)
  }
  assert.equal(g.phase,3)
  assert(goal&&g.blue!==g.orange)
  console.log('Finished WebAssembly match',level,g.blue,g.orange)
}
// Same-model controllers can have sparse indices. While paused only a
// missing human can be replaced, including P2 on the opposite team.
const lobby=new Gamepads()
const devices=lobby.poll([0,null,2,3,4].map(index=>index===null?null:{index,id:'Test',connected:true,axes:[],buttons:[]}))
lobby.join(devices[1]);lobby.join(devices[1])
assert.equal(lobby.count,1)
lobby.join(devices[0]);lobby.switchTeams()
assert.equal(lobby.mask,5)
lobby.remove(0)
assert(lobby.missing([0,2]))
lobby.join(devices[2],[0,2])
assert.equal(lobby.seats[2],devices[2])
lobby.join(devices[3])
assert.equal(lobby.seats[1],devices[2])
assert.equal(lobby.mask,7)
for(const mask of [1,3,5,7,10,14]){
  g.start(1,42,mask)
  const controls=g.players.map((p,i)=>mask&(1<<i)?{x:0,y:0,taps:0,dive:false}:null)
  for(let j=0;j<345;j++)g.stepLocal(controls)
  for(let i=0;i<4;i++)assert.equal(Math.hypot(g.players[i].vx,g.players[i].vy)===0,!!controls[i])
  assert.equal(g.seats.length,controls.filter(Boolean).length)
}
const oldClock=g.clock
g.lineup(4)
assert.deepEqual(g.seats,[2])
for(let j=0;j<30;j++)g.stepLocal([null,null,{x:0,y:0,taps:0,dive:false},null])
assert(g.clock<oldClock && g.players[3].vx!==0 && g.players[2].vx===0)
g.start(1,42,15)
const pads=g.players.map(()=>({x:0,y:0,taps:0,dive:false}))
const views=g.players.map((p,i)=>[...g.view(0,true,i)])
assert.equal(new Set(views.map(v=>v[3])).size,4)
for(let i=0;i<340;i++)g.stepLocal(pads)
assert(g.players.every(p=>!p.vx&&!p.vy))
pads[0].taps=8;pads[1].taps=2;pads[2].dive=true;pads[3].taps=1;pads[3].x=1
g.stepLocal(pads)
assert(g.me.block && g.players[1].vz>0 && g.players[2].down && g.players[3].dash && g.players[3].vx<0)
for(const pad of pads)pad.taps=0
g.players[1].wide=true
for(let j=0;j<48;j++){
  g.stepLocal(pads)
  g.players.forEach((p,i)=>g.view(tick,false,i))
}
assert(g.view(0,false,2)[2]<0 && g.view(0,false,1)[2]>5000 && g.view(0,false,0)[2]>0)
kickoff()
assert(!g.local && g.players.every(p=>!p.wide))
console.log('Verified four-player input and independent views')
for(let i=0;i<8;i++)assert(bytes('beat'+i+'.bin').readUInt32LE()>48000*18)
assert(bytes('calls.bin').length>100000)
assert(bytes('reef.bin').length>500000)
// Fail the build if an art export leaves stale low-detail geometry.
function geometry(name){
  const blob=gunzipSync(bytes(name)),end=4+blob.readUInt32LE(0)
  return [JSON.parse(blob.toString('utf8',4,end)),blob.subarray(end)]
}
const [models]=geometry('reef.bin')
const [levels,detail]=geometry('detail.bin')
assert(levels.length>0)
let offset=0
for(const [name,count] of levels){
  const [,vertices,faces]=models.find(m=>m[0]===name)
  assert(count>0&&count%3===0&&count<faces*3,name)
  for(let j=0;j<count;j++,offset+=2)assert(detail.readUInt16LE(offset)<vertices,name)
}
assert.equal(offset,detail.length)
console.log('Verified reduced geometry for',levels.length,'meshes')
