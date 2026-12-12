import * as T from 'three'
import water from '../Shaders/Water.ush'
import below from '../Shaders/Underwater.ush'
import sky from '../Shaders/Sky.ush'
import glass from '../Shaders/Glass.ush'
import surface from '../Shaders/Surface.ush'
import waves from '../Shaders/Swells.ush'
import ribs from '../Shaders/Ribs.ush'
import net from '../Shaders/Net.ush'

// These unlit material bodies are shared with ReefBake. GLSL ES needs explicit
// floating point literals and integer loop indices, and has different intrinsic names.
function glsl(body) {
  return body.replace(/\/\/.*$/gm,'').replace(/float3 (tracks|flow)\[.*$/gm,'')
    .replace(/\[unroll\]/g,'').replace(/\bfloat([234])/g,'vec$1')
    .replace(/\blerp\(/g,'mix(').replace(/\bfrac\(/g,'fract(').replace(/\batan2\(/g,'atan(')
    .replace(/(?<![\w.])\d+(?![\w.])/g,'$&.0')
    .replace(/(\b[ki][<=]+)(\d+)\.0\b/g,'$1$2')
    .replaceAll('Track4','tracks[4]')
    .replace('pow(max(Dye.rgb,.001),2.2)','pow(max(Dye.rgb,.001),vec3(2.2))')
}

export function materials() {
  const vectors=n=>Array.from({length:n},()=>new T.Vector3())
  const uniforms={SplitPlay:{value:0},Seconds:{value:0},tracks:{value:vectors(5)},flow:{value:vectors(4)},Blast:{value:new T.Vector3(0,0,-10)}}
  const both=`
    varying vec3 Pt,Norm,Dye;
    varying vec2 Coords;
    uniform float Seconds;
    const vec3 mirror=vec3(1.,-1.,1.);
    float saturate(float x){return clamp(x,0.,1.);}
  `
  function paint(body,alpha=false,wet=false){
    return new T.ShaderMaterial({
      uniforms,side:T.DoubleSide,transparent:alpha,depthWrite:!alpha,forceSinglePass:true,
      vertexShader:both+`
        attribute vec3 enamel;
        attribute float finish;
        vec3 swell(vec3 SurfacePt,float ClockTime){${glsl(waves)}}
        void main(){
          mat4 object=modelMatrix;
          #ifdef USE_INSTANCING
            object*=instanceMatrix;
          #endif
          vec4 world=object*vec4(position,1.);
          Pt=world.xyz*mirror;
          Norm=normalize(mat3(object)*normal)*mirror;
          Coords=vec2(finish,0.);Dye=enamel;
          ${wet?'world.xyz+=swell(Pt,Seconds);':''}
          gl_Position=projectionMatrix*viewMatrix*world;
        }
      `,
      fragmentShader:both+`
        uniform vec3 tracks[5],flow[4],Blast;
        uniform float SplitPlay;
        vec3 shade(vec3 Cam,vec3 Eye,inout float AlphaOut){${glsl(body)}}
        void main(){
          vec3 eye=cameraPosition*mirror;
          float alpha=1.;
          vec3 col=max(vec3(0.),shade(eye,normalize(eye-Pt),alpha));
          if(alpha<.01) discard;
          col*=1.27;
          col=(col*(2.51*col+.03))/(col*(2.43*col+.59)+.14);
          gl_FragColor=vec4(pow(clamp(col,0.,1.),vec3(.454545)),alpha);
        }
      `
    })
  }
  return {uniforms,skin:paint(surface),sky:paint(sky),water:paint(water,false,true),under:paint(below,true,true),
    shell:paint(glass,true),ribs:paint(ribs+'\n'+surface,true),net:paint(net+'\n'+surface,true)}
}

async function decode(bytes){
  const body=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'))
  const data=await new Response(body).arrayBuffer()
  const len=new DataView(data).getUint32(0,true)
  const header=JSON.parse(new TextDecoder().decode(new Uint8Array(data,4,len)))
  return {header,data,start:4+len}
}
export async function unpack(bytes,detail){
  const [{header,data,start},lod]=await Promise.all([decode(bytes),decode(detail)])
  let at=start
  const models={}
  function take(Type,size){
    const view=new Type(data,at,size)
    at+=view.byteLength
    return view
  }
  for(const [name,n,m,scale] of header){
    const geo=new T.BufferGeometry(),pts=take(Int16Array,n*3)
    geo.setAttribute('position',new T.BufferAttribute(Float32Array.from(pts,(v,i)=>v*scale[i%3]),3))
    geo.setAttribute('normal',new T.BufferAttribute(take(Int8Array,n*3),3,true))
    geo.setAttribute('enamel',new T.BufferAttribute(take(Uint8Array,n*3),3,true))
    const finishes=take(Uint8Array,n)
    // Back-facing risers would reflect the bright sky between sparse fans.
    // Use the existing matte finish on seating only, preserving the LEDs.
    if(name.startsWith('Tribune'))for(let i=0;i<n;i++)if(!finishes[i])finishes[i]=3
    geo.setAttribute('finish',new T.BufferAttribute(finishes,1))
    if(n%2)at++
    geo.setIndex(new T.BufferAttribute(take(Uint16Array,m*3),1))
    models[name]=geo
  }
  if(at!==data.byteLength) throw Error('Damaged arena file')
  at=lod.start
  for(const [name,n] of lod.header){
    const high=models[name],low=new T.BufferGeometry()
    for(const [key,attr] of Object.entries(high.attributes))low.setAttribute(key,attr)
    low.setIndex(new T.BufferAttribute(new Uint16Array(lod.data,at,n),1))
    high.userData.low=low
    at+=n*2
  }
  if(at!==lod.data.byteLength)throw Error('Damaged detail file')
  return models
}
