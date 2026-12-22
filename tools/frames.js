const fs=require("fs"),z=require("zlib");
function chunk(type,data){
 const b=Buffer.alloc(12+data.length);
 b.writeUInt32BE(data.length);b.write(type,4);data.copy(b,8);
 let c=-1;for (let i=4;i<8+data.length;i++){c^=b[i];for(let j=0;j<8;j++)c=c&1?(c>>>1)^0xedb88320:c>>>1}
 b.writeUInt32BE((c^-1)>>>0,b.length-4);return b;
}
function exportfb(from,count,cols,scale,name) {
 const raw=Array.from({length:count},(_,i)=>fs.readFileSync('frame-'+(from+i)+'.raw'));
 const w=320*cols*scale,h=240*count/cols*scale;
 const head=Buffer.alloc(13);head.writeUInt32BE(w);head.writeUInt32BE(h,4);head[8]=8;head[9]=2;
 const pixels=Buffer.alloc((3*w+1)*h);
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){
   const Y=Math.floor(y/scale),X=Math.floor(x/scale);
   const p=raw[Math.floor(Y/240)*cols+Math.floor(X/320)],q=(Y%240*320+X%320)*4;
   const o=y*(w*3+1)+x*3+1;pixels[o]=p[q+2];pixels[o+1]=p[q+1];pixels[o+2]=p[q];
 }
 fs.writeFileSync(name+'.png',Buffer.concat([Buffer.from('89504e470d0a1a0a','hex'),chunk('IHDR',head),chunk('IDAT',z.deflateSync(pixels)),chunk('IEND',Buffer.alloc(0))]));
}
exportfb(0,1,1,2,"menue");
exportfb(1,8,2,2,"spiele");
exportfb(9,1,1,2,"optionen");
exportfb(10,1,1,2,"freedoom");
