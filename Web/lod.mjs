// Keep the original Blender vertex data and finish attributes. Only index
// buffers change at a distance. This tool runs offline, never during kickoff.
import {readFileSync,writeFileSync} from 'node:fs'
import {gzipSync,gunzipSync} from 'node:zlib'
import {MeshoptSimplifier as mesh} from 'three/addons/libs/meshopt_simplifier.module.js'
await mesh.ready
const folder=new URL('../docs/play/',import.meta.url)
const bytes=gunzipSync(readFileSync(new URL('reef.bin',folder)))
const len=bytes.readUInt32LE(0)
let at=4+len
const buffers=[],layout=[]
for(const [name,n,m,scale] of JSON.parse(bytes.toString('utf8',4,at))){
  const pos=new Int16Array(bytes.buffer,bytes.byteOffset+at,n*3)
  at+=n*13+n%2
  const indices=new Uint16Array(bytes.buffer,bytes.byteOffset+at,m*3)
  at+=m*6
  if(!/^(Head|Otter|Paw|Foot|Starball|Atoll|Coast|Tribune|Rail|Glass|Horizon|Canopy)/.test(name))continue
  const xyz=Float32Array.from(pos,(v,i)=>scale[i%3]*v)
  // Seating decks and LED strips are open surfaces. Unconstrained edge
  // collapses can erase entire rows behind the crowd.
  const stadium=/^(Tribune|Rail)/.test(name)
  const [out]=mesh.simplify(indices,xyz,3,Math.floor(m*.32)*3,.007,stadium?['LockBorder']:[])
  if(out.length>=indices.length*.9)continue
  layout.push([name,out.length])
  buffers.push(Buffer.from(new Uint16Array(out).buffer))
  console.log(name,m,'→',out.length/3)
}
let header=JSON.stringify(layout)
if(header.length%2)header+=' '
const size=Buffer.alloc(4)
size.writeUInt32LE(header.length)
writeFileSync(new URL('detail.bin',folder),gzipSync(Buffer.concat([size,Buffer.from(header),...buffers]),{level:9}))
