// Renders the courier's folded-paper crest at each native Windows icon size.
// Uses only Node built-ins. All coordinates belong to the 256-unit drawing.
const fs = require("node:fs");
const zlib = require("node:zlib");
process.chdir(__dirname);
const INK = 0x0A1829, DEEP = 0x183247, EDGE = 0x305565, CREAM = 0xFFF8DF;
const ICE = 0xDFF1E4, AQUA = 0x96CCC5, TEAL = 0x448690;
const GOLD = 0xFFDD6A, SUN = 0xFFA631, FLAME = 0xFF4826, RED = 0xE62B28, WINE = 0x911831;

function paint(size) {
    const superSample = size > 256 ? 3 : size > 64 ? 5 : 10;
    const wide = superSample * size, unit = wide / 256;
    const pixels = new Uint32Array(wide * wide);
    const small = size <= 32;
    const grad = (from, to, y0, y1) => y => {
        const t = Math.min(1,Math.max(0,(y-y0)/(y1-y0)));
        let c=0;
        for(let i=0;i<=16;i+=8)c|=Math.round(((from>>i)&255)*(1-t)+((to>>i)&255)*t)<<i;
        return c;
    };
    function span(y,x0,x1,color) {
        if (y<0||y>=wide) return;
        const l=Math.max(0,Math.ceil(x0*unit-.5)),r=Math.min(wide,Math.ceil(x1*unit-.5));
        if (l<r) pixels.fill((color | 0xff000000)>>>0,y*wide+l,y*wide+r);
    }
    function disc(x,y,r,color) {
        for(let i=0;i<wide;i++){
            const v=(i+.5)/unit, d=r*r-(v-y)**2;
            if(d<0)continue;
            span(i,x-Math.sqrt(d),x+Math.sqrt(d),typeof color==="function"?color(v):color);
        }
    }
    function poly(color,points) {
        const values=points.filter((x,i)=>i%2);
        for(let i=Math.max(0,Math.floor(Math.min(...values)*unit));i<Math.min(wide,Math.ceil(Math.max(...values)*unit));i++){
            const y=(i+.5)/unit;
            const ints=[];
            for(let j=0,k=points.length-2;j<points.length;k=j,j+=2){
                const a=points[j+1],b=points[k+1];
                if((a<=y&&b>y)||(b<=y&&a>y))ints.push(points[j]+(points[k]-points[j])*(y-a)/(b-a));
            }
            ints.sort((a,b)=>a-b);
            const c=typeof color==="function"?color(y):color;
            for(let j=0;j<ints.length;j+=2)span(i,ints[j],ints[j+1],c);
        }
    }
    const mirror=points=>points.map((a,i)=>i%2?a:256-a);
    function pair(a,b,points) {poly(a,points);poly(b,mirror(points));}

    // The setting sun and distant horizontal light strokes.
    disc(128,133,117,INK);
    disc(128,133,111,EDGE);
    disc(128,133,108,INK);
    disc(128,130,101,grad(0xFF9643,0xE91D2D,28,181));
    if (!small) {
        poly(0xFFDD87,[32,104,91,104,57,108,29,108]);
        poly(0xFFC167,[162,93,224,93,222,96,198,96]);
        poly(0xFFD477,[23,119,56,119,48,122,22,122]);
        poly(0xFBE6A9,[202,115,242,115,229,118,203,118]);
        poly(0xFFBE5A,[92,46,158,46,139,49,103,49]);
    }
    // Wind and shoulder folds.
    poly(INK,[70,180,44,172,6,197,30,198,17,213,71,204,94,185]);
    poly(RED,[73,179,45,178,22,193,52,190,27,206,72,198]);
    poly(FLAME,[48,179,31,192,61,187,72,179]);
    poly(GOLD,[40,182,35,186,47,184,49,180]);
    poly(INK,[67,149,185,147,212,185,185,222,130,249,77,224,48,185]);
    poly(WINE,[61,177,111,154,188,166,201,187,174,218,127,239,82,219]);
    poly(RED,[57,180,111,166,188,169,169,210,128,235,80,211]);
    poly(FLAME,[62,184,106,176,128,200,91,215,75,207]);
    poly(0xBB182A,[126,196,195,177,174,207,128,231,108,215]);

    // The ink silhouette and the two inserted paper ears.
    poly(INK,[128,58,103,67,34,4,47,111,40,142,25,171,69,174,97,195,128,212,
              159,195,187,174,231,171,216,142,209,111,222,4,153,67]);
    pair(CREAM,ICE,[43,22,107,79,56,121]);
    pair(AQUA,TEAL,[43,22,62,87,56,122]);
    pair(FLAME,RED,[54,46,95,82,67,103]);
    pair(WINE,WINE,[54,46,78,92,66,105]);
    pair(GOLD,SUN,[43,22,60,37,47,45]);

    // Bevels of the ivory mask. The central ridge is deliberately off-white.
    poly(ICE,[128,65,95,76,60,105,52,142,39,163,73,166,102,187,128,204,
              154,187,183,166,217,163,204,142,196,105,161,76]);
    pair(CREAM,ICE,[128,65,95,76,60,105,109,130,128,153]);
    pair(ICE,AQUA,[60,105,51,143,95,158,109,130]);
    pair(AQUA,TEAL,[52,139,39,163,74,166,89,155]);
    pair(CREAM,ICE,[52,139,80,152,65,158,39,163]);
    pair(TEAL,EDGE,[71,156,96,157,128,201,102,186]);
    pair(CREAM,ICE,[128,144,95,151,105,178,128,198]);
    pair(ICE,AQUA,[128,144,95,151,105,161,128,171]);

    // Tapered fox eyes and reflective amber blades.
    pair(INK,INK,[59,103,109,127,127,155,85,148,64,153,70,131]);
    pair(DEEP,DEEP,[64,111,109,131,121,149,88,140]);
    pair(GOLD,SUN,[74,119,104,135,114,146,86,137]);
    if(!small) {
        pair(CREAM,GOLD,[74,119,106,136,95,135]);
        pair(RED,WINE,[48,161,75,156,91,167,69,163]);
        pair(FLAME,RED,[79,98,91,87,109,118]);
    }
    // Forehead crease and nose.
    poly(FLAME,[128,68,140,92,128,127,116,92]);
    poly(RED,[128,68,140,92,128,127]);
    poly(CREAM,[128,80,132.5,92,128,107,123.5,92]);
    poly(INK,[108,171,128,167,148,171,128,189]);
    poly(DEEP,[108,171,128,167,148,171,128,176]);
    poly(INK,[126,181,130,181,129,195,127,195]);

    // The collar repeats the small folded bird on the runner's cape.
    poly(FLAME,[65,176,115,203,127,228,82,206]);
    poly(RED,[191,176,141,203,129,228,174,206]);
    pair(GOLD,SUN,[87,194,113,206,122,220,102,211]);
    poly(CREAM,[128,207,135,217,128,230,121,217]);

    const rgba=Buffer.alloc(size*size*4);
    for(let y=0;y<size;y++)for(let x=0;x<size;x++){
        let r=0,g=0,b=0,n=0;
        for(let p=0;p<superSample;p++)for(let q=0;q<superSample;q++){
            const c=pixels[(y*superSample+p)*wide+x*superSample+q];
            if(c===0)continue;
            r+=(c>>>16)&255;g+=(c>>>8)&255;b+=c&255;n++;
        }
        const o=(y*size+x)*4;
        if(n){rgba[o]=Math.round(r/n);rgba[o+1]=Math.round(g/n);rgba[o+2]=Math.round(b/n);
              rgba[o+3]=Math.round(n/(superSample**2)*255);}
    }
    return rgba;
}
function chunk(tag,data){
    const b=Buffer.alloc(data.length+12);
    b.writeUInt32BE(data.length,0); b.write(tag,4,4,"ascii");data.copy(b,8);
    let crc=0xffffffff;
    for(const value of b.subarray(4,data.length+8)){
        crc^=value;
        for(let j=0;j<8;j++)crc=(crc>>>1)^((crc&1)?0xEDB88320:0);
    }
    b.writeUInt32BE((crc^0xffffffff)>>>0,data.length+8);
    return b;
}
function png(n,rgba){
    const header=Buffer.alloc(13);
    header.writeUInt32BE(n,0);header.writeUInt32BE(n,4);header[8]=8;header[9]=6;
    const scan=Buffer.alloc((4*n+1)*n);
    for(let y=0;y<n;y++)rgba.copy(scan,y*(4*n+1)+1,y*n*4,(y+1)*n*4);
    return Buffer.concat([Buffer.from("89504e470d0a1a0a","hex"),chunk("IHDR",header),
        chunk("sRGB",Buffer.from([0])),chunk("IDAT",zlib.deflateSync(scan,{level:9})),chunk("IEND",Buffer.alloc(0))]);
}
function dib(n,rgba) {
    const maskStride=Math.ceil(n/32)*4;
    const b=Buffer.alloc(40+n*n*4+maskStride*n);
    b.writeUInt32LE(40,0); b.writeUInt32LE(n,4); b.writeUInt32LE(2*n,8);
    b.writeUInt16LE(1,12); b.writeUInt16LE(32,14); b.writeUInt32LE(n*n*4,20);
    for(let y=0;y<n;y++)for(let x=0;x<n;x++){
        const s=((n-y-1)*n+x)*4,d=40+(y*n+x)*4;
        b[d]=rgba[s+2];b[d+1]=rgba[s+1];b[d+2]=rgba[s];b[d+3]=rgba[s+3];
        if(!rgba[s+3])b[40+n*n*4+maskStride*y+(x>>3)]|=(0x80>>(x&7));
    }
    return b;
}
const sizes=[16,20,24,32,40,48,64,96,128,256];
const header=Buffer.alloc(6+16*sizes.length);
header.writeUInt16LE(1,2); header.writeUInt16LE(sizes.length,4);
const images=[];let pos=header.length;
for(const [i,n] of sizes.entries()){
    const rgba=paint(n), image=n===256?png(n,rgba):dib(n,rgba), k=6+16*i;
    header[k]=n&255;header[k+1]=n&255;header.writeUInt16LE(1,k+4);header.writeUInt16LE(32,k+6);
    header.writeUInt32LE(image.length,k+8);header.writeUInt32LE(pos,k+12);
    images.push(image);pos+=image.length;
}
fs.writeFileSync("Application.ico",Buffer.concat([header,...images]));
fs.writeFileSync("FoldSeal.png",png(512,paint(512)));
