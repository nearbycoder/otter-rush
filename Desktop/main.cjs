const {app, BrowserWindow, protocol, session, Menu} = require('electron')
const path = require('node:path')
const fs = require('node:fs/promises')

const smoke = process.argv.includes('--test-arena')
if (smoke) {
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
    setTimeout(()=>fail('Arena failed to start before the smoke test timeout'),210000).unref()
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
      el('go').click()
      await wait(()=>el('clock').textContent.startsWith('1:'))
      el('view').click()
      await wait(()=>el('view').textContent==='Chase')
      el('pause').click()
      return [document.body.dataset.state,el('clock').textContent,el('pool').width]
    })()`,true)
    if(result[0]!=='paused'||!result[2])throw Error('Unexpected match state '+result)
    console.log('Verified offline launch, kickoff, view and pause',result)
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
