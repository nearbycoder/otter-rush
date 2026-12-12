export const tracks=['Breakwater','Slipstream','Deep Blue','Overdrive','Riptide','High Water','Sunflare','Extra Time']
export class Sound {
  constructor(get,refresh){
    this.get=get;this.refresh=refresh;this.song=5;this.muted=false;this.repeat=false
    this.speechAt=0;this.loops=0;this.change=0
  }
  configure(values){
    if(this.ctx&&!values.voiceMix&&this.voice){
      this.voice.stop();this.voice=null;this.speechAt=0
      const t=this.ctx.currentTime
      this.music.gain.cancelScheduledValues(t)
      this.music.gain.setTargetAtTime(.78,t,.05)
    }
    this.mix=values
    if(this.ctx)for(const [key,bus] of Object.entries(this.buses)){
      bus.gain.setTargetAtTime(values[key]/100,this.ctx.currentTime,.015)
    }
  }
  start(){
    if(this.muted||!window.AudioContext)return
    if(this.ctx){this.ctx.resume();return}
    const c=this.ctx=new AudioContext()
    const master=this.master=c.createGain()
    master.gain.value=.75
    const limiter=c.createDynamicsCompressor()
    limiter.threshold.value=-8;limiter.knee.value=10;limiter.ratio.value=5
    master.connect(limiter).connect(c.destination)
    this.buses={}
    for(const key of ['musicMix','voiceMix','effectsMix']){
      const bus=this.buses[key]=c.createGain()
      bus.gain.value=this.mix[key]/100
      bus.connect(master)
    }
    this.music=c.createGain()
    this.music.gain.value=.78
    this.tone=c.createBiquadFilter()
    this.tone.frequency.value=17000
    this.music.connect(this.tone).connect(this.buses.musicMix)
    this.noise=c.createBuffer(1,c.sampleRate*2,c.sampleRate)
    const data=this.noise.getChannelData(0)
    for(let i=0;i<data.length;i++)data[i]=Math.random()*2-1
    this.loadSong()
    this.get('calls.bin').then(async bytes=>{
      const n=new DataView(bytes).getUint32(0,true)
      this.times=JSON.parse(new TextDecoder().decode(new Uint8Array(bytes,4,n)))
      this.calls=await c.decodeAudioData(bytes.slice(n+4))
    }).catch(e=>console.warn('Announcer unavailable',e))
  }
  async loadSong(){
    if(!this.ctx)return
    this.pending?.abort()
    clearTimeout(this.retry)
    const request=this.pending=new AbortController()
    const key=++this.change
    try{
      const data=await this.get('beat'+this.song+'.bin',{signal:request.signal})
      if(key!==this.change)return
      const seconds=new DataView(data).getUint32(0,true)/48000
      const buffer=await this.ctx.decodeAudioData(data.slice(4))
      if(key!==this.change)return
      const node=this.ctx.createBufferSource()
      node.buffer=buffer;node.loop=true
      node.loopStart=.1+1105/48000;node.loopEnd=node.loopStart+seconds
      const t=this.ctx.currentTime
      const gain=this.ctx.createGain()
      gain.gain.setValueAtTime(0,t).linearRampToValueAtTime(1,t+.28)
      node.connect(gain).connect(this.music)
      node.onended=()=>{node.disconnect();gain.disconnect()}
      node.start(t,node.loopStart)
      if(this.songNode){
        this.songGain.gain.setTargetAtTime(0,t,.08)
        this.songNode.stop(t+.35)
      }
      this.songNode=node;this.songGain=gain;this.nextAt=t+seconds*2
    }catch(e){
      if(key!==this.change)return
      // Keep the previous loop audible while a temporary outage clears.
      console.warn('Music unavailable',e)
      this.retry=setTimeout(()=>this.loadSong(),3000)
    }finally{
      if(this.pending===request)this.pending=null
    }
  }
  next(){
    this.song=(this.song+1)%tracks.length;this.nextAt=Infinity;this.refresh();this.loadSong()
  }
  mute(){
    this.muted=!this.muted
    if(!this.muted)this.start()
    if(this.ctx)this.master.gain.setTargetAtTime(this.muted?0:.75,this.ctx.currentTime,.015)
    this.refresh()
  }
  say(id,priority=false){
    if(this.muted||!this.mix.voiceMix||!this.calls||!this.times[id])return
    const c=this.ctx,t=c.currentTime
    if(!priority && t<this.speechAt)return
    if(this.voice)this.voice.stop()
    const [offset,duration]=this.times[id]
    this.voice=c.createBufferSource()
    this.voice.buffer=this.calls
    this.voice.connect(this.buses.voiceMix)
    this.voice.start(t,offset+1105/48000,duration)
    this.speechAt=t+duration+(priority?1.2:4)
    this.music.gain.cancelScheduledValues(t)
    this.music.gain.setTargetAtTime(.32,t,.03)
    this.music.gain.setTargetAtTime(.78,t+duration,.12)
  }
  sfx(f,end,level,duration,noisy=false){
    if(!this.ctx||this.muted||!this.mix.effectsMix)return
    const c=this.ctx,t=c.currentTime
    const env=c.createGain()
    let src
    if(noisy){
      src=c.createBufferSource();src.buffer=this.noise
      const filter=c.createBiquadFilter()
      filter.type='bandpass';filter.Q.value=.7
      filter.frequency.setValueAtTime(f,t).exponentialRampToValueAtTime(end,t+duration)
      src.connect(filter).connect(env)
    }else{
      src=c.createOscillator()
      src.frequency.setValueAtTime(f,t).exponentialRampToValueAtTime(end,t+duration)
      src.connect(env)
    }
    env.gain.setValueAtTime(0,t).linearRampToValueAtTime(level,t+.009).exponentialRampToValueAtTime(.0001,t+duration)
    env.connect(this.buses.effectsMix);src.start(t);src.stop(t+duration)
  }
  event(game,name,i){
    if(name==='count')this.sfx(670,660,.19,.21)
    else if(name==='whistle'){
      this.sfx(1160,1480,.19,.35)
      this.say(game.ot?8:game.age>0?11:1,true)
    }else if(name==='goal'){
      this.sfx(360,990,.46,1.85,true);this.sfx(260,510,.32,.56)
      this.say(2+game.scorer,true)
    }else if(['power','block','smash','hit','post','bump'].includes(name)){
      const hit=['power','block','smash'].includes(name)
      this.sfx(name==='post'?610:170,hit?34:62,hit?.64:.35,.24)
      this.sfx(2300,370,.32,.23,true)
      if(hit)this.sfx(820,1540,.16,.89,true)
      if(name==='post')this.say(6)
      else if(game.seats.includes(i)&&hit)this.say(name==='block'?(game.blocks%2?20:27):name==='smash'?26:5)
    }else{
      this.sfx(name==='dash'?3300:1030,490,i===0?.37:.15,.51,true)
      if(game.seats.includes(i) && name==='breach' && game.players[i].surge)this.say(28)
      if(game.seats.includes(i) && name==='leap' && game.players[i].fall)this.say(29)
    }
  }
  update(game){
    if(!this.ctx)return
    const t=this.ctx.currentTime
    if(!this.repeat && t>this.nextAt)this.next()
    const deep=game.seats.every(i=>game.players[i].down)
    if(this.down!==deep){
      this.down=deep
      this.tone.frequency.setTargetAtTime(this.down?640:17000,t,.07)
    }
    const riding=game.seats.some(i=>game.players[i].ride&&game.players[i].z>940)
    if(riding&&!this.riding)this.say(4)
    this.riding=riding
    if(game.clock<=30 && this.lastClock>30)this.say(7)
    if(game.clock<=10 && this.lastClock>10)this.say(12)
    this.lastClock=game.clock
  }
}
