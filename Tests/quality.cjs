// From repo root with playwright-core available. Set CHROME for a non-Mac host.
const {chromium}=require('playwright-core')
const path=require('node:path'),assert=require('node:assert/strict')
const mode=process.argv[2]||'bench'
const target=process.env.GAME_URL||'https://local.test/play/'
async function run(){
 const b=await chromium.launch({headless:true,executablePath:process.env.CHROME||'/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',args:['--enable-unsafe-swiftshader']})
 const p=await b.newPage({viewport:{width:1280,height:720},hasTouch:mode!=='4k'})
 const errors=[]
 p.on('pageerror',e=>{console.error(e);errors.push(String(e))})
 p.on('console',m=>{if(m.type()==='error'){console.error(m.text());errors.push(m.text())}})
 await p.route('https://local.test/**',r=>{
   const url=new URL(r.request().url())
   return r.fulfill({path:path.join('docs',url.pathname,url.pathname.endsWith('/')?'index.html':'')})
 })
 await p.addInitScript(()=>{
   window.pads=Array.from({length:4},(_,index)=>({index,id:'test',connected:true,buttons:Array.from({length:17},()=>({pressed:false,value:0})),axes:[0,0]}))
   navigator.getGamepads=()=>pads
   const proto=WebGL2RenderingContext.prototype
   let draw=0,tris=0,writes=0
   for(const [key,n,k] of [['drawElements',1],['drawArrays',2],['drawElementsInstanced',1,4],['drawArraysInstanced',2,3],['bufferSubData']]){
     const orig=proto[key]
     proto[key]=function(...a){
       if(n){draw++;if(a[0]===4)tris+=a[n]*(k?a[k]:1)/3}
       else writes+=(a[4]||a[2].length)*a[2].BYTES_PER_ELEMENT
       return orig.apply(this,a)
     }
   }
   window.sample=count=>new Promise(resolve=>{
     let last,rows=[]
     function tick(t){
       if(last&&draw){rows.push([t-last,draw,tris,writes])}
       if(draw)last=t
       draw=tris=writes=0
       if(rows.length<count)return requestAnimationFrame(tick)
       const gl=document.querySelector('#pool').getContext('webgl2')
       const ext=gl.getExtension('WEBGL_debug_renderer_info')
       const stats={gpu:ext&&gl.getParameter(ext.UNMASKED_RENDERER_WEBGL),size:[gl.drawingBufferWidth,gl.drawingBufferHeight]}
       for(const [i,key] of ['ms','calls','triangles','bytes'].entries()){
         const list=rows.map(r=>r[i]).sort((a,b)=>a-b)
         stats[key]=[list[count>>1],list[Math.floor(count*.95)]].map(x=>+x.toFixed(2))
       }
       stats.fps=+(1000*count/rows.reduce((s,r)=>s+r[0],0)).toFixed(1)
       resolve(stats)
     }
     requestAnimationFrame(tick)
   })
 })
 try{
   const frame=()=>p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
   const tap=async(k,i=0)=>{for(const on of [true,false]){await p.evaluate(([k,i,on])=>pads[i].buttons[k].pressed=on,[k,i,on]);await frame()}}
   const state=s=>p.waitForFunction(s=>document.body.dataset.state===s,s,{timeout:12000})
   const start=async n=>{
     if(n===1)await p.locator('#go').click()
     else {await tap(2);for(let i=0;i<n;i++)await tap(0,i);await tap(9)}
     await state('playing')
     await p.waitForFunction(()=>document.querySelector('#clock').textContent.startsWith('1:'))
   }
   const bench=async n=>console.log(n,await p.evaluate(n=>sample(n),Number(process.env.FRAMES)||120))
   await p.goto(target)
   await state('menu')
   if(mode==='bench'){
     // Also works against the v0.4.0 quick resolution button for comparison.
     if(await p.locator('#pixels').count())await p.locator('#pixels').click()
     else {await p.keyboard.press('g');await p.locator('#resolution').selectOption('1');await p.locator('#apply').click()}
     for(const n of [1,4]){
       await start(n);await bench(n);await tap(9);await tap(1);await state('menu')
     }
   }else await require('./quality-play.cjs')({mode,p,assert,state,tap,start,frame,bench})
   assert.deepEqual(errors,[])
 }finally{await b.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
