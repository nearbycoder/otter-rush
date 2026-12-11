import * as T from 'three'
import {materials,unpack} from './shading.js'
const rad=Math.PI/180, tau=2*Math.PI, clamp=T.MathUtils.clamp
const vector=(...args)=>new T.Vector3(...args)
const delta=a=>Math.atan2(Math.sin(a),Math.cos(a))
const rise=(a,b,t)=>a+(b-a)*t

// Bake twelve views of the real Blender fans once. One instanced draw animates
// all 3,008 fans without updating the static tiers, railings or roof.
function stands(renderer,models,world,uniforms){
  const atlas=new T.WebGLRenderTarget(512,384,{minFilter:T.LinearMipmapLinearFilter,generateMipmaps:true})
  const stage=new T.Scene(),cam=new T.OrthographicCamera(-48,48,48,-48,1,500)
  cam.up.set(0,0,1);cam.position.set(210,0,71);cam.lookAt(0,0,36)
  const mat=new T.ShaderMaterial({
    side:T.DoubleSide,
    vertexShader:`attribute vec3 enamel; varying vec3 c;
      void main(){c=enamel*(.68+.38*max(dot(normal,normalize(vec3(1.,.4,1.))),0.));
        gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}`,
    fragmentShader:`varying vec3 c;void main(){gl_FragColor=vec4(c,1.);}`
  })
  const fan=new T.Mesh(models.Fan0,mat)
  stage.add(fan)
  renderer.setRenderTarget(atlas)
  renderer.autoClear=false;renderer.setClearColor(0,0);renderer.clear()
  for(let i=0;i<12;i++){
    fan.geometry=models['Fan'+i]
    renderer.setViewport(i%4*128,Math.floor(i/4)*128,128,128)
    renderer.render(stage,cam)
  }
  renderer.setRenderTarget(null);renderer.autoClear=true;renderer.setClearColor(0x082556,1);mat.dispose()
  const places=[],list=[]
  let seed=913
  const rand=()=>((seed=(1664525*seed+1013904223)>>>0)/4294967296)
  for(let i=0;i<16;i++)for(let row=0;row<9;row++){
    const r=1843+row*86,n=Math.round(r*Math.PI/8/41)
    for(let j=0;j<n;j++){
      const a=(i+(j+.45+rand()*.1)/n-.5)*Math.PI/8
      places.push(Math.cos(a)*r*2.18,Math.sin(a)*r*2.18,2.4*(127+row*53+rand()*5)+77)
      list.push(Math.floor(rand()*6)+(Math.cos(a)>0?6:0),a,.9+rand()*.22)
    }
  }
  const geom=new T.InstancedBufferGeometry()
  const quad=new T.PlaneGeometry(1,1)
  geom.setIndex(quad.index)
  for(const key of ['position','uv'])geom.setAttribute(key,quad.attributes[key])
  geom.setAttribute('place',new T.InstancedBufferAttribute(new Float32Array(places),3))
  geom.setAttribute('variant',new T.InstancedBufferAttribute(new Float32Array(list),3))
  const fans=new T.Mesh(geom,new T.ShaderMaterial({
    side:T.DoubleSide, uniforms:{...uniforms,atlas:{value:atlas.texture}},
    vertexShader:`attribute vec3 place,variant; varying vec2 v; varying float light; uniform float Seconds,cheer;
      void main(){
        float angle=variant.y, beat=sin(Seconds*5.+place.x*.006+place.y*.009);
        float wave=pow(.5+.5*cos(angle*4.-Seconds*2.2),9.);
        vec3 p=place;
        float seed=fract(sin(dot(floor(place.xy),vec2(.168,.45)))*182.56);
        p.z+=wave*28.+(beat+1.)*(3.+cheer*29.)-15.;
        p.xy+=vec2(cos(angle),sin(angle))*(seed-.5)*14.;
        vec4 view=modelViewMatrix*vec4(p,1.);
        view.x+=sin(angle*24.+Seconds*2.5+seed*1.3)*(3.2+cheer*6.)+position.y*(seed-.5)*18.;
        view.xy+=position.xy*vec2(188.,207.)*variant.z;
        gl_Position=projectionMatrix*view;
        v=(uv+vec2(mod(variant.x,4.),floor(variant.x/4.)))/vec2(4.,3.);
        float distanceFog=smoothstep(2300.,8500.,-view.z);
        light=(.72+.28*wave+.21*cheer+.23*seed-.18*distanceFog)*smoothstep(-.56,.06,position.y);
      }`,
    fragmentShader:`varying vec2 v; varying float light; uniform sampler2D atlas;
      void main(){vec4 c=texture2D(atlas,v);if(c.a<.45)discard;gl_FragColor=vec4(c.rgb*light+vec3(.025,.057,.116),1.);}`
  }))
  fans.frustumCulled=false
  world.add(fans)
}

function particles(world){
  const max=600,items=[]
  const mesh=new T.InstancedMesh(new T.OctahedronGeometry(1),new T.MeshBasicMaterial(),max)
  mesh.frustumCulled=false;mesh.count=0
  world.add(mesh)
  const dummy=new T.Object3D(),color=new T.Color()
  function spray(x,y,z,n,power,party=false){
    for(let i=0;i<n&&items.length<max;i++){
      const a=Math.random()*tau,r=power*Math.random(),up=power*(.3+Math.random())
      items.push({x,y,z,vx:r*Math.sin(a),vy:r*Math.cos(a),vz:up,party,
        life:party?1.8:.25+Math.random()*.34,size:(party?17:6)+Math.random()*8,
        hue:(party?[0xffd43a,0x49fef3,0xff6640,0xffffff]:[0x75deff,0xffffff,0x43fafa,0xc8f5ff])[i%4]})
    }
  }
  function show(dt){
    let count=0
    for(const p of items){
      p.life-=dt
      if(p.life<=0)continue
      items[count]=p
      p.x+=p.vx*dt;p.y+=p.vy*dt;p.z+=p.vz*dt;p.vz-=dt*(p.party?640:990)
      const size=p.size*Math.min(p.life*6,1)
      dummy.position.set(p.x,p.y,p.z)
      dummy.rotation.set(p.z*.031,p.life*6,p.x*.01)
      dummy.scale.set(size,p.party?size*.27:size,size*(p.party?1.6:1))
      dummy.updateMatrix();mesh.setMatrixAt(count,dummy.matrix)
      mesh.setColorAt(count++,color.setHex(p.hue))
    }
    mesh.count=items.length=count
    mesh.instanceMatrix.needsUpdate=true
    if(mesh.instanceColor)mesh.instanceColor.needsUpdate=true
  }
  return {spray,show,reset:()=>{mesh.count=items.length=0}}
}

export async function arena(canvas,bytes) {
  const models=await unpack(bytes)
  const renderer=new T.WebGLRenderer({canvas,antialias:!matchMedia('(pointer:coarse)').matches,alpha:false,powerPreference:'high-performance'})
  const scene=new T.Scene(), world=new T.Group()
  const cameras=Array.from({length:4},()=>new T.PerspectiveCamera(61,1,9,23000))
  let active=1
  world.scale.y=-1
  scene.add(world)
  for(const camera of cameras)camera.up.set(0,0,1)
  const m=materials(),u=m.uniforms
  u.cheer={value:0}
  const part=(name,material=m.skin,parent=world)=>{
    const mesh=new T.Mesh(models[name],material)
    parent.add(mesh);return mesh
  }
  part('Horizon',m.sky)
  part('Atoll').scale.set(1.65,1.65,1.5)
  part('Coast').scale.set(2.12,2.12,1)
  const pool=part('Lagoon',m.water)
  const floor=part('Lagoon',m.water)
  floor.position.z=-660;floor.scale.set(2,2,1)
  const roof=part('Canopy',m.ribs),glass=part('Glass',m.shell)
  glass.renderOrder=1
  for(let i=0;i<16;i++){
    const a=i*Math.PI/8,k=Math.cos(a)>.01?1:0
    const seats=part('Tribune'+k)
    seats.rotation.z=a;seats.scale.set(2.18,2.18,2.4)
    if(i%8){
      const rail=part('Rail'+k)
      rail.rotation.z=a;rail.scale.set(2.09,2.09,1.6)
    }
  }
  for(let k=0;k<2;k++){
    const goal=part('Goal'+k,m.net)
    goal.position.x=k?3200:-3200;goal.rotation.z=k?0:Math.PI
    goal.scale.set(1.36,1.724,1.858)
    goal.renderOrder=2
  }
  stands(renderer,models,world,u)
  const drops=particles(world),orb=part('Starball')
  orb.scale.setScalar(143/94)
  const swimmers=Array.from({length:4},(_,i)=>{
    const body=part('Otter'+i),joint=id=>part(id+i,m.skin,body)
    const head=joint('Head'),tail=joint('Tail'),feet=[joint('Foot'),joint('Foot')],arms=[joint('Paw'),joint('Paw')]
    arms[0].scale.y=-1
    tail.position.set(-91,0,-3)
    feet.forEach((f,j)=>f.position.set(-76,j?27:-27,0))
    return {body,head,tail,feet,arms,yaw:0,phase:i,lean:0,rot:new T.Quaternion()}
  })
  let frames=0,quality=1,mean=0,trail=0,time=0,mode=0
  const limits=[3840*2160,1920*1080,2560*1440,3840*2160]
  function resolution(value){
    mode=value
    quality=1;frames=mean=0
    size()
  }
  function size(){
    const w=canvas.clientWidth,h=canvas.clientHeight
    const ratio=Math.min(devicePixelRatio,Math.sqrt(limits[mode]/(w*h)))*quality
    const width=Math.max(1,Math.round(w*ratio)),height=Math.max(1,Math.round(h*ratio))
    if(canvas.width===width&&canvas.height===height)return
    renderer.setSize(width,height,false)
    // Setting either drawing-buffer dimension clears the canvas. Repaint even
    // when paused or when a frame-limited menu will skip the next animation tick.
    if(time>0){layout();renderViews()}
  }
  size()
  new ResizeObserver(size).observe(canvas)
  function event(name,x,y,z,actor){
    if(name==='goal'){
      drops.spray(x*.97,y,185,345,960,true)
      u.Blast.value.set(x,y,time)
    }else if(name==='smash'||name==='power'||name==='block'){
      drops.spray(x,y,z,65,483)
    }else if(['spray','dive','breach','leap','hit','dash'].includes(name)){
      drops.spray(x,y,z,actor===0?34:15,name==='breach'?593:328)
      if(z<100)u.Blast.value.set(x,y,time)
    }
  }
  function pose(p,i,ball,dt,snap){
    const rig=swimmers[i],{body,tail,head,arms,feet}=rig
    const speed=clamp((p.ride?Math.abs(p.pace):Math.hypot(p.vx,p.vy))/1070,0,1)
    rig.phase+=dt*(2.1+speed*10.8)
    const wobble=Math.sin(rig.phase),kick=Math.cos(rig.phase*1.34)
    const turn=delta(Math.atan2(p.fy,p.fx)-rig.yaw)
    rig.yaw+=snap?turn:clamp(turn,-10.4*dt,10.4*dt)
    rig.lean=rise(rig.lean,clamp(turn*.58,-.5,.5),Math.min(1,dt*8))
    let pitch=clamp(p.vz*.024,-39,42)-speed*14+6*wobble
    if(p.down)pitch=-35+Math.min(p.depth*102,30)
    if(p.sinking)pitch=-61
    const target=new T.Quaternion()
    body.position.set(p.x,p.y,p.z+4*wobble+4)
    if(p.ride){
      const up=vector(-p.mx*p.up,-p.my*p.up,p.along)
      const dir=vector(p.vx,p.vy,p.vz)
      if(dir.lengthSq()<1)dir.set(p.mx*p.along,p.my*p.along,p.up)
      const side=up.clone().cross(dir.normalize()).normalize()
      target.setFromRotationMatrix(new T.Matrix4().makeBasis(side.clone().cross(up),side,up))
      body.position.addScaledVector(up,39)
    }else target.setFromEuler(new T.Euler(-speed*wobble*.17+rig.lean,-pitch*rad,rig.yaw,'ZYX'))
    rig.rot.slerp(target,snap?1:1-Math.exp(-dt*(p.ride?23:18)))
    body.quaternion.copy(rig.rot)
    const curl=p.flip?T.MathUtils.smoothstep(1-2*p.flip,0,1):0
    if(curl){
      body.rotateY(curl*tau)
      body.position.add(vector(0,0,44).applyQuaternion(rig.rot)).sub(vector(0,0,44).applyQuaternion(body.quaternion))
    }
    const squash=p.plunge*Math.sin(p.plunge*Math.PI)*.17
    body.scale.set(1+squash*.46,1+squash*.53,1-squash)
    const reach=p.dash?1:0,arm=speed*wobble*51
    head.position.set(50+speed*12+reach*6,0,82+wobble*3-speed*7)
    head.rotation.set(wobble*.07,-(5+speed*9-wobble*4)*rad,p.ride?0:clamp(delta(Math.atan2(ball.y-p.y,ball.x-p.x)-rig.yaw),-.54,.54),'ZYX')
    tail.rotation.set(0,(7-10*wobble-Math.sin(curl*Math.PI)*63)*rad,22*wobble*rad+rig.lean,'ZYX')
    for(let j=0;j<2;j++){
      const side=j?1:-1,guard=p.block?Math.min(1,(.41-p.block)*17):0
      arms[j].position.set(12+25*guard,side*(45+18*guard),23+33*guard)
      arms[j].rotation.set(-.2+side*arm*.009,p.block?.24:-side*kick*speed*.49,
        p.block?-side*.76:(arm-side*(18-24*reach))*rad,'ZYX')
      feet[j].rotation.set(-side*.13,side*kick*.42,-side*(12+speed*4)*rad,'ZYX')
    }
    u.tracks.value[i].copy(body.position)
    u.flow.value[i].set(p.vx,p.vy,p.plunge)
    if(trail<=0 && speed>.3 && (p.z<47||p.ride||reach)){
      drops.spray(p.x-43*p.fx,p.y-43*p.fy,p.z+16,reach?8:3,p.ride?45:152)
    }
  }
  function draw(game,dt,snap=false,menu=false){
    if(snap)drops.reset()
    time+=dt;trail-=dt
    u.Seconds.value=time
    u.cheer.value=game.phase===2?1:0
    const b=game.ball
    game.players.forEach((p,i)=>pose(p,i,b,dt,snap))
    if(trail<=0)trail=.044
    orb.position.set(b.x,b.y,b.z)
    const spin=vector(-b.vy,b.vx,0),a=spin.length()*dt/143
    if(a>0 && game.phase===1)orb.rotateOnWorldAxis(spin.normalize(),a)
    u.tracks.value[4].set(b.x,b.y,b.z-103)
    drops.show(dt)
    active=game.seats.length
    u.SplitPlay.value=+game.local
    layout()
    game.seats.forEach((seat,i)=>align(game,cameras[i],seat,dt,snap,menu))
    renderViews()
    // Reduce fill cost on slower GPUs. Keep the HUD at native resolution.
    if(dt>0 && !snap && !menu && mode===0){
      mean+=dt;frames++
      if(frames===50){
        const last=quality
        if(mean>1.28)quality=Math.max(.5,quality-.125)
        else if(mean<.89)quality=Math.min(1,quality+.0625)
        if(last!==quality)size()
        frames=mean=0
      }
    }
  }
  function align(game,camera,i,dt,snap,menu){
    const p=game.players[i]
    const [x,y,z,yaw,tilt,roll,fov]=game.view(dt,snap||p.snap,i)
    p.snap=false
    const map=camera.userData.map=(game.local?p.wide:game.wide)&&game.phase!==2
    if(menu){
      const narrow=camera.aspect<1
      const d=narrow?675:475
      camera.position.set(p.x+d,-p.y+115+19*Math.sin(time*.42),136)
      camera.lookAt(p.x+45,-p.y+(narrow?18:18-56*Math.min(2,camera.aspect)),narrow?-12:65)
      camera.fov=narrow?41:32
    }else{
      camera.position.set(x,-y,z)
      camera.lookAt(x+Math.cos(yaw*rad)*1000,-y-Math.sin(yaw*rad)*1000,z+1000*Math.tan(tilt*rad))
      camera.rotateZ(roll*rad)
      const v=2*Math.atan(Math.tan(fov*rad*.5)/Math.min(1.78,camera.aspect))/rad
      camera.fov=Math.min(map?130:90,v)
      if(map && camera.aspect<.55)camera.position.multiplyScalar(Math.min(1.65,.55/camera.aspect))
    }
  }
  // Pose the shared arena once. Each scissor owns its depth clear and its
  // own water surface, so a dive never changes another player's view.
  // Two side-by-side views, then a shared-width lower row for player three.
  // Use integer boundaries for the drawing buffer, CSS pixels for the HUD.
  function layout(){
    const w=canvas.width,h=canvas.height
    for(let i=0;i<active;i++){
      const camera=cameras[i],rect=camera.userData
      const half=active!==1&&!(active===3&&i===2)
      rect.x=i%2?w>>1:0
      rect.y=active>2&&i<2?h>>1:0
      rect.width=half&&i%2===0?w>>1:w-rect.x
      rect.height=i>=2?h>>1:h-rect.y
      rect.w=canvas.clientWidth/(half?2:1)
      rect.h=canvas.clientHeight/(active>2?2:1)
      camera.aspect=rect.w/Math.max(1,rect.h)
    }
  }
  function renderViews(){
    renderer.setScissorTest(active>1)
    for(let i=0;i<active;i++){
      const camera=cameras[i]
      const {x,y,width,height}=camera.userData
      renderer.setViewport(x,y,width,height)
      if(active>1)renderer.setScissor(x,y,width,height)
      camera.updateProjectionMatrix()
      const under=camera.position.z< -3
      pool.material=under?m.under:m.water
      pool.renderOrder=under?3:0
      floor.visible=camera.position.z<20
      glass.visible=roof.visible=!camera.userData.map
      renderer.render(scene,camera)
    }
  }
  function project(x,y,z,i=0){
    const camera=cameras[i],{w,h}=camera.userData
    const pt=vector(x,-y,z).project(camera)
    return {w,h,x:(pt.x+1)*.5*w,y:(1-pt.y)*.5*h,behind:pt.z>1,
      radius:h*71.5/Math.tan(camera.fov*rad*.5)/vector(x,-y,z).distanceTo(camera.position)}
  }
  return {draw,event,project,resolution}
}
