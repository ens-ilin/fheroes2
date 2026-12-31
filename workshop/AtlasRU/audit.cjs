// Diagnostic sheets only. Read the local installation without modifying the game or its archive.
'use strict';
const fs = require('node:fs'), path = require('node:path'), assert = require('node:assert/strict');
const {createCanvas, ImageData} = require('@napi-rs/canvas');
const {openAGG} = require('./reader.js');
const dir = __dirname, target = path.join(dir,'Audit');
const local = f => fs.readFileSync(path.join(dir,f),'utf8').replace(/^\uFEFF/,'').trimEnd().split(/\r?\n/).slice(1).map(s=>s.split(';'));
const read = f => fs.readFileSync(path.resolve(dir,'../../Game',f));
const agg=read('DATA/HEROES2.AGG'), frame=openAGG(agg), extra=read('files/data/resurrection.h2d');
const entries=new Map(), count=agg.readUInt16LE(0);
for(let i=0;i<count;i++){
    const name=agg.toString('ascii',agg.length-15*(count-i),agg.length-15*(count-i-1)).split('\0')[0].toUpperCase();
    const start=agg.readUInt32LE(6+i*12), end=start+agg.readUInt32LE(10+i*12);
    assert(end<=agg.length-15*count && !entries.has(name));
    entries.set(name,agg.subarray(start,end));
}
const pal=entries.get('KB.PAL');
function indexed(buf,w,h,kind){
    const rgba=new Uint8ClampedArray(w*h*4);
    for(let i=0;i<w*h;i++){
        const c=buf[i], t=kind==='h2d'?buf[i+w*h]:0;
        if(t===1 || (kind==='cursor' && !c)) continue;
        for(let j=0;j<3;j++) rgba[i*4+j]=kind==='cursor'?(c===1?10:244):t>1?96:pal[c*3+j]*4;
        rgba[i*4+3]=255;
    }
    return {w,h,rgba};
}
const inventory=local('Frames.csv'), groups=new Map();
function add(name,i,w,h,group,decode){
    if(!groups.has(name)) groups.set(name,[]);
    const rows=groups.get(name);
    assert(i===rows.length && w>0 && h>0,name);
    rows.push({name,i,w,h,group,decode});
}
const faces=/^(AELEM|ARCHER2?|BARB32|BOAR|BOAT32|BOATSHAD|CAVALRY.|CENTAUR|CLOP32|CMBT(CAP|FLE|HRO|LOS|SURR).*|CYCLOPS|DRAG(BLAK|BONE|GREE|RED)|DRUID2?|DWARF2?|EELEM|ELF2?|FELEM|GARGOYLE|GENIE|GHOST|GOBLIN|GOLEM2?|GRIFFIN|HALFLING|HYDRA|KNGT32|LICH2?|MAGE[12]|MEDUSA|MINOTAU.|MUMMY.|NECR32|NOMAD|OGRE2?|ORC2?|PALADIN2?|PEASANT|PHOENIX|PIKEMAN2?|ROC|ROGUE|SHADOW32|SKELETON|SORC32|SPRITE|SWORDSM.|TITAN(BLA|BLU)|TROLL2?|UNICORN|VAMPIRE2?|WELEM|WOLF|WRLK32|WZRD32|ZOMBIE2?)$/;
function category(n){
    if(faces.test(n))return 3;
    if(/^(TWN.|CAST(BKG|LE)|CSTL|TOWNBKG|CBKG|COBJ|COVR|FRNG|CTRACK|MAGEGLD)/.test(n))return 2;
    if(/^(OBJN|MTN|GROUND|TRE(DEC|EVI|FAL|FIR|JNG|SNO)|.-(BFLG|FLAG)|FLAG32|STREAM|ROAD|ROUTE|FROTH|MINIMON)/.test(n))return 4;
    if(/^(PORT\d|MONH|ARTIFACT|ARTFX|ART32|PORTMEDI|MINI|MONS32|HEROFL|CFLG|VWFLAG)/.test(n))return 1;
    return 0;
}
for(const [name,id,x,y,w,h,flag,off] of inventory){
    const b=entries.get(name), n=+id, p=6+13*n;
    assert.deepEqual([b.readInt16LE(p),b.readInt16LE(p+2),b.readUInt16LE(p+4),b.readUInt16LE(p+6),b[p+8],b.readUInt32LE(p+9)],[x,y,w,h,flag,off].map(Number));
    add(name,n,+w,+h,category(name.slice(0,-4)),()=>frame(name,n,true));
}
for(const [name,b] of entries){
    if(name.endsWith('.ICN'))assert.equal(groups.get(name).length,b.readUInt16LE(),name);
    else if(name.endsWith('.TIL')||name.endsWith('.BMP')){
        const bmp=name.endsWith('.BMP'), w=b.readUInt16LE(2),h=b.readUInt16LE(4),n=bmp?1:b.readUInt16LE();
        assert.equal(b.length,6+n*w*h);
        for(let i=0;i<n;i++)add(name,i,w,h,5,()=>indexed(b.subarray(6+i*w*h),w,h,bmp?'cursor':'tile'));
    }
}
assert.equal(extra.toString('ascii',0,4),'H2D\0');
for(let i=0,p=8;i<extra.readUInt32LE(4);i++){
    const off=extra.readUInt32LE(p),len=extra.readUInt32LE(p+4),size=extra.readUInt32LE(p+8);
    const name=extra.toString('utf8',p+12,p+12+size),b=extra.subarray(off,off+len);p+=12+size;
    const w=b.readUInt32LE(0),h=b.readUInt32LE(4);
    assert.equal(b.length,16+2*w*h);
    add(name,0,w,h,5,()=>indexed(b.subarray(16),w,h,'h2d'));
}
const W=1460,H=1250;
const sheets=[], records=[];
fs.mkdirSync(target,{recursive:true});
let page,ctx,x,y,line,group=-1;
function flush(){
    if(!page)return;
    const h=Math.min(H,y+line+6), sheet=createCanvas(W,h);
    sheet.getContext('2d').drawImage(page,0,0);
    const file=String(sheets.length+1).padStart(2,'0')+'.png';
    fs.writeFileSync(path.join(target,file),sheet.toBuffer('image/png'));
    sheets.push([file,group,W,h]);
    console.log(file,group,h,records.length);
}
function start(g){
    flush();group=g;page=createCanvas(W,H);ctx=page.getContext('2d');
    ctx.fillStyle='#192329';ctx.fillRect(0,0,W,H);ctx.font='bold 12px Consolas';
    x=6;y=4;line=0;
}
const blocks=[];
for(const [name,list] of groups){
    const g=list[0].group, tag=name.replace(/\.(ICN|BMP|TIL)$/,'');
    const maxSide=/^(HOURGLAS|ESCROLL|SHNGANIM|COVR|ICECLOUD)/.test(name)?78:[424,55,94,32,24,112][g];
    let row;
    for(const item of list){
        const scale=Math.min(1,maxSide/Math.max(item.w,item.h));
        const dw=Math.max(1,Math.round(item.w*scale)),dh=Math.max(1,Math.round(item.h*scale));
        if(!row || row.width+dw+2>W-14 || (row.height>dh*2+30||dh>row.height*2+30)){
            row={tag:tag+(list.length===1?'':' '+item.i),group:g,items:[],width:0,height:0};
            blocks.push(row);
        }
        row.items.push({item,dw,dh});
        row.width+=dw+2;row.height=Math.max(row.height,dh);
    }
}
for(const row of blocks.sort((a,b)=>a.group-b.group||b.height-a.height)){
    if(group!==row.group)start(row.group);
    const width=Math.max(row.width,Math.ceil(ctx.measureText(row.tag).width)+4);
    if(x+width>W-5){x=6;y+=line+6;line=0}
    if(y+row.height+22>H)start(row.group);
    ctx.fillStyle='#e7c486';ctx.fillText(row.tag,x,y+12);
    let dx=x;
    for(const {item,dw,dh} of row.items){
        const {w,h,rgba}=item.decode();
        assert(w===item.w && h===item.h);
        const dy=y+16+Math.floor((row.height-dh)/2);
        assert(dx+dw<=W && dy+dh<=H,item.name);
        ctx.fillStyle='#43515c';ctx.fillRect(dx,dy,dw,dh);
        const tmp=createCanvas(w,h);
        tmp.getContext('2d').putImageData(new ImageData(rgba,w,h),0,0);
        ctx.drawImage(tmp,dx,dy,dw,dh);
        records.push([sheets.length+1,item.name,item.i,dx,dy,dw,dh,w,h]);
        dx+=dw+2;
    }
    x+=width+4;line=Math.max(line,row.height+16);
}
flush();
assert.equal(records.length,inventory.length+472+109+14);
fs.writeFileSync(path.join(target,'sheets.json'),JSON.stringify({sheets,records}));
