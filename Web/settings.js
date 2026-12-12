import {defaults,presets,validate,renderSize} from './quality.js'
const key='otter-rush.settings.v1'
const $=id=>document.getElementById(id)
export function preferences(){
  try{return validate(JSON.parse(localStorage.getItem(key)))}catch{return {...defaults}}
}
export function setupSettings(current,configure){
  // A keyboard user can step through the form with Tab. Native ranges
  // and selects retain their arrow keys, Home and End.
  const dialog=$('options'),tabs=[$('graphicsTab'),$('audioTab')]
  const quick=[...$('presets').children]
  let draft,warning
  for(const [id,title,min=0] of [
    ['scale','Render scale',50],['detail','Model detail'],['crowd','Crowd density'],['spray','Water spray'],
    ['musicMix','Music'],['voiceMix','Announcer'],['effectsMix','Sound effects']
  ]){
    const row=document.createElement('label'),input=document.createElement('input'),value=document.createElement('output')
    input.type='range';input.min=min;input.max=id==='detail'?2:100;input.step=id==='detail'?1:5;input.id=id
    input.setAttribute('aria-label',title)
    value.htmlFor.add(id);value.id=id+'Value'
    row.append(title,input,value)
    $(id.endsWith('Mix')?'channels':'sliders').append(row)
  }
  function refresh(){
    for(const [id,v] of Object.entries(draft)){
      const input=$(id)
      if(id==='fps')input.checked=!!v
      else input.value=v
      if(input.type==='range'){
        const label=id==='detail'?['Low','Medium','High'][v]:v+'%'
        $(id+'Value').value=label
        input.setAttribute('aria-valuetext',label)
      }
    }
    const match=presets.findIndex(set=>Object.keys(set).every(k=>draft[k]===set[k]))
    quick.forEach((el,i)=>el.setAttribute('aria-pressed',String(i===match)))
    $('hint').textContent=(match<0?'Custom • ':'')+(draft.resolution?
      'The limit applies before render scale. Menus and scores stay at screen resolution.':
      'Auto lowers render scale during demanding play and restores it as performance recovers.')
    const canvas=$('pool')
    const target=renderSize(canvas.clientWidth,canvas.clientHeight,devicePixelRatio,draft.resolution,draft.scale)
    $('buffer').textContent=(draft.resolution?'':'Max ')+target.join(' × ')
  }
  new ResizeObserver(()=>{if(dialog.open)refresh()}).observe($('pool'))
  const tab=i=>{
    $('graphics').hidden=i===1;$('mix').hidden=i===0
    tabs.forEach((el,j)=>el.setAttribute('aria-pressed',String(i===j)))
  }
  tabs.forEach((el,i)=>el.onclick=()=>tab(i))
  quick.forEach((el,i)=>el.onclick=()=>{Object.assign(draft,presets[i]);refresh()})
  dialog.oninput=e=>{
    const {id,value,checked}=e.target
    if(!Object.hasOwn(defaults,id))return
    draft[id]=id==='fps'?+checked:+value;refresh()
  }
  dialog.onpointerdown=()=>dialog.classList.remove('pad')
  $('reset').onclick=()=>{draft={...defaults};refresh()}
  $('cancel').onclick=()=>dialog.close()
  $('apply').onclick=()=>{
    current=validate(draft)
    configure(current)
    try{localStorage.setItem(key,JSON.stringify(current))}
    catch{
      $('saveWarning').hidden=false;clearTimeout(warning)
      warning=setTimeout(()=>$('saveWarning').hidden=true,4000)
    }
    dialog.close()
  }
  function open(pad=false){
    if(dialog.open)return
    draft={...current};tab(0);refresh()
    dialog.classList.toggle('pad',pad)
    dialog.showModal();dialog.scrollTop=0;tabs[0].focus()
  }
  function move(step){
    const all=[...dialog.querySelectorAll('button,input,select')].filter(el=>el.getClientRects().length)
    const el=all[(all.indexOf(document.activeElement)+step+all.length)%all.length]
    el.focus();el.scrollIntoView({block:'nearest'})
  }
  function adjust(step){
    const el=document.activeElement
    if(el.type==='range')step>0?el.stepUp():el.stepDown()
    else if(el.type==='checkbox')el.checked=step>0
    else if(el.tagName==='SELECT')el.selectedIndex=Math.min(el.length-1,Math.max(0,el.selectedIndex+step))
    else return move(step)
    el.dispatchEvent(new Event('input',{bubbles:true}))
  }
  function pad(devices){
    const tap=n=>devices.some(p=>p.edge(n))
    if(tap(1))return dialog.close()
    if(tap(9))return $('apply').click()
    if(![0,4,5,12,13,14,15].some(tap))return
    dialog.classList.add('pad')
    if(tap(4)||tap(5)){const i=+tap(5);tab(i);tabs[i].focus()}
    else if(tap(12)||tap(13))move(tap(13)?1:-1)
    else if(tap(14)||tap(15))adjust(tap(15)?1:-1)
    else if(tap(0)){
      const el=document.activeElement
      if(el.type==='range'||el.tagName==='SELECT')move(1)
      else el.click()
    }
  }
  $('settings').disabled=false
  return {open,pad,dialog}
}
