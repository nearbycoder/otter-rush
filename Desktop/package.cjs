const fs=require('node:fs')
const path=require('node:path')
const {execFileSync}=require('node:child_process')
const {packager}=require('@electron/packager')
const config=require('./package.json')
const root=path.resolve(__dirname,'..'),work=path.join(root,'Saved/Desktop')
const dir=path.join(work,'app'),out=path.join(work,'out')
const platform=process.platform
const arch=process.env.OTTER_ARCH||process.arch
async function build(){
  fs.rmSync(dir,{recursive:true,force:true})
  fs.mkdirSync(path.join(dir,'static/images'),{recursive:true})
  for(const file of ['main.cjs','app.png'])fs.copyFileSync(path.join(__dirname,file),path.join(dir,file))
  for(const file of ['play','fonts','images/crest.svg','images/otter-rush.webp','images/rush.webp']){
    fs.cpSync(path.join(root,'docs',file),path.join(dir,'static',file),{recursive:true})
  }
  const {name,productName,version,description,main}=config
  fs.writeFileSync(path.join(dir,'package.json'),JSON.stringify({name,productName,version,description,main}))
  const [dest]=await packager({
    dir,out,arch,platform,name:productName,appBundleId:'com.nearbycoder.otterrush',
    electronVersion:config.devDependencies.electron,overwrite:true,asar:true,prune:false,
    icon:path.join(__dirname,'app.'+({darwin:'icns',linux:'png',win32:'ico'}[platform]))
  })
  const bundle=path.join(dest,productName+'.app')
  if(platform==='darwin'){
    execFileSync('codesign',['--force','--deep','--sign','-',bundle])
    execFileSync('codesign',['--verify','--deep','--strict',bundle])
  }
  const bin=platform==='darwin'?path.join(bundle,'Contents/MacOS',productName):
    path.join(dest,productName+(platform==='win32'?'.exe':''))
  console.log('Package ready',bin)
  if(!process.argv.includes('--skip-smoke')){
    delete process.env.ELECTRON_RUN_AS_NODE;
    execFileSync(bin,['--test-arena'],{stdio:'inherit',timeout:100000,cwd:dest})
  }
}
build().catch(err=>{console.error(err);process.exitCode=1})
