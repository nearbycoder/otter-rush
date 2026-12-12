import assert from 'node:assert/strict'
import {Adaptive,Pace,FrameStats,validate,defaults,presets} from './quality.js'
const auto=new Adaptive()
const play=(rate,seconds,cap=0)=>{
  for(let i=0;i<rate*seconds;i++)auto.step(1/rate,cap)
  return auto.scale
}
assert.equal(play(60,5),1)
assert.equal(play(30,6,30),1)
assert.equal(play(28,10),.5)
assert.equal(play(60,2),.5)
assert.equal(play(60,40),1)
for(let i=0;i<10;i++){auto.step(.14,0);play(60,1)}
assert.equal(auto.scale,1)
assert.equal(play(6,20),.5)
auto.reset()
for(const hz of [60,90,120,144,165])for(const cap of [0,30,60,120]){
  const pace=new Pace()
  let total=0,draws=0
  for(let i=0;i<10*hz;i++){
    const dt=pace.advance(1/hz,cap,false)
    if(dt){total+=dt;draws++}
  }
  assert(Math.abs(draws-10*Math.min(hz,cap||hz))<=1,[hz,cap,draws])
  assert(Math.abs(total-10)<.04)
}
assert.deepEqual(validate({detail:400,limit:4,scale:17,musicMix:'0',crowd:0}),{...defaults,crowd:0})
for(const preset of presets)assert.deepEqual(validate(preset),{...defaults,...preset})
console.log('PASS quality bounds, adaptive downshift, recovery, caps at five refresh rates')

const stats=new FrameStats()
stats.present(0)
for(let i=1;i<=45;i++)assert.equal(stats.present(i*10),undefined)
assert.deepEqual(stats.present(500),{fps:92,p95:10})
for(let i=1;i<=5;i++)stats.present(500+i*100)
assert.equal(stats.sorted[Math.ceil(51*.95)-1],100)
stats.reset()
assert.equal(stats.present(60000),undefined)
for(let i=1;i<200;i++)stats.present(60000+i*20)
assert.deepEqual(stats.present(64000),{fps:50,p95:20})
console.log('PASS frame times, outliers, rolling window and pause reset')
