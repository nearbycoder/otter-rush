const fs=require('node:fs')
module.exports=async({mode,p,assert,state,tap,start,frame,bench})=>{
  const click=id=>p.locator('#'+id).click()
  const key=k=>p.keyboard.press(k)
  const snap=async name=>{
    await frame();fs.mkdirSync('Saved/Pass6',{recursive:true})
    await p.screenshot({path:'Saved/Pass6/'+name+'.png'})
  }
  const setup=async (w,h,res=3)=>{
    await p.setViewportSize({width:w,height:h})
    await key('g');await p.selectOption('#resolution',String(res));await click('apply')
  }
  const held=(button,v)=>p.evaluate(([button,v])=>{for(const pad of pads)pad.buttons[button].pressed=v},[button,v])
  const diving=()=>p.waitForFunction(()=>[...document.querySelectorAll('.badge')].every(el=>el.textContent.includes('Dive')),null,{timeout:4500})
  if(mode==='dives'){
    await setup(3840,2160);await start(4)
    await bench('surface')
    const count=Number(process.env.DIVES)||3
    for(let i=0;i<count;i++){
      if(i)await p.waitForTimeout(2050)
      await held(6,true);await diving()
      await p.waitForTimeout(310)
      const sample=await p.evaluate(()=>window.sample(24,true))
      await held(6,false)
      console.log('Dive',i+1,JSON.stringify(sample))
      assert(sample,'Dive ended before sample completed')
      assert.deepEqual(sample.size,[3840,2160])
    }
  }else if(mode==='warm'){
    const initial=await p.evaluate(()=>shaders)
    await start(4)
    const surface=await p.evaluate(()=>shaders)
    await held(6,true);await diving();await p.waitForTimeout(450)
    await held(6,false);await tap(3,1);await p.waitForTimeout(550)
    const underwater=await p.evaluate(()=>shaders)
    console.log({initial,surface,underwater})
    assert(surface>0)
    assert.equal(underwater,surface,'new shaders compiled during the first dive')
  }else if(mode==='context'){
    await start(2);await tap(3,1)
    const before=await p.innerText('#clock')
    await p.evaluate(()=>{
      const ext=document.querySelector('#pool').getContext('webgl2').getExtension('WEBGL_lose_context')
      window.restore=()=>ext.restoreContext()
      ext.loseContext()
    })
    await state('paused');await p.locator('#recovery').waitFor({state:'visible'})
    await p.waitForTimeout(450);await p.evaluate(()=>restore())
    await p.locator('#recovery').waitFor({state:'hidden'})
    await state('paused')
    assert.equal(await p.innerText('#clock'),before)
    await tap(9,1);await state('playing')
    assert((await p.locator('.badge').nth(1).textContent()).includes('Wide'))
    await snap('Restore')
    await bench('restored pair')
  }else if(mode==='boundaries'){
    await click('go');await state('playing')
    await key('Shift');await key('q')
    await p.waitForFunction(()=>document.getElementById('clock').textContent==='1:59')
    const ready=selector=>p.locator(selector).evaluate(el=>el.style.transform==='scaleX(1)')
    assert(await ready('#dash'));assert(await ready('#block'))
    await key('Shift');await frame();assert(!await ready('#dash'))
    await key('Escape');await click('leave')
    await tap(2);await tap(0);await tap(0,1);await tap(9)
    await tap(5,1)
    await p.waitForFunction(()=>document.getElementById('clock').textContent==='1:59')
    const block='.pane:nth-child(2) .charge span:last-child i'
    assert(await ready(block));await tap(5,1);assert(!await ready(block))
  }else if(mode==='feedback'){
    await tap(2);for(let i=0;i<4;i++)await tap(0,i)
    await p.evaluate(()=>{pads[0].axes[1]=-1})
    await tap(9);await state('playing')
    await p.waitForFunction(()=>document.querySelector('#clock').textContent==='1:59')
    await p.waitForTimeout(870);await tap(2)
    const call=p.locator('.pane .impact:visible')
    await call.waitFor({timeout:3200})
    assert.equal(await call.textContent(),'Power shot!')
    assert.equal(await p.locator('.pane:first-child .impact:visible').count(),1)
    await p.waitForTimeout(170);await snap('Impact')
    await call.waitFor({state:'hidden',timeout:2100})
  }else if(mode==='meter'){
    await start(1);await p.keyboard.down('e')
    await p.waitForFunction(()=>document.querySelector('#dashLabel').textContent==='Hold dive')
    await p.waitForFunction(()=>document.querySelector('#dashLabel').textContent==='Release')
    await snap('Surge')
    await p.keyboard.up('e')
    await p.waitForFunction(()=>document.querySelector('#dashLabel').textContent==='Surge')
    await key('Shift');await frame()
    assert.equal(await p.textContent('#dashLabel'),'Dash')
    await key('Escape');await click('leave')
    await start(4);await held(6,true)
    await p.waitForFunction(()=>[...document.querySelectorAll('.pane .charge b')].every(e=>e.textContent==='Release'))
    await held(6,false);await frame()
    assert.equal(await p.locator('.charge .surge').count(),4)
  }else if(mode==='audio'){
    await p.evaluate(()=>{
      window.audioTest={started:0,aborted:0,loops:0,attempts:0,ended:0}
      const fetch=window.fetch.bind(window),play=AudioBufferSourceNode.prototype.start
      window.fetch=(path,options)=>{
        if(path==='beat6.bin'){
          audioTest.started++
          return new Promise((_,reject)=>options.signal.addEventListener('abort',()=>{
            audioTest.aborted++;reject(options.signal.reason)
          }))
        }
        if(path==='beat7.bin'&&!audioTest.attempts++)return Promise.reject(Error('test interruption'))
        return fetch(path,options)
      }
      AudioBufferSourceNode.prototype.start=function(...args){
        if(this.loop){
          audioTest.loops++
          this.addEventListener('ended',()=>audioTest.ended++)
        }
        return play.apply(this,args)
      }
    })
    await start(1)
    await p.waitForFunction(()=>audioTest.loops===1)
    await key('n');await key('n')
    await p.waitForFunction(()=>audioTest.ended===1,null,{timeout:8500})
    assert.deepEqual(await p.evaluate(()=>audioTest),{started:1,aborted:1,loops:2,attempts:2,ended:1})
    await key('Escape');await state('paused')
    assert.match(await p.innerText('#music'),/Extra Time/)
    await key('Escape');await state('playing')
  }else if(mode==='pressure'){
    await key('g');await p.selectOption('#limit','30');await click('fps');await click('apply')
    await start(1)
    const expectRate=async()=>p.waitForFunction(()=>/^(29|30|31) FPS.*3[34][.][0-9] ms p95/.test(document.getElementById('stats').textContent))
    await expectRate();console.log(await p.innerText('#stats'))
    await key('Escape');await state('paused')
    assert(await p.locator('#stats').isHidden())
    await p.waitForTimeout(850);await key('Escape');await state('playing')
    assert(await p.locator('#stats').isHidden())
    await expectRate();console.log(await p.innerText('#stats'))
  }else if(mode==='views'){
    await setup(1261,719,2)
    await start(4);await tap(3,1);await tap(3,3)
    await held(6,true)
    await p.waitForTimeout(530)
    const check=async()=>p.evaluate(()=>[...document.querySelectorAll('.pane:not([hidden])')].map(el=>{
      const pane=el.getBoundingClientRect()
      const marks=[...el.querySelectorAll('.arrow:not([hidden]),.locator:not([hidden]),.you:not([hidden])')]
      for(const mark of marks){
        const box=mark.getBoundingClientRect()
        const x=box.x+box.width*.5-pane.x,y=box.y+box.height*.5-pane.y
        if(!(box.width>0&&x>0&&x<pane.width&&y>0&&y<pane.height))throw Error(mark.outerHTML)
      }
      return marks.map(m=>m.className)
    }))
    const marks=await check()
    console.log('Mixed views',marks)
    assert.equal(marks.length,4)
    for(let i=0;i<4;i++)assert.equal(marks[i].includes('locator'),i%2===0)
    await held(6,false)
    await p.evaluate(()=>{pads.forEach((pad,i)=>{pad.axes=[i%2?1:-1,-.5]})})
    for(const [width,height] of [[867,389],[511,825],[1441,811]]){
      await p.setViewportSize({width,height});await frame()
      for(let i=0;i<16;i++){await frame();await check()}
    }
    await snap('Views')
  }else if(mode==='roster'){
    const idle=async()=>{
      const writes=await p.evaluate(async()=>{
        let count=0
        const watch=new MutationObserver(records=>count+=records.length)
        for(const id of ['roster','go','copy','title','teams','fill','difficulty']){
          watch.observe(document.getElementById(id),{subtree:true,attributes:true,childList:true,characterData:true})
        }
        for(let i=0;i<30;i++)await new Promise(resolve=>requestAnimationFrame(resolve))
        watch.disconnect()
        return count
      })
      console.log('idle writes over 30 frames',writes)
      assert.equal(writes,0)
    }
    await tap(2);await state('lobby');await idle()
    await tap(0);await tap(0,1);await tap(3,1)
    assert.match(await p.innerText('#teams'),/teammates/i)
    await idle()
    await tap(9);await state('playing');await tap(3,1)
    await p.evaluate(()=>{pads[0].connected=false})
    await state('paused');await idle()
    assert.match(await p.innerText('#title'),/disconnected/i)
    await tap(2,1);await state('playing')
    assert.equal(await p.locator('.pane:visible').count(),1)
    assert.match(await p.innerText('.pane:visible .badge'),/Coral.*Wide/i)
    await tap(9,1);await state('paused');await idle()
  }else throw Error(mode)
  console.log('PASS',mode)
}
