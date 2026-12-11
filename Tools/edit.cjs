/* Offline 60 fps edit. Stream a single frame at a time from the Unreal capture. */
'use strict';
const fs = require('node:fs');
const {createCanvas, ImageData, loadImage, GlobalFonts} = require('@napi-rs/canvas');
const {once} = require('node:events');
const cuts = require('./cuts.json');
const w=2560,h=1440, bytes=w*h*4;
const source=fs.openSync('Saved/Rush.bgra','r');
const raw=Buffer.allocUnsafe(bytes);
const pixels=new Uint32Array(raw.buffer,raw.byteOffset,w*h);
const rgba=new ImageData(new Uint8ClampedArray(raw.buffer,raw.byteOffset,bytes),w,h);
const surface=createCanvas(w,h), art=surface.getContext('2d');
const matte=createCanvas(w,h), back=matte.getContext('2d');
const preview=process.argv.includes('--proof');
GlobalFonts.registerFromPath('docs/fonts/display.woff2','Rush');
GlobalFonts.registerFromPath('docs/fonts/bold.woff2','Barlow');
const clamp=x=>Math.max(0,Math.min(1,x));
const ease=x=>1-(1-clamp(x))**4;
const bg='#031436',mint='#4bffdf',gold='#ffda26';
function wedge(x,y,width,height,color,slant=.23) {
  art.fillStyle=color;
  art.beginPath();
  art.moveTo(x+height*slant,y);
  art.lineTo(x+width+height*slant,y);
  art.lineTo(x+width,y+height);
  art.lineTo(x,y+height);
  art.fill();
}
function type(text,x,y,px,fill) {
  art.font='italic 900 '+px+'px Rush';
  art.lineJoin='round';
  art.lineWidth=px*.079;
  art.strokeStyle=bg;
  art.strokeText(text,x,y+px*.052);
  art.strokeText(text,x,y);
  art.fillStyle=fill;
  art.fillText(text,x,y);
}
function lower(frame,from,to,label,action,color=gold) {
  if(frame<from || frame>=to) return;
  const appear=ease((frame-from)/12), leave=1-ease((to-frame)/9);
  art.save();
  art.translate(132-1000*(1-appear)-1150*leave+(frame-from)*.35,1137);
  art.rotate(-.044);
  art.font='800 36px Barlow';
  const width=art.measureText(label).width+64;
  wedge(0,0,width,60,color);
  art.fillStyle=bg;
  art.fillText(label,34,42);
  for(let i=0;i<3;i++) {
    art.globalAlpha=.88-i*.23;
    wedge(width+13+i*27,0,18,60,color);
  }
  art.globalAlpha=1;
  type(action,-28,202,158,'#ffffff');
  art.restore();
}
function swipe(frame,start) {
  const x=(frame-start+7)*287-995;
  if(x < -1320 || x>w+90)return;
  wedge(x-300,0,29,h,mint);
  wedge(x-247,0,365,h,bg);
  wedge(x+114,0,80,h,gold);
  wedge(x+215,0,35,h,'#ffffff');
}
async function render() {
  const logo=await loadImage('docs/images/otter-rush.webp');
  const end=await loadImage('docs/images/rush.webp');
  const proof=createCanvas(1920,1620), grid=proof.getContext('2d');
  let frame=0, shot=0;
  for (const [start,duration,kind] of cuts) {
    for(let j=0;j<duration;j++,frame++) {
      if(preview && frame%75!==31)continue;
      const offset=(start+j)*bytes;
      if(fs.readSync(source,raw,0,bytes,offset)!==bytes) throw new Error('Incomplete capture');
      for(let k=0;k<pixels.length;k++) {
        const b=pixels[k];
        pixels[k]=0xff000000|((b&255)<<16)|(b&0xff00)|((b>>16)&255);
      }
      back.putImageData(rgba,0,0);
      const progress=j/duration;
      const punch=kind==='cold-open'?1.26-.25*ease(progress):1.0;
      art.drawImage(matte,(1-punch)*w/2,(1-punch)*h/2,w*punch,h*punch);
      if(kind==='title'){
        art.drawImage(end,0,0,w,h);
        const shade=art.createLinearGradient(0,0,w*.54,0);
        shade.addColorStop(0,'#01133ca8');shade.addColorStop(1,'#00123a00');
        art.fillStyle=shade;art.fillRect(0,0,w,h);
        const scale=1+.64*(1-ease(j/15))+.023*progress;
        art.save();
        art.translate(642,636);
        art.scale(scale,scale);
        art.drawImage(logo,-724,-362,1448,724);
        art.restore();
        const slide=1-ease((j-18)/16);
        art.save();art.translate(-1010*slide,0);
        wedge(251,1004,773,128,gold);wedge(1042,1004,27,128,mint);
        art.font='italic 900 98px Rush';art.fillStyle=bg;
        art.fillText('OWN THE DOME',365,1100);
        art.restore();
      }
      lower(frame,101,257,'GLASSWATER CUP','2v2 AQUATIC SOCCER');
      lower(frame,367,490,'01   /   SURGE','DIVE DEEP',mint);
      lower(frame,548,690,'02   /   AIR SMASH','TAKE FLIGHT');
      lower(frame,724,862,'03   /   BLOCK','DENY THE SHOT',mint);
      lower(frame,1002,1168,'04   /   DOME RIDE','RIDE THE GLASS');
      lower(frame,1305,1416,'TWO MINUTES','FIRST TO FIVE',mint);
      lower(frame,1427,1527,'TIED AT THE BUZZER?','SUDDEN DEATH');
      for(const transition of [90,360,720,990,1620])swipe(frame,transition);
      for(const hit of [25,482,652,801,1165,1490,1547,1622]) {
        if(frame>=hit && frame<hit+9){
          art.fillStyle='rgba(255,243,204,'+.38*(1-(frame-hit)/9)**2+')';
          art.fillRect(0,0,w,h);
        }
      }
      if(preview){
        grid.drawImage(surface,(shot%4)*480,Math.floor(shot/4)*270,480,270);
        shot++;
      }else if(!process.stdout.write(surface.data())) await once(process.stdout,'drain');
    }
  }
  if(preview)fs.writeFileSync('Saved/Checks/Spot.jpg',proof.toBuffer('image/jpeg',93));
  if(frame!==1800)throw Error('Trailer duration mismatch');
}
render().catch(error=>{console.error(error);process.exit(1)});
