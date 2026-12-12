export const defaults=Object.freeze({resolution:0,scale:100,detail:2,crowd:100,spray:100,limit:0,fps:0,musicMix:100,voiceMix:100,effectsMix:100})
export const presets=[
  {scale:70,detail:0,crowd:50,spray:40},
  {scale:85,detail:1,crowd:80,spray:75},
  {scale:100,detail:2,crowd:100,spray:100}
]
export function validate(input){
  const clean={...defaults}
  for(const key of Object.keys(clean)){
    const v=input?.[key]
    if(!Number.isInteger(v))continue
    if(key==='limit'){
      if([0,30,60,120].includes(v))clean[key]=v
    }else if(key==='resolution'||key==='detail'||key==='fps'){
      if(v>=0&&v<=({resolution:3,detail:2,fps:1})[key])clean[key]=v
    }else if(v>=(key==='scale'?50:0)&&v<=100&&v%5===0)clean[key]=v
  }
  return clean
}

// Ignore isolated stalls (shader compilation, task switching). Back off
// faster than we recover, with a settling period after each resize.
export class Adaptive {
  constructor(){this.reset()}
  reset(){
    this.scale=1;this.clear();this.wait=.6
  }
  clear(){this.elapsed=this.slow=this.frames=this.good=0}
  step(dt,limit){
    if(dt<=0)return false
    // Count sustained overload but bound the weight of one delayed callback.
    dt=Math.min(dt,.1)
    if(this.wait>0){this.wait-=dt;return false}
    const budget=1/Math.min(60,limit||60)
    this.elapsed+=dt;this.frames++
    if(dt>budget*1.28)this.slow++
    if(this.elapsed<.9)return false
    const last=this.scale
    const good=this.good+1
    const fast=this.elapsed/this.frames<budget*1.07
    if(this.slow/this.frames>.2&&this.elapsed/this.frames>budget*1.16)this.scale=Math.max(.5,last-.125)
    else if(fast&&good>=3)this.scale=Math.min(1,last+.0625)
    this.clear()
    if(last!==this.scale){this.wait=1;return true}
    if(fast)this.good=good
    return false
  }
}

// Only presentation is capped. Controller polling and the 120 Hz fixed
// simulation keep running. Keep the fractional remainder on 90/144 Hz panels.
export class Pace {
  reset(){this.carry=this.elapsed=0}
  constructor(){this.reset()}
  advance(dt,limit,force){
    this.carry+=dt;this.elapsed+=dt
    const period=limit?1/limit:0
    if(!force&&this.carry+.0004<period)return 0
    const elapsed=this.elapsed
    this.elapsed=0
    this.carry=force||!period?0:Math.min(period*.97,this.carry-period)
    return elapsed
  }
}

const limits=[3840*2160,1920*1080,2560*1440,3840*2160]
export function renderSize(w,h,dpr,mode,scale,adaptive=1){
  const ratio=Math.min(dpr,Math.sqrt(limits[mode]/(w*h)))*Math.max(.5,adaptive*scale/100)
  return [Math.max(1,Math.round(w*ratio)),Math.max(1,Math.round(h*ratio))]
}

// Measure intervals between frames actually presented, including skipped
// callbacks under a cap. Update twice per second over the latest 120 frames.
export class FrameStats {
  constructor(){
    this.history=new Float32Array(120)
    this.sorted=new Float32Array(this.history.length)
    this.reset()
  }
  reset(){this.last=null;this.elapsed=this.count=this.index=this.frames=0}
  present(at){
    const last=this.last
    this.last=at
    if(last===null||at<=last)return
    const ms=at-last
    this.history[this.index]=ms
    this.index=(this.index+1)%this.history.length
    this.count=Math.min(this.count+1,this.history.length)
    this.elapsed+=ms;this.frames++
    if(this.elapsed<500)return
    const fps=Math.round(1000*this.frames/this.elapsed)
    this.frames=this.elapsed=0
    this.sorted.set(this.history)
    this.sorted.fill(Infinity,this.count)
    this.sorted.sort()
    return {fps,p95:this.sorted[Math.ceil(this.count*.95)-1]}
  }
}
