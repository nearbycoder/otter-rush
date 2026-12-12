// Run with playwright-core available. Set BROWSER=webkit for the WebKit checks.
const assert=require('node:assert/strict')
const path=require('node:path')
const {chromium,webkit}=require('playwright-core')
const target=process.env.SITE_URL||'https://local.test/'
const safari=process.env.BROWSER==='webkit'

async function run(){
  const browser=await (safari?webkit:chromium).launch({
    headless:true,...(safari?{}:{executablePath:process.env.CHROME||'/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'})
  })
  try{
    const p=await browser.newPage({isMobile:true,hasTouch:true,deviceScaleFactor:2,
      viewport:{width:390,height:844},reducedMotion:'reduce'})
    const errors=[]
    p.on('pageerror',e=>errors.push(e.message))
    await p.route('https://local.test/**',r=>{
      const {pathname}=new URL(r.request().url())
      return r.fulfill({path:path.join('docs',pathname,pathname.endsWith('/')?'index.html':'')})
    })
    const cdp=safari?null:await p.context().newCDPSession(p)
    const touches=(type,touchPoints=[])=>cdp.send('Input.dispatchTouchEvent',{type,touchPoints})
    const scale=()=>p.evaluate(()=>visualViewport.scale)
    async function doubleTap(x,y){
      await p.evaluate(()=>{
        window.tapResults=[]
        window.onTouchResult=e=>tapResults.push(e.defaultPrevented)
        window.addEventListener('touchend',onTouchResult)
      })
      await p.touchscreen.tap(x,y)
      await p.waitForTimeout(90)
      await p.touchscreen.tap(x+3,y+2)
      return p.evaluate(()=>{
        window.removeEventListener('touchend',onTouchResult)
        return tapResults
      })
    }
    async function checkZoom(x,y){
      assert.equal(await scale(),1)
      // WebKit exposes pinch events separately from individual touch points.
      for(const type of ['gesturestart','gesturechange','dblclick']){
        assert(await p.evaluate(type=>!document.body.dispatchEvent(
          new Event(type,{bubbles:true,cancelable:true})),type))
      }
      if(cdp){
        for(let d=16;d<=160;d+=12){
          await touches(d===16?'touchStart':'touchMove',[{id:1,x:x-d,y},{id:2,x:x+d,y}])
        }
        await touches('touchEnd')
        await p.waitForTimeout(350)
        assert.equal(await scale(),1,'pinch changed the viewport scale')
      }
      // A desktop engine can report a scale of 1 even if neither tap was
      // canceled. Verify the actual browser default on each touch release.
      assert.deepEqual(await doubleTap(x,y),[false,true])
      await p.waitForTimeout(350)
      assert.equal(await scale(),1,'double tap changed the viewport scale')
    }
    await p.goto(target)
    await p.evaluate(()=>document.fonts.ready)
    for(const [width,height] of [[390,844],[864,542]]){
      await p.setViewportSize({width,height})
      const art=p.locator('.team')
      await art.evaluate(img=>img.decode())
      // A decoded image with a valid box could still paint solid blue on iOS.
      const clip={x:Math.floor(width*.65),y:150,width:90,height:90}
      const visible=await p.screenshot({clip})
      await art.evaluate(img=>img.style.visibility='hidden')
      const blank=await p.screenshot({clip})
      await art.evaluate(img=>img.style.removeProperty('visibility'))
      assert(!visible.equals(blank),'hero was not painted at width '+width)
      await checkZoom(Math.floor(width/2),230)
    }
    if(cdp){
      await p.touchscreen.tap(620,420)
      await touches('touchStart',[{id:1,x:620,y:420}])
      for(let y=400;y>=130;y-=20)await touches('touchMove',[{id:1,x:620,y}])
      await touches('touchEnd')
      await p.waitForFunction(()=>scrollY>100)
    }
    await p.locator('.hero-link').tap()
    await p.locator('#movie[open] .close').tap()
    await p.locator('.shots a').first().tap()
    if(cdp){
      await touches('touchStart',[{id:1,x:530,y:210}])
      await touches('touchMove',[{id:1,x:330,y:210}])
      await touches('touchEnd')
      await p.waitForFunction(()=>document.querySelector('.viewer-bar span').textContent.startsWith('2 /'))
    }
    await p.locator('#viewer .close').tap()
    console.log('PASS painted artwork, zoom guards and media dialogs')
    if(cdp){
      await p.locator('.hero .cta').tap()
      await p.waitForSelector('body[data-state=menu]')
      await p.locator('#settings').tap()
      assert(await p.locator('#resolution').evaluate(s=>parseFloat(getComputedStyle(s).fontSize)>=16))
      await p.locator('#cancel').tap()
      await p.locator('#go').tap()
      await p.waitForSelector('body[data-state=playing]')
      await checkZoom(432,220)
      const view=p.locator('#view'),label=await view.textContent(),rect=await view.boundingBox()
      await view.evaluate(button=>{
        window.viewClicks=0
        button.addEventListener('click',()=>window.viewClicks++)
      })
      assert.deepEqual(await doubleTap(rect.x+rect.width/2,rect.y+rect.height/2),[false,false])
      await p.waitForTimeout(200)
      assert.equal(await p.evaluate(()=>window.viewClicks),2)
      assert.equal(await view.textContent(),label)
      const box=await p.locator('[data-action="1"]').boundingBox()
      const stick={id:1,x:100,y:350},dash={id:2,x:box.x+box.width/2,y:box.y+box.height/2}
      await p.evaluate(()=>{
        window.dashes=0
        document.querySelector('[data-action="1"]').addEventListener('pointerdown',()=>window.dashes++)
      })
      assert.deepEqual(await doubleTap(dash.x,dash.y),[false,true])
      assert.equal(await p.evaluate(()=>window.dashes),2)
      await p.waitForSelector('.held',{state:'detached'})
      await touches('touchStart',[stick])
      stick.y-=60
      await touches('touchMove',[stick])
      await touches('touchStart',[stick,dash])
      assert.equal(await p.locator('[data-action="1"].held').count(),1)
      await touches('touchEnd')
      await p.waitForSelector('.held',{state:'detached'})
      assert.equal(await scale(),1)
      console.log('PASS single-finger scroll, gallery swipe, kickoff and two-finger controls')
    }
    assert.deepEqual(errors,[])
  }finally{await browser.close()}
}
run().catch(e=>{console.error(e);process.exitCode=1})
