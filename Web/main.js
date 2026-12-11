import {arena} from './arena.js'
import {loadMatch,tick} from './match.js'
import {Sound,tracks} from './audio.js'

const $=id=>document.getElementById(id)
const body=document.body, help=document.querySelector('dialog')
const modes=[...$('difficulty').children],buttons=[...$('touch').querySelectorAll('button')]
const full=$('full'),desktop=location.protocol==='otter:'
const get=async path=>{
  const res=await fetch(path)
  if(!res.ok)throw Error(path+' '+res.status)
  return res.arrayBuffer()
}
const message=$('message'),clock=$('clock'),banner=$('banner')
const keys=new Set(),pointers=new Map()
let game,model,state='loading',bank=0,previous=0,snap=true,padInput=false,level=1
let held=0,taps=0,stick=null,axis=[0,0],padAxis=[0,0],padLast=[],padDive=false,alert='',ttl=0
const sound=new Sound(get,refresh)
function refresh(){
  $('sound').textContent=sound.muted?'Sound off':'Sound on'
  $('music').textContent='♫ '+tracks[sound.song]+' ›'
  $('repeat').setAttribute('aria-pressed',String(sound.repeat))
}
function clear(){
  keys.clear();mouseMask.last=0;held=taps=0;stick=null;axis=[0,0];padAxis=[0,0];pointers.clear()
  $('stick').removeAttribute('style');$('stick').firstElementChild.removeAttribute('style')
  buttons.forEach(el=>el.classList.remove('held'))
}
function change(to){
  state=to;body.dataset.state=to;clear()
  const menu=to==='menu',play=to==='playing',done=to==='finished'
  $('hud').hidden=!play
  $('crest').hidden=!menu
  $('loading').hidden=true
  $('go').hidden=false
  $('guide').hidden=false
  $('difficulty').hidden=!menu
  $('leave').hidden=menu
  $('home').hidden=desktop||!menu
  $('quit').hidden=!desktop||!menu
  const title=menu?'Glasswater Cup':done?game.blue>game.orange?'Victory!':'Defeat':'Paused'
  $('title').textContent=title
  $('copy').textContent=done?(game.blue+' – '+game.orange+'   •   '+game.touches+' touches   •   '+game.shots+' power hits   •   '+game.blocks+' blocks'):
    menu?'You’re blue. Team up with a bot and score five in the orange net.':'Tide  '+game.blue+'   –   '+game.orange+'  Coral'
  $('go').textContent=to==='paused'?'Resume':done?'Rematch':'Play 2v2'
  if(menu){
    game.start(level,2);game.wide=false
    snap=true
  }
  if(play)document.activeElement?.blur()
  if(menu && !sound.muted)sound.ctx?.resume()
  if(to==='paused')sound.ctx?.suspend()
  previous=performance.now()
}
function choose(index){
  level=(index+3)%3
  modes.forEach((button,i)=>button.setAttribute('aria-pressed',String(i===level)))
}
function play(){
  if(help.open||!['menu','finished','paused'].includes(state))return
  sound.start()
  if(state!=='paused'){
    game.start(level,crypto.getRandomValues(new Uint32Array(1))[0])
    bank=ttl=0;snap=true
    sound.event(game,'count',-1)
  }
  change('playing')
}
function pause(){
  if(state==='playing')change('paused')
}
function toggleView(){
  game.wide=!game.wide;snap=true
}
function touch(on=true){body.classList.toggle('touch',on)}
function tell(text,duration=1.1){alert=text;ttl=duration}
function next(){sound.next();if(state==='playing')tell(tracks[sound.song])}
function toggleRepeat(){sound.repeat=!sound.repeat;refresh();if(state==='playing')tell(sound.repeat?'Repeat on':'Repeat off')}
function toggleFull(){
  if(document.fullscreenElement)document.exitFullscreen().catch(()=>{})
  else document.documentElement.requestFullscreen?.().catch(()=>{})
}
$('go').onclick=play
$('view').onclick=toggleView
$('pause').onclick=pause
$('leave').onclick=()=>change('menu')
$('guide').onclick=()=>help.showModal()
$('back').onclick=()=>help.close()
modes.forEach((button,i)=>button.onclick=()=>choose(i))
$('music').onclick=()=>{next();sound.start()}
$('sound').onclick=()=>sound.mute()
$('repeat').onclick=toggleRepeat
$('quit').onclick=()=>window.close()
let pixelMode=0
$('pixels').onclick=()=>{
  pixelMode=(pixelMode+1)%4
  $('pixels').textContent=['Auto','1080p','1440p','4K'][pixelMode]
  model?.resolution(pixelMode)
}
full.onclick=toggleFull
full.hidden=!document.fullscreenEnabled
document.addEventListener('visibilitychange',()=>{
  if(document.hidden){pause();sound.ctx?.suspend()}
  else if(state!=='paused'&&!sound.muted)sound.ctx?.resume()
})
window.addEventListener('blur',pause)
window.addEventListener('pagehide',pause)
window.addEventListener('contextmenu',e=>e.preventDefault())
window.addEventListener('keydown',e=>{
  if(help.open||e.ctrlKey||e.metaKey||e.altKey||state==='loading')return
  if(e.code==='Tab')return
  if(e.repeat){if(state==='playing')e.preventDefault();return}
  padInput=false;touch(false)
  if(e.code==='KeyF')return toggleFull()
  if(e.code==='KeyM')return sound.mute()
  if(e.code==='KeyN')return next()
  if(e.code==='KeyL')return toggleRepeat()
  if(state!=='playing'){
    if(e.code==='Escape'&&state==='paused'){e.preventDefault();play()}
    if(e.code==='Enter'&&!e.target.closest('button,a')){e.preventDefault();play()}
    if(state==='menu'&&['ArrowLeft','ArrowRight'].includes(e.code)){
      e.preventDefault();choose(level+(e.code==='ArrowLeft'?-1:1))
    }
    return
  }
  e.preventDefault()
  keys.add(e.code)
  switch(e.code){
    case 'Escape':case 'KeyP':pause();break
    case 'KeyC':toggleView();break
    case 'ShiftLeft':case 'ShiftRight':taps|=1;break
    case 'Space':taps|=2;break
    case 'KeyQ':taps|=8;break
    case 'KeyE':taps|=4;break
  }
})
window.addEventListener('keyup',e=>keys.delete(e.code))
function updateStick(e){
  const dx=e.clientX-stick.x,dy=e.clientY-stick.y,limit=$('stick').clientWidth*.36
  const d=Math.max(limit,Math.hypot(dx,dy))
  axis=[-dy/d,dx/d]
  $('stick').firstElementChild.style.transform='translate('+dx*limit/d+'px,'+dy*limit/d+'px)'
}
function mouseMask(e){
  held=(e.buttons&2)?4:0
  if((e.buttons&1)&&!(mouseMask.last&1))taps|=1
  if((e.buttons&4)&&!(mouseMask.last&4))taps|=8
  mouseMask.last=e.buttons
}
window.addEventListener('pointerdown',e=>{
  const finger=e.pointerType!=='mouse'
  if(finger)touch()
  if(state!=='playing'||e.target.closest('.tool'))return
  padInput=false
  e.preventDefault()
  if(!finger){touch(false);mouseMask(e);return}
  const button=e.target.closest('[data-action]')
  if(button){
    const n=Number(button.dataset.action)
    button.classList.add('held');pointers.set(e.pointerId,n);taps|=n
  }else if(!stick&&e.clientX<innerWidth*.57){
    stick={id:e.pointerId,x:e.clientX,y:e.clientY}
    $('stick').style.cssText='left:'+stick.x+'px;top:'+stick.y+'px;bottom:auto;transform:translate(-50%,-50%)'
    updateStick(e)
  }
  if(e.isTrusted)e.target.setPointerCapture(e.pointerId)
})
window.addEventListener('pointermove',e=>{
  if(state!=='playing')return
  if(e.pointerType==='mouse' && e.buttons && !e.target.closest('.tool'))mouseMask(e)
  if(e.pointerId===stick?.id)updateStick(e)
})
for(const type of ['pointerup','pointercancel'])window.addEventListener(type,e=>{
  if(e.pointerType==='mouse'){held=0;mouseMask.last=0}
  pointers.delete(e.pointerId)
  if(stick?.id===e.pointerId){stick=null;axis=[0,0];$('stick').removeAttribute('style');$('stick').firstElementChild.removeAttribute('style')}
  for(const btn of buttons)if(![...pointers.values()].includes(+btn.dataset.action))btn.classList.remove('held')
})
function pad(){
  const device=Array.from(navigator.getGamepads?.()||[]).find(p=>p&&p.connected)
  padAxis=[0,0];padDive=false
  if(!device){if(padLast.length&&padInput)pause();padLast=[];return}
  const b=device.buttons.map(q=>q.pressed||q.value>.4),edge=n=>b[n]&&!padLast[n]
  const x=-device.axes[1],y=device.axes[0],d=Math.hypot(x,y)
  if(d>.16){
    const magnitude=Math.min(1,(d-.16)/.82)/d
    padAxis=[x*magnitude,y*magnitude]
  }
  if(d>.16||b.some(Boolean)){padInput=true;touch(false)}
  if(help.open){if(edge(0)||edge(1))help.close()}
  else if(state==='playing'){
    if(edge(9))pause()
    if(edge(2)||edge(7))taps|=1
    if(edge(0))taps|=2
    if(edge(5))taps|=8
    if(edge(3))toggleView()
    if(edge(15))next()
    if(edge(4))toggleRepeat()
    padDive=b[1]||b[6]
  }else{
    if(state==='menu'){if(edge(14))choose(level-1);if(edge(15))choose(level+1)}
    if(edge(1)&&state!=='menu')change('menu')
    if(edge(3))help.showModal()
    if(edge(0)||edge(9))play()
  }
  padLast=b
}
function input(){
  const down=(a,b)=>keys.has(a)||keys.has(b)
  if(stick)return axis
  if(padAxis[0]||padAxis[1])return padAxis
  return [down('KeyW','ArrowUp')-down('KeyS','ArrowDown'),down('KeyD','ArrowRight')-down('KeyA','ArrowLeft')]
}
function effect(name,x,y,z,i){
  sound.event(game,name,i);model.event(name,x,y,z,i)
  if(i===0 && (name==='block'||name==='smash'))tell(name==='block'?'Block!':'Air smash!')
}
function put(el,x,y){el.style.left=x+'px';el.style.top=y+'px'}
function label(el,text){if(el.textContent!==text)el.textContent=text}
function hud(){
  const p=game.me,b=game.ball,time=Math.ceil(game.clock)
  $('hud').classList.toggle('wide',game.wide)
  label($('blue'),String(game.blue));label($('orange'),String(game.orange))
  label(clock,game.ot?'OT':Math.floor(time/60)+':'+String(time%60).padStart(2,'0'))
  const ready=game.phase===0,goal=game.phase===2
  label(message.firstElementChild,ready?String(Math.ceil(game.timer)):goal?game.scorer?'Coral scores!':'Tide scores!':game.age<.6?'Go!':'')
  label(message.lastElementChild,ready?game.ot?'Sudden death':'Attack the orange net':'')
  const bonus=p.surge>0&&!p.dash
  label(banner,goal||ready?'':ttl>0?alert:p.ride?'Dome ride   •   '+(p.z/100).toFixed(1)+' m   •   Jump off':p.down?'Release dive to launch':bonus?'Surge ready':'')
  label($('view'),game.wide?'Chase':'Wide')
  label($('dashLabel'),bonus?'Surge':'Dash')
  $('dash').style.transform='scaleX('+(bonus?1:Math.max(0,1-p.cool/1.16))+')'
  $('block').style.transform='scaleX('+Math.max(0,1-p.blockCool/1.45)+')'
  buttons[0].classList.toggle('wait',!!p.cool&&!bonus)
  buttons[3].classList.toggle('wait',!!p.blockCool)
  label(buttons[0],bonus?'Surge':'Dash')
  label($('mapping'),game.age>11?'':padInput?'Left stick  Swim     X  Dash     A  Jump     B  Dive     RB  Block':'WASD  Swim      Shift  Dash      Space  Jump      E  Dive      Q  Block')
  const {x,y,radius,behind}=model.project(b.x,b.y,b.z)
  const w=innerWidth,h=innerHeight
  const off=behind||x<20||x>w-20||y<26||y>h-26||(y<75&&Math.abs(w/2-x)<190)
  $('arrow').hidden=!off||goal
  $('locator').hidden=off||goal||!p.down||game.wide
  if(off){
    const a=Math.atan2(y-h/2,x-w/2)+(behind?Math.PI:0)
    const d=Math.min((w/2-43)/Math.abs(Math.cos(a)),(h/2-48)/Math.abs(Math.sin(a)))
    put($('arrow'),w/2+Math.cos(a)*d,Math.max(90,h/2+Math.sin(a)*d))
    $('arrow').style.transform='translate(-50%,-50%) rotate('+a+'rad)'
  }else if(p.down){
    put($('locator'),x,y)
    $('locator').style.width=$('locator').style.height=2*Math.min(145,Math.max(18,radius+7))+'px'
  }
  const user=model.project(p.x,p.y,p.z+190)
  $('you').hidden=goal||(!game.wide&&!p.ride)||user.behind||user.y<90||(Math.abs(user.x-x)<48&&Math.abs(user.y-y)<64)
  put($('you'),user.x,user.y)
}
let menuTime=0
function frame(at){
  const elapsed=Math.min(.15,Math.max(0,(at-previous)/1000));previous=at
  pad()
  if(state==='playing'){
    const [x,y]=input()
    const actions=held|(keys.has('KeyE')||padDive||[...pointers.values()].includes(4)?4:0)
    bank+=elapsed;ttl-=elapsed
    while(bank>=tick){
      const live=game.phase===1
      game.step(x,y,taps|actions,effect)
      if(live)taps=0
      bank-=tick
      if(game.phase===3)break
    }
    sound.update(game)
    model.draw(game,elapsed,snap);snap=false;hud()
    if(game.phase===3){sound.say(game.blue>game.orange?9:10,true);change('finished')}
  }else if(state==='menu'){
    menuTime+=elapsed
    if(menuTime>1/32||snap){
      model.draw(game,menuTime,snap,true)
      menuTime=0;snap=false
    }
  }
  requestAnimationFrame(frame)
}
function error(e){
  console.error(e)
  state=body.dataset.state='error'
  $('title').textContent='Arena unavailable'
  $('copy').textContent='Check your connection and enable WebGL 2 in your browser, then reload to play.'
  for(const id of ['hud','loading','go','guide','leave','difficulty','tools'])$(id).hidden=true
  $('home').hidden=desktop
  $('quit').hidden=!desktop
}
async function boot(){
  const pool=$('pool')
  pool.addEventListener('webglcontextlost',e=>{e.preventDefault();pause()})
  pool.addEventListener('webglcontextrestored',()=>location.reload())
  touch(matchMedia('(pointer: coarse)').matches)
  ;[model,game]=await Promise.all([get('reef.bin').then(x=>arena(pool,x)),get('match.wasm').then(loadMatch)])
  model.resolution(pixelMode)
  change('menu')
  frame(performance.now())
}
boot().catch(error)
