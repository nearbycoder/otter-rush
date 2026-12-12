export const effects=['dash','leap','dive','breach','spray','hit','power','post','goal','whistle','count','bump','ride','block','smash']
export const tick=1/120

export async function loadMatch(bytes){
  const {instance:{exports:api}}=await WebAssembly.instantiate(bytes)
  api._initialize()
  const events=new Float32Array(api.memory.buffer,api.effects(),120)
  const frame=new Float32Array(api.memory.buffer,api.read(),148)
  const players=Array.from({length:4},()=>({}))
  // The bridge writes these fixed slots in place on every 120 Hz tick.
  const slots=players.map((_,i)=>frame.subarray(20+32*i,52+32*i))
  const pads=new Float32Array(api.memory.buffer,api.inputs(),16)
  const game={players,me:players[0],ball:{},local:false,wide:false,seats:[0]}
  function read(){
    api.read()
    ;[game.phase,game.timer,game.clock,game.ot,game.blue,game.orange,game.scorer,game.age,game.touches,
      game.shots,game.blocks,game.last,game.ball.x,game.ball.y,game.ball.z,game.ball.vx,game.ball.vy,
      game.ball.vz,game.crossing,game.level]=frame
    players.forEach((p,i)=>{
      ;[p.x,p.y,p.z,p.vx,p.vy,p.vz,p.fx,p.fy,p.dash,p.cool,p.surge,p.blockCool,p.block,p.flip,p.plunge,
        p.down,p.depth,p.sinking,p.ride,p.travel,p.pace,p.ex,p.ey,p.mx,p.my,p.along,p.up,p.cx,p.cy,p.cz,
        p.fall,p.breach]=slots[i]
    })
    return game
  }
  game.lineup=mask=>{
    game.local=!!mask
    game.seats=[0,1,2,3].filter(i=>(mask||1)&(1<<i))
    pads.fill(0)
    api.lineup(mask)
  }
  game.start=(level,seed,mask=0)=>{
    game.lineup(mask)
    for(const p of players)p.wide=false
    api.start(level,seed,mask)
    return read()
  }
  const camera=new Float32Array(api.memory.buffer,api.view(0,0,1,0),7)
  game.view=(dt,snap=false,i=0)=>{
    api.view(dt,+(game.local?players[i].wide:game.wide),+snap,i)
    return camera
  }
  game.step=(x,y,keys,emit)=>{
    pads[0]=x;pads[1]=y;pads[2]=keys;pads[3]=+game.wide
    step(emit)
  }
  game.stepLocal=(controllers,emit)=>{
    for(const i of game.seats){
      const pad=controllers[i]
      pads[4*i]=pad.x;pads[4*i+1]=pad.y;pads[4*i+2]=pad.taps|(pad.dive?4:0);pads[4*i+3]=+players[i].wide
    }
    step(emit)
  }
  function step(emit){
    const count=api.step()
    read()
    if(emit) for(let i=0;i<count*5;i+=5) emit(effects[events[i]],events[i+1],events[i+2],events[i+3],events[i+4])
  }
  return game
}
