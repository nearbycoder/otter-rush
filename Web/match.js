export const effects=['dash','leap','dive','breach','spray','hit','power','post','goal','whistle','count','bump','ride','block','smash']
export const tick=1/120

export async function loadMatch(bytes){
  const {instance:{exports:api}}=await WebAssembly.instantiate(bytes)
  api._initialize()
  const events=new Float32Array(api.memory.buffer,api.effects(),120)
  const frame=new Float32Array(api.memory.buffer,api.read(),148)
  const players=Array.from({length:4},()=>({}))
  const game={players,me:players[0],ball:{}}
  function read(){
    api.read()
    ;[game.phase,game.timer,game.clock,game.ot,game.blue,game.orange,game.scorer,game.age,game.touches,
      game.shots,game.blocks,game.last,game.ball.x,game.ball.y,game.ball.z,game.ball.vx,game.ball.vy,
      game.ball.vz,game.crossing,game.level]=frame
    players.forEach((p,i)=>{
      ;[p.x,p.y,p.z,p.vx,p.vy,p.vz,p.fx,p.fy,p.dash,p.cool,p.surge,p.blockCool,p.block,p.flip,p.plunge,
        p.down,p.depth,p.sinking,p.ride,p.travel,p.pace,p.ex,p.ey,p.mx,p.my,p.along,p.up,p.cx,p.cy,p.cz,
        p.fall,p.breach]=frame.subarray(20+32*i)
    })
    return game
  }
  game.start=(level,seed)=>{api.start(level,seed);return read()}
  game.wide=false
  const camera=new Float32Array(api.memory.buffer,api.view(0,0,1),7)
  game.view=(dt,snap=false)=>{api.view(dt,+game.wide,+snap);return camera}
  game.step=(x,y,keys,emit)=>{
    const count=api.step(x,y,keys,+game.wide)
    read()
    if(emit) for(let i=0;i<count*5;i+=5) emit(effects[events[i]],events[i+1],events[i+2],events[i+3],events[i+4])
  }
  return game
}
