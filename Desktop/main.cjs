const {app, BrowserWindow, protocol, session, Menu} = require('electron')
const path = require('node:path')
const fs = require('node:fs/promises')

const smoke = process.argv.includes('--test-arena')
if (smoke) {
  // Package checks must not overwrite the player's graphics or audio settings.
  app.setPath('userData',require('node:fs').mkdtempSync(path.join(app.getPath('temp'),'otter-smoke-')))
  if(process.platform!=='darwin')app.commandLine.appendSwitch('use-angle','swiftshader')
  app.commandLine.appendSwitch('enable-unsafe-swiftshader')
  app.commandLine.appendSwitch('autoplay-policy','no-user-gesture-required')
}
protocol.registerSchemesAsPrivileged([{scheme:'otter',privileges:{
  standard:true,secure:true,supportFetchAPI:true,corsEnabled:true
}}])
const types = {
  '.html':'text/html; charset=utf-8','.css':'text/css','.js':'text/javascript',
  '.bin':'application/octet-stream','.wasm':'application/wasm','.webp':'image/webp',
  '.woff2':'font/woff2','.svg':'image/svg+xml'
}
async function serve(request) {
  const url=new URL(request.url),file=url.pathname
  const type=types[path.extname(file)]
  if(url.host!=='arena'||!type||!/^\/(play|fonts|images)\/[\w.-]+$/.test(file))return new Response('',{status:404})
  try{
    const bytes=await fs.readFile(path.join(__dirname,'static',file))
    return new Response(bytes,{headers:{'Content-Type':type}})
  }catch{return new Response('',{status:404})}
}
function fail(error){
  console.error(error)
  app.exit(1)
}
async function launch(){
  const win=new BrowserWindow({
    title:'Otter Rush',width:smoke?420:1440,height:smoke?265:900,minWidth:smoke?340:640,minHeight:smoke?210:360,
    backgroundColor:'#031337',show:!smoke,icon:path.join(__dirname,'app.png'),
    webPreferences:{sandbox:true,nodeIntegration:false,contextIsolation:true,backgroundThrottling:!smoke}
  })
  win.webContents.setWindowOpenHandler(()=>({action:'deny'}))
  win.webContents.on('will-navigate',event=>event.preventDefault())
  if(smoke){
    setTimeout(()=>fail('Arena failed to finish the smoke test before timeout'),255000).unref()
    win.webContents.on('render-process-gone',(_,info)=>fail(info.reason))
    win.webContents.on('console-message',(details)=>{
      if(details.level==='error')fail(details.message)
    })
  }
  await win.loadURL('otter://arena/play/index.html')
  if(smoke){
    // Exercise the actual shipped files, including the WebAssembly module and shaders.
    console.log('Loaded',win.webContents.getURL())
    win.webContents.on('did-fail-load',(_event,code,err)=>fail(code+' '+err))
    const result=await win.webContents.executeJavaScript(`(async()=>{
      const wait=async f=>{
        for(let i=0;!f();i++){
          if(i>695)throw Error('Failed to advance: '+document.body.innerText)
          await new Promise(r=>setTimeout(r,80))
        }
      }
      const el=id=>document.getElementById(id)
      await wait(()=>document.body.dataset.state==='menu')
      await document.fonts.ready
      const initial=el('pool').width
      el('settings').click()
      if(!el('options').open)throw Error('Missing settings menu')
      el('presets').children[0].click()
      el('apply').click()
      const reduced=el('pool').width
      if(reduced>=initial||reduced===0)throw Error('Render scale did not change')
      el('settings').click()
      el('reset').click()
      el('cancel').click()
      if(el('pool').width!==reduced)throw Error('Cancelled settings applied')
      el('settings').click()
      el('reset').click()
      el('apply').click()
      if(el('pool').width!==initial)throw Error('Render scale did not recover')
      el('go').click()
      await wait(()=>el('clock').textContent.startsWith('1:'))
      el('view').click()
      await wait(()=>el('view').textContent==='Chase')
      el('pause').click()
      const solo=[document.body.dataset.state,el('clock').textContent,el('pool').width]
      el('leave').click()
      const pads=Array(6).fill(null)
      const connect=index=>pads[index]={index,id:'Test',connected:true,axes:[0,0],
        buttons:Array.from({length:17},()=>({pressed:false,value:0}))}
      const frame=()=>new Promise(r=>requestAnimationFrame(r))
      const press=async(i,key=0)=>{
        pads[i].buttons[key].pressed=true
        await frame()
        pads[i].buttons[key].pressed=false
        await frame()
      }
      for(const i of [0,1,3,4])connect(i)
      navigator.getGamepads=()=>pads
      await press(1,2)
      for(const i of [4,4,0,3])await press(i)
      if(el('go').hidden||document.querySelectorAll('#roster .ready').length!==3)throw Error('Invalid pad assignment')
      await press(1)
      await press(3,9)
      await press(0,3)
      if(el('panes').hidden||!el('panes').children[1].innerText.includes('WIDE'))throw Error('Split view failed')
      await press(3,9)
      await press(3,5)
      if(!el('options').open)throw Error('Missing split settings')
      await press(3,1)
      if(el('options').open||document.body.dataset.state!=='paused')throw Error('Settings resumed local match')
      await press(3,9)
      pads[3]=null
      await frame()
      if(document.body.dataset.state!=='paused'||!el('go').hidden)throw Error('Disconnect did not pause')
      connect(5)
      await press(5)
      await press(5,9)
      if(document.body.dataset.state!=='playing')throw Error('Controller rejoin failed')
      await press(5,9)
      await press(5,1)
      for(const count of [1,2,3]){
        await press(1,2)
        if(!el('go').hidden)throw Error('Empty lobby allowed kickoff')
        for(const i of [4,0,5].slice(0,count))await press(i)
        if(count===2)await press(4,3)
        if(el('go').hidden||document.querySelectorAll('#roster .ready').length!==count)throw Error('Bot fill failed')
        await press(4,9)
        const panes=document.querySelectorAll('.pane:not([hidden])')
        if(panes.length!==count||document.body.dataset.state!=='playing')throw Error('Incorrect local view count')
        if(count===2&&!panes[1].classList.contains('coral'))throw Error('Opponent assignment failed')
        await press(4,9)
        await press(4,1)
      }
      return solo
    })()`,true)
    if(result[0]!=='paused'||!result[2])throw Error('Unexpected match state '+result)
    console.log('Verified offline settings, scale, reset, kickoff, pause, one to four controllers, bot fill, camera switch and rejoin',result)
    app.exit(0)
  }
}
app.whenReady().then(async()=>{
  protocol.handle('otter',serve)
  session.defaultSession.setPermissionRequestHandler((_c,permission,done)=>done(permission==='fullscreen'))
  Menu.setApplicationMenu(process.platform==='darwin'?Menu.buildFromTemplate([{role:'appMenu'},{role:'windowMenu'}]):null)
  await launch()
}).catch(fail)
app.on('window-all-closed',()=>app.quit())
