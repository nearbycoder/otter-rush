import {preferences,setupSettings} from './settings.js'
import {Pace} from './quality.js'
import {Gamepads} from './pads.js'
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
let held=0,taps=0,stick=null,axis=[0,0],padAxis=[0,0],solo=null,padDive=false,alert='',ttl=0
const pads=new Gamepads()
const panes=pads.seats.map((_,i)=>{
  const pane=$('pane').content.firstElementChild.cloneNode(true)
  const find=selector=>pane.querySelector(selector)
  const badge=find('.badge'),you=find('.you')
  you.textContent='P'+(i+1)
  $('panes').append(pane)
  return {pane,badge,you,arrow:find('.arrow'),locator:find('.locator'),dashLabel:find('b'),
    dash:find('span:first-child i'),block:find('span:last-child i')}
})
const sound=new Sound(get,refresh)
function refresh(){
  $('sound').textContent=sound.muted?'Sound off':'Sound on'
  $('music').textContent='♫ '+tracks[sound.song]+' ›'
  $('repeat').setAttribute('aria-pressed',String(sound.repeat))
}
function clear(){
  for(const pad of pads.devices.values())pad.taps=0
  keys.clear();mouseMask.last=0;held=taps=0;stick=null;axis=[0,0];padAxis=[0,0];pointers.clear()
  $('stick').removeAttribute('style');$('stick').firstElementChild.removeAttribute('style')
  buttons.forEach(el=>el.classList.remove('held'))
}
function change(to){
  state=to;body.dataset.state=to;clear()
  const menu=to==='menu',play=to==='playing',done=to==='finished',lobby=to==='lobby'
  if(menu){
    pads.seats.fill(null)
    game.start(level,2);game.wide=false
    snap=true
  }
  body.classList.toggle('split',game.local)
  $('panes').hidden=!game.local
  $('panes').dataset.count=game.seats.length
  panes.forEach(({pane},i)=>{
    pane.hidden=i>=game.seats.length
    pane.classList.toggle('coral',game.seats[i]>=2)
  })
  $('teams').hidden=$('fill').hidden=true
  $('hud').hidden=!play
  $('stats').hidden=true;frames=sampleTime=0
  $('crest').hidden=!menu
  $('loading').hidden=true
  $('local').hidden=!menu
  $('go').hidden=lobby
  $('guide').hidden=false
  $('difficulty').hidden=!menu&&!lobby
  $('leave').hidden=menu
  $('home').hidden=desktop||!menu
  $('quit').hidden=!desktop||!menu
  $('roster').hidden=true
  const result=game.blue>game.orange?'Tide wins!':'Coral wins!'
  $('title').textContent=menu?'Glasswater Cup':done?(game.local?result:game.blue>game.orange?'Victory!':'Defeat'):'Paused'
  $('copy').textContent=menu?'Play solo or bring up to four controllers. Bots fill open spots in every 2v2 match.':
    'Tide  '+game.blue+'   –   '+game.orange+'  Coral'+(done?'   •   '+game.touches+' touches   •   '+game.shots+' power hits   •   '+game.blocks+' blocks':'')
  $('go').textContent=to==='paused'?'Resume':done?'Rematch':'Play solo'
  if(lobby||(!play&&game.local))roster()
  if(play)document.activeElement?.blur()
  if(menu && !sound.muted)sound.ctx?.resume()
  if(to==='paused')sound.ctx?.suspend()
  pace.reset()
  previous=performance.now()
}
function lobby(){
  if(state==='menu'&&!help.open){sound.start();change('lobby')}
}
function roster(){
  const joining=state==='lobby',count=pads.count
  const missing=game.local&&pads.missing(game.seats)
  $('roster').hidden=!joining&&!missing
  $('go').hidden=joining?!count:missing
  $('teams').hidden=!joining||count!==2
  $('fill').hidden=!missing||!count
  if(joining||missing){
    label($('title'),joining?'Local 2v2':'Pad disconnected')
    label($('copy'),missing?'Press A on a free controller to rejoin, or let a bot take over.':
      !count?'Press A on each controller to join. Bots fill open spots.':
      count===4?'All four ready. Press Menu to play.':
      'A to join · Menu to start with '+(4-count)+(count===3?' bot':' bots')+'.')
    let player=0
    pads.seats.forEach((pad,i)=>{
      const el=$('roster').children[i],team=i<2?'Tide':'Coral'
      const lost=!pad&&!joining&&game.seats.includes(i)
      el.classList.toggle('ready',!!pad)
      el.classList.toggle('lost',lost)
      label(el.firstElementChild,(pad||lost?'P'+(++player)+' · ':'')+team)
      label(el.lastElementChild,pad?'Ready':lost?'Reconnect':'Bot')
    })
  }else{
    label($('title'),state==='paused'?'Paused':game.blue>game.orange?'Tide wins!':'Coral wins!')
    label($('copy'),'Tide  '+game.blue+'   –   '+game.orange+'  Coral   •   Menu to '+(state==='paused'?'resume':'replay')+'   •   B to exit')
  }
  if(joining){
    label($('teams'),pads.seats[2]?'Y · Play as teammates':'Y · Play against each other')
    label($('go'),'Start match')
    $('difficulty').hidden=count===4
  }
}
function switchTeams(){
  if(state!=='lobby')return
  pads.switchTeams()
  roster()
}
function fill(){
  if(!game.local||!pads.count||!pads.missing(game.seats))return
  game.lineup(pads.mask)
  snap=true
  play()
}
function choose(index){
  level=(index+3)%3
  modes.forEach((button,i)=>button.setAttribute('aria-pressed',String(i===level)))
}
function play(){
  if(help.open||settings?.dialog.open||!['menu','lobby','finished','paused'].includes(state))return
  const local=state==='lobby'||game.local
  if(local&&(!pads.count||(game.local&&pads.missing(game.seats))))return
  sound.start()
  if(state!=='paused'){
    game.start(level,crypto.getRandomValues(new Uint32Array(1))[0],local?pads.mask:0)
    bank=ttl=0;snap=true
    sound.event(game,'count',-1)
  }
  change('playing')
}
function pause(){
  if(state==='playing')change('paused')
}
function toggleView(){
  if(game.local)return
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
$('local').onclick=lobby
$('teams').onclick=switchTeams
$('fill').onclick=fill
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
const pace=new Pace()
let quality=preferences(),settings,frames=0,sampleTime=0
function configure(values){
  quality=values
  model.configure(values)
  sound.configure(values)
  pace.reset()
  frames=sampleTime=0
  $('stats').hidden=true
}
function openSettings(pad=false){
  if(help.open||!settings)return
  pause()
  settings.open(pad)
}
$('settings').onclick=()=>openSettings()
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
  if(settings?.dialog.open||help.open||e.ctrlKey||e.metaKey||e.altKey||state==='loading')return
  if(e.code==='Tab')return
  if(e.repeat){if(state==='playing')e.preventDefault();return}
  padInput=false;touch(false)
  if(e.code==='KeyG')return openSettings()
  if(e.code==='KeyF')return toggleFull()
  if(e.code==='KeyM')return sound.mute()
  if(e.code==='KeyN')return next()
  if(e.code==='KeyL')return toggleRepeat()
  if(state!=='playing'){
    if(e.code==='Escape'&&state==='lobby'){e.preventDefault();change('menu');return}
    if(e.code==='Escape'&&state==='paused'){e.preventDefault();play()}
    if(e.code==='Enter'&&!e.target.closest('button,a')){e.preventDefault();play()}
    if((state==='menu'||state==='lobby')&&['ArrowLeft','ArrowRight'].includes(e.code)){
      e.preventDefault();choose(level+(e.code==='ArrowLeft'?-1:1))
    }
    return
  }
  e.preventDefault()
  if(game.local){if(e.code==='Escape'||e.code==='KeyP')pause();return}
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
  if(game?.local)return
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
  if(state!=='playing'||game.local)return
  if(e.pointerType==='mouse' && e.buttons && !e.target.closest('.tool'))mouseMask(e)
  if(e.pointerId===stick?.id)updateStick(e)
})
for(const type of ['pointerup','pointercancel'])window.addEventListener(type,e=>{
  if(e.pointerType==='mouse'){held=0;mouseMask.last=0}
  pointers.delete(e.pointerId)
  if(stick?.id===e.pointerId){stick=null;axis=[0,0];$('stick').removeAttribute('style');$('stick').firstElementChild.removeAttribute('style')}
  for(const btn of buttons)if(![...pointers.values()].includes(+btn.dataset.action))btn.classList.remove('held')
})
window.addEventListener('gamepaddisconnected',e=>{
  pads.remove(e.gamepad.index)
  if(game?.local&&pads.missing(game.seats)){
    pause()
    if(state==='paused')roster()
  }
})
function actions(p){
  return ((p.edge(2)||p.edge(7))?1:0)|(p.edge(0)?2:0)|(p.edge(5)?8:0)
}
function pad(){
  const devices=pads.poll(navigator.getGamepads?.()||[])
  padAxis=[0,0];padDive=false
  if(game.local&&pads.missing(game.seats)&&state==='playing')return pause()
  if(document.hidden)return
  if(help.open){
    if(devices.some(p=>p.edge(0)||p.edge(1)))help.close()
    return
  }
  if(settings.dialog.open){
    // Keep the pause roster accurate if a controller goes away while
    // another player is adjusting settings.
    if(game.local||state==='lobby')roster()
    return settings.pad(devices)
  }
  if(state!=='playing'&&devices.some(p=>p.edge(5)))return openSettings(true)
  if(state==='lobby'||game.local){
    if(state==='playing'){
      if(pads.seats.some(p=>p?.edge(9)))return pause()
      for(const i of game.seats){
        const pad=pads.seats[i]
        pad.taps|=actions(pad)
        if(pad.edge(3)){
          const p=game.players[i]
          p.wide=!p.wide;p.snap=true
        }
      }
    }else{
      const joining=state==='lobby'
      if(devices.some(p=>p.edge(1)))return change('menu')
      if(joining){
        pads.compact()
        if(devices.some(p=>p.edge(3)))switchTeams()
        if(devices.some(p=>p.edge(14)))choose(level-1)
        if(devices.some(p=>p.edge(15)))choose(level+1)
      }else if(pads.missing(game.seats)&&pads.seats.some(p=>p?.edge(2)))return fill()
      // A joins in the lobby. Only Start can kick off, so a second press
      // cannot accidentally launch while the other players are joining.
      const resume=!joining&&!pads.missing(game.seats)
      for(const p of devices)if(p.edge(0))pads.join(p,joining?null:game.seats)
      roster()
      if(pads.seats.some(p=>p?.edge(9)||(resume&&p?.edge(0))))play()
    }
    return
  }
  if(state==='menu'&&devices.some(p=>p.edge(2)))return lobby()
  const p=devices[0]
  if(state==='playing'&&solo&&solo!==p&&padInput)pause()
  solo=p
  if(!p)return
  padAxis=[p.x,p.y]
  if(p.x||p.y||p.down.some(Boolean)){padInput=true;touch(false)}
  if(state==='playing'){
    if(p.edge(9))return pause()
    taps|=actions(p)
    if(p.edge(3))toggleView()
    if(p.edge(15))next()
    if(p.edge(4))toggleRepeat()
    padDive=p.dive
  }else{
    if(state==='menu'){if(p.edge(14))choose(level-1);if(p.edge(15))choose(level+1)}
    if(p.edge(1)&&state!=='menu')return change('menu')
    if(p.edge(3))help.showModal()
    if(p.edge(0)||p.edge(9))play()
  }
}
function input(){
  const down=(a,b)=>keys.has(a)||keys.has(b)
  if(stick)return axis
  if(padAxis[0]||padAxis[1])return padAxis
  return [down('KeyW','ArrowUp')-down('KeyS','ArrowDown'),down('KeyD','ArrowRight')-down('KeyA','ArrowLeft')]
}
function effect(name,x,y,z,i){
  sound.event(game,name,i);model.event(name,x,y,z,i)
  if(!game.local && i===0 && (name==='block'||name==='smash'))tell(name==='block'?'Block!':'Air smash!')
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
  label(message.lastElementChild,ready?game.ot?'Sudden death':game.local?'Attack the opposite color':'Attack the orange net':'')
  if(game.local){
    game.seats.forEach((seat,i)=>{
      const p=game.players[seat],pane=panes[i],bonus=p.surge>0&&!p.dash
      label(pane.badge,'P'+(i+1)+' · '+(seat<2?'Tide':'Coral')+(p.wide?' / Wide':p.down?' / Dive':p.ride?' / Ride':''))
      label(pane.dashLabel,bonus?'Surge':'Dash')
      pane.dash.style.transform='scaleX('+(bonus?1:Math.max(0,1-p.cool/1.16))+')'
      pane.block.style.transform='scaleX('+Math.max(0,1-p.blockCool/1.45)+')'
      markers(p,b,i,p.wide,goal,pane.arrow,pane.locator,pane.you)
    })
    return
  }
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
  markers(p,b,0,game.wide,goal,$('arrow'),$('locator'),$('you'))
}
function markers(p,b,i,wide,goal,arrow,locator,you){
  const pad=game.local?35:90
  const {x,y,radius,behind,w,h}=model.project(b.x,b.y,b.z,i)
  const off=behind||x<20||x>w-20||y<26||y>h-26||(!game.local&&y<75&&Math.abs(w/2-x)<190)
  arrow.hidden=!off||goal
  locator.hidden=off||goal||!p.down||wide
  if(off){
    const a=Math.atan2(y-h/2,x-w/2)+(behind?Math.PI:0)
    const d=Math.min((w/2-43)/Math.abs(Math.cos(a)),(h/2-48)/Math.abs(Math.sin(a)))
    put(arrow,w/2+Math.cos(a)*d,Math.max(pad,h/2+Math.sin(a)*d))
    arrow.style.transform='translate(-50%,-50%) rotate('+a+'rad)'
  }else if(p.down){
    put(locator,x,y)
    locator.style.width=locator.style.height=2*Math.min(145,Math.max(18,radius+7))+'px'
  }
  const user=model.project(p.x,p.y,p.z+190,i)
  you.hidden=goal||(!wide&&!p.ride)||user.behind||user.y<pad||(Math.abs(user.x-x)<48&&Math.abs(user.y-y)<64)
  put(you,user.x,user.y)
}
let menuTime=0
function frame(at){
  const wallTime=Math.max(0,(at-previous)/1000);previous=at
  const elapsed=Math.min(.15,wallTime)
  pad()
  if(state==='playing'){
    const [x,y]=input()
    const actions=held|(keys.has('KeyE')||padDive||[...pointers.values()].includes(4)?4:0)
    bank+=elapsed;ttl-=elapsed
    while(bank>=tick){
      const live=game.phase===1
      if(game.local){
        game.stepLocal(pads.seats,effect)
        if(live)for(const i of game.seats)pads.seats[i].taps=0
      }else{
        game.step(x,y,taps|actions,effect)
        if(live)taps=0
      }
      bank-=tick
      if(game.phase===3)break
    }
    sound.update(game)
    if(quality.fps)sampleTime+=wallTime
    const present=pace.advance(elapsed,quality.limit,snap||game.phase===3)
    if(present||snap){
      model.draw(game,present,snap);snap=false;hud()
      if(quality.fps){
        frames++
        if(sampleTime>=.5){
          const canvas=$('pool')
          $('stats').textContent=Math.round(frames/sampleTime)+' FPS  ·  '+canvas.width+' × '+canvas.height
          $('stats').hidden=false;frames=sampleTime=0
        }
      }
    }
    if(game.phase===3){sound.say(game.blue>game.orange?9:10,true);change('finished')}
  }else if(state==='menu'||state==='lobby'){
    if(settings.dialog.open||help.open)return requestAnimationFrame(frame)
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
  ;[model,game]=await Promise.all([Promise.all([get('reef.bin'),get('detail.bin?v=2')]).then(args=>arena(pool,...args)),get('match.wasm?v=5').then(loadMatch)])
  configure(quality)
  settings=setupSettings(quality,configure)
  change('menu')
  frame(performance.now())
}
boot().catch(error)
