import * as T from 'three'
import {Adaptive,renderSize} from './quality.js'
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
  function bake(){
    renderer.setScissorTest(false)
    renderer.setRenderTarget(atlas)
    renderer.autoClear=false;renderer.setClearColor(0,0);renderer.clear()
    for(let i=0;i<12;i++){
      fan.geometry=models['Fan'+i]
      renderer.setViewport(i%4*128,Math.floor(i/4)*128,128,128)
      renderer.render(stage,cam)
    }
    renderer.setRenderTarget(null);renderer.autoClear=true;renderer.setClearColor(0x082556,1);mat.dispose()
  }
  bake()
  // GPU render targets have no CPU copy. Rebuild the audience atlas
  // after Three has re-created its GL resources.
  renderer.domElement.addEventListener('webglcontextrestored',bake)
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
  // Shuffle seat and variant together once. Every lower density still
  // populates both halves of the stadium and all tiers.
  const count=places.length/3
  for(let i=count-1;i>0;i--){
    const j=Math.floor(rand()*(i+1))
    for(const data of [places,list])for(let k=0;k<3;k++){
      const a=i*3+k,b=j*3+k
      ;[data[a],data[b]]=[data[b],data[a]]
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
  return percent=>{
    geom.instanceCount=Math.round(count*percent/100)
    fans.visible=geom.instanceCount>0
  }
}

function particles(world){
  const max=600,items=Array.from({length:max},()=>({}))
  const confetti=[0xffd43a,0x49fef3,0xff6640,0xffffff],foam=[0x75deff,0xffffff,0x43fafa,0xc8f5ff]
  let live=0,density=1
  const mesh=new T.InstancedMesh(new T.OctahedronGeometry(1),new T.MeshBasicMaterial(),max)
  mesh.frustumCulled=false;mesh.count=0
  world.add(mesh)
  const dummy=new T.Object3D(),color=new T.Color()
  mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
  mesh.setColorAt(0,color)
  mesh.instanceColor.setUsage(T.DynamicDrawUsage)
  function spray(x,y,z,n,power,party=false){
    n=Math.round(n*density)
    for(let i=0;i<n&&live<max*density;i++){
      const a=Math.random()*tau,r=power*Math.random(),up=power*(.3+Math.random())
      const p=items[live++]
      p.x=x;p.y=y;p.z=z;p.vx=r*Math.sin(a);p.vy=r*Math.cos(a);p.vz=up;p.party=party
      p.life=party?1.8:.25+Math.random()*.34;p.size=(party?17:6)+Math.random()*8
      p.hue=(party?confetti:foam)[i%4]
    }
  }
  function upload(buffer,count){
    buffer.clearUpdateRanges()
    buffer.addUpdateRange(0,count*buffer.itemSize)
    buffer.needsUpdate=true
  }
  function show(dt){
    let count=0
    for(let i=0;i<live;i++){
      const p=items[i]
      p.life-=dt
      if(p.life<=0)continue
      items[i]=items[count]
      items[count]=p
      p.x+=p.vx*dt;p.y+=p.vy*dt;p.z+=p.vz*dt;p.vz-=dt*(p.party?640:990)
      const size=p.size*Math.min(p.life*6,1)
      dummy.position.set(p.x,p.y,p.z)
      dummy.rotation.set(p.z*.031,p.life*6,p.x*.01)
      dummy.scale.set(size,p.party?size*.27:size,size*(p.party?1.6:1))
      dummy.updateMatrix();mesh.setMatrixAt(count,dummy.matrix)
      mesh.setColorAt(count++,color.setHex(p.hue))
    }
    mesh.count=live=count
    mesh.visible=count>0
    if(count){
      upload(mesh.instanceMatrix,count)
      upload(mesh.instanceColor,count)
    }
  }
  function limit(percent){
    density=percent/100
    mesh.count=live=Math.min(live,Math.round(max*density))
  }
  return {spray,show,limit,reset:()=>{mesh.count=live=0}}
}

export async function arena(canvas,bytes,detail) {
  const models=await unpack(bytes,detail)
  const renderer=new T.WebGLRenderer({canvas,antialias:!matchMedia('(pointer:coarse)').matches,alpha:false,powerPreference:'high-performance'})
  const scene=new T.Scene(), world=new T.Group()
  const cameras=Array.from({length:4},()=>new T.PerspectiveCamera(61,1,9,23000))
  let active=1,cssWidth=0,cssHeight=0
  scene.matrixWorldAutoUpdate=false
  world.scale.y=-1
  scene.add(world)
  for(const camera of cameras)camera.up.set(0,0,1)
  const m=materials(),u=m.uniforms
  u.cheer={value:0}
  const levels=[],actors=new Map()
  let detailLevel=2
  const part=(name,material=m.skin,parent=world)=>{
    const mesh=new T.Mesh(models[name],material)
    if(mesh.geometry.userData.low){
      const actor=/^(Head|Paw|Otter|Foot|Starball)/.test(name)
      const entry={mesh,high:mesh.geometry,low:mesh.geometry.userData.low}
      if(actor){
        const root=parent===world?mesh:parent
        if(!actors.has(root))actors.set(root,{parts:[],far:new Uint8Array(4)})
        actors.get(root).parts.push(entry)
      }else if(/^(Horizon|Atoll|Coast)$/.test(name)){
        // Background silhouettes are always well beyond the playable dome.
        // Keep full detail when the viewport can resolve it.
        levels.push({...entry,background:true})
      }else levels.push(entry)
    }
    parent.add(mesh);return mesh
  }
  // Fill only background pixels after nearer opaque geometry has depth.
  part('Horizon',m.sky).renderOrder=10
  part('Atoll').scale.set(1.65,1.65,1.5)
  part('Coast').scale.set(2.12,2.12,1)
  const pool=part('Lagoon',m.water)
  // Caustics are procedural. The deep floor has no displacement and
  // reaches uniform fog before its edge, so two triangles cover it.
  const floor=new T.Mesh(new T.PlaneGeometry(14000,14000),m.water)
  world.add(floor)
  floor.position.z=-660
  const roof=part('Canopy',m.ribs),glass=part('Glass',m.shell)
  glass.renderOrder=1
  // Batch visible sectors by material and team. Cull before batching so
  // the back half of the stadium stays out of each player's vertex workload.
  const sectors=new Map(),clip=new T.Frustum(),mirror=new T.Matrix4().makeScale(1,-1,1)
  function sector(name,angle,xy,z){
    const high=models[name]
    if(!sectors.has(name)){
      const mesh=new T.InstancedMesh(high,m.skin,16)
      mesh.frustumCulled=false
      mesh.instanceMatrix.setUsage(T.DynamicDrawUsage)
      high.computeBoundingSphere()
      sectors.set(name,{mesh,high,low:high.userData.low,parts:[],far:new Uint8Array(4)})
      world.add(mesh)
    }
    const matrix=new T.Matrix4().makeRotationZ(angle).scale(vector(xy,xy,z))
    const bounds=high.boundingSphere.clone().applyMatrix4(matrix).applyMatrix4(mirror)
    sectors.get(name).parts.push({matrix,bounds})
  }
  for(let i=0;i<16;i++){
    const a=i*Math.PI/8,k=Math.cos(a)>.01?1:0
    sector('Tribune'+k,a,2.18,2.4)
    if(i%8)sector('Rail'+k,a,2.09,1.6)
  }
  function cull(camera,view,projection){
    camera.updateMatrixWorld()
    clip.setFromProjectionMatrix(basis.multiplyMatrices(camera.projectionMatrix,camera.matrixWorldInverse))
    for(const batch of sectors.values()){
      const {mesh,parts,high,low,far}=batch
      let mask=0,nearest=Infinity
      for(let i=0;i<parts.length;i++){
        const {bounds}=parts[i]
        if(!clip.intersectsSphere(bounds))continue
        mask|=1<<i
        nearest=Math.min(nearest,bounds.center.distanceTo(camera.position)-bounds.radius)
      }
      // Change all connected tiers together. Near banks keep the full LED
      // hardware and the far side uses the border-locked index buffer.
      const threshold=projection*3.4*(far[view] ? .91 : 1.09)
      far[view]=+(nearest>threshold)
      mesh.geometry=low&&(detailLevel<2||far[view])?low:high
      if(mask===batch.mask)continue
      batch.mask=mask
      mesh.count=0
      for(let i=0;i<parts.length;i++)if(mask&(1<<i))mesh.setMatrixAt(mesh.count++,parts[i].matrix)
      mesh.visible=mesh.count>0
      if(mesh.visible){
        mesh.instanceMatrix.clearUpdateRanges()
        mesh.instanceMatrix.addUpdateRange(0,mesh.count*16)
        mesh.instanceMatrix.needsUpdate=true
      }
    }
  }
  for(let k=0;k<2;k++){
    const goal=part('Goal'+k,m.net)
    goal.position.x=k?3200:-3200;goal.rotation.z=k?0:Math.PI
    goal.scale.set(1.36,1.724,1.858)
    goal.renderOrder=2
  }
  const audience=stands(renderer,models,world,u)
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
  // Stadium, floor, sectors and crowd never move. Particle positions are
  // instance data. Only the five actor hierarchies change world transforms.
  scene.updateMatrixWorld(true)
  const auto=new Adaptive()
  let trail=0,time=0,mode=0,limit=0,maxScale=1
  function configure(settings){
    detailLevel=settings.detail
    audience(settings.crowd)
    drops.limit(settings.spray)
    if(mode!==settings.resolution||maxScale!==settings.scale/100||limit!==settings.limit)auto.reset()
    mode=settings.resolution;maxScale=settings.scale/100;limit=settings.limit
    size(false)
    if(time>0)renderViews()
  }
  function size(repaint=true){
    const w=canvas.clientWidth,h=canvas.clientHeight
    if(!w||!h)return
    const [width,height]=renderSize(w,h,devicePixelRatio,mode,maxScale*100,auto.scale)
    if(canvas.width===width&&canvas.height===height&&cssWidth===w&&cssHeight===h)return
    cssWidth=w;cssHeight=h
    if(canvas.width!==width||canvas.height!==height)renderer.setSize(width,height,false)
    layout()
    // Setting either drawing-buffer dimension clears the canvas. Repaint even
    // when paused or when a frame-limited menu will skip the next animation tick.
    if(time>0&&repaint)renderViews()
  }
  size()
  new ResizeObserver(size).observe(canvas)
  // A window can cross from a Retina display to a standard one without
  // changing CSS dimensions, which leaves ResizeObserver silent.
  function trackDensity(){
    matchMedia('(resolution: '+devicePixelRatio+'dppx)').addEventListener('change',()=>{
      size()
      trackDensity()
    },{once:true})
  }
  trackDensity()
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
  const target=new T.Quaternion(),angles=new T.Euler(),basis=new T.Matrix4()
  const up=vector(),dir=vector(),sideAxis=vector(),spin=vector()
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
    body.position.set(p.x,p.y,p.z+4*wobble+4)
    if(p.ride){
      up.set(-p.mx*p.up,-p.my*p.up,p.along)
      dir.set(p.vx,p.vy,p.vz)
      if(dir.lengthSq()<1)dir.set(p.mx*p.along,p.my*p.along,p.up)
      sideAxis.crossVectors(up,dir.normalize()).normalize()
      target.setFromRotationMatrix(basis.makeBasis(dir.crossVectors(sideAxis,up),sideAxis,up))
      body.position.addScaledVector(up,39)
    }else target.setFromEuler(angles.set(-speed*wobble*.17+rig.lean,-pitch*rad,rig.yaw,'ZYX'))
    rig.rot.slerp(target,snap?1:1-Math.exp(-dt*(p.ride?23:18)))
    body.quaternion.copy(rig.rot)
    const curl=p.flip?T.MathUtils.smoothstep(1-2*p.flip,0,1):0
    if(curl){
      body.rotateY(curl*tau)
      body.position.add(dir.set(0,0,44).applyQuaternion(rig.rot)).sub(up.set(0,0,44).applyQuaternion(body.quaternion))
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
    spin.set(-b.vy,b.vx,0)
    const a=spin.length()*dt/143
    if(a>0 && game.phase===1)orb.rotateOnWorldAxis(spin.normalize(),a)
    u.tracks.value[4].set(b.x,b.y,b.z-103)
    drops.show(dt)
    if(active!==game.seats.length){active=game.seats.length;layout()}
    u.SplitPlay.value=+game.local
    game.seats.forEach((seat,i)=>align(game,cameras[i],seat,dt,snap,menu))
    // Reduce fill cost on slower GPUs. Keep the HUD at native resolution.
    if(!snap&&!menu&&mode===0&&auto.step(dt,limit))size(false)
    orb.updateMatrixWorld()
    for(const rig of swimmers)rig.body.updateMatrixWorld()
    renderViews()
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
      rect.w=cssWidth/(half?2:1)
      rect.h=cssHeight/(active>2?2:1)
      camera.aspect=rect.w/Math.max(1,rect.h)
    }
  }
  function renderViews(){
    if(renderer.getContext().isContextLost())return
    renderer.setScissorTest(active>1)
    for(let i=0;i<active;i++){
      const camera=cameras[i]
      const {x,y,width,height}=camera.userData
      renderer.setViewport(x,y,width,height)
      if(active>1)renderer.setScissor(x,y,width,height)
      camera.updateProjectionMatrix()
      const projection=height/(2*Math.tan(camera.fov*rad*.5))
      cull(camera,i,projection)
      const under=camera.position.z< -3
      pool.material=under?m.under:m.water
      pool.renderOrder=under?3:1
      floor.visible=camera.position.z<20
      glass.visible=roof.visible=!camera.userData.map
      // Per-view projected size keeps near swimmers sharp even when a
      // different split sees the same character on the far side of the pool.
      const cutoff=projection*(detailLevel===2?4:detailLevel===1?2:1)
      for(const {mesh,high,low,background} of levels)mesh.geometry=detailLevel<2||(background&&projection<900)?low:high
      for(const [root,{parts,far}] of actors){
        // Keep attached limbs at the same level. A dead band prevents
        // repeated switches as the camera bobs around the cutoff.
        const distance=dir.setFromMatrixPosition(root.matrixWorld).distanceToSquared(camera.position)
        const threshold=cutoff*(far[i] ? .93 : 1.07)
        far[i]=+(distance>threshold*threshold)
        for(const {mesh,high,low} of parts)mesh.geometry=far[i]?low:high
      }
      renderer.render(scene,camera)
    }
  }
  const screenPoint=vector()
  function project(x,y,z,i=0){
    const camera=cameras[i],{w,h}=camera.userData
    const pt=screenPoint.set(x,-y,z).applyMatrix4(camera.matrixWorldInverse)
    // Perspective size depends on depth along the optical axis. Use a
    // positive divisor even behind the camera so edge arrows never flip.
    const depth=-pt.z
    const scale=.5*h*camera.projectionMatrix.elements[5]/Math.max(camera.near,Math.abs(depth))
    return {w,h,x:w*.5+pt.x*scale,y:h*.5-pt.y*scale,behind:depth<camera.near,radius:143*scale}
  }
  // The floor supplies the opaque water material. Include the transparent
  // underside too so the first dive never compiles a new shader mid-play.
  pool.material=m.under
  await renderer.compileAsync(scene,cameras[0])
  pool.material=m.water
  return {draw,event,project,configure,repaint:renderViews}
}
