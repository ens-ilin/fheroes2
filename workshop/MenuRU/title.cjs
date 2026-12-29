// Russian title layer. Procedural fabric and gilded text; all paths in menu space.
const fs=require('node:fs'),path=require('node:path');
const outlines=require('./outlines.json');
const W=260,H=120,AA=6;
const layer=Buffer.alloc(W*H);
const clamp=(x,lo=0,hi=1)=>Math.max(lo,Math.min(x,hi));
const index=(x,y)=>(x-100)+W*y;
const noise=(x,y)=>(((Math.imul(x+23,29399)^Math.imul(y+27,35317)^Math.imul(x*y+1,199933))>>>0)%1501)/1501;
const ramp=(colors,v,x,y)=>colors[clamp(Math.floor(v*(colors.length-1)+noise(x,y)),0,colors.length-1)];
const bg=[196,195,194,193,192,191,190,189,188,211,210,209,208,207,206,205,204,203,202,201,200,199,198,109,108];
const trim=[34,33,32,31,30,29,28,27,26,25,24,23,22];
const sag=x=>((x-260)/87)**2;
const top=x=>Math.max(0,20-.00104*(x-265)**2);
for(let y=0;y<H;y++) for(let x=100;x<360;x++){
  const t=sag(x), v=y+6.6*t, n=noise(x,y);
  const a=top(x), edge= Math.min(y-a,x-109,Math.min(354,348+Math.min(7,Math.max(0,y-23)))-x,97-v);
  const left=x<179 && y<=Math.max(86,92-6*t) && x>=110 && y>=Math.max(0,a-1.6);
  if((edge>0||left) && (x<=346 || y>24 && y<80 && x<=354)) {
    const fade=clamp(Math.min((x-109)/10, (354-x)/9,(97-v)/6, (y-a+1)/6));
    const needed= (x>=117&&x<=177&&y<=86&&y>=a-1.2) || (x>=174&&x<=348&&v>=26&&v<=92)
                    || (x>=346&&x<=354&&y>=65&&y<=75);
    if(needed||n<fade) {
      const silk=.048*Math.sin((x+y*.22)/15)+.025*Math.cos(x*.17+y*.09)+.035*Math.sin((x-y*.8)*.04);
      const sun=clamp((v-28-22*clamp((163-x)/46))/39);
      const shine=.12*Math.exp(-(((x-274)/63)**2))+.28*Math.exp(-(((x-362)/42)**2))-.2*Math.exp(-(((x-151)/35)**2));
      let q=.065+.16*clamp((v-16)/20)+.5*sun+silk+.046*(n-.5)+shine*sun;
      if(x<146) q-=.078*Math.exp(-(((y-50)/13)**2))*clamp((144-x)/24);
      if(x>324) q-=.15*clamp((x-324)/28)*clamp((y-48)/20);
      if(y-a<5) q=.09+.025*Math.sin(x*.31)+.17*clamp(1-(y-a)/5);
      layer[index(x,y)]=ramp(bg,q,x,y);
    }
  }
  const metal=y+7.5*((x-260)/92)**2;
  if(x>=184&&x<=327&&metal>101.1&&metal<116.9){
    const l=.14+.032*(metal-101)+.07*Math.sin(x/11)+.13*(n-.5)+.1*Math.sin(x/51);
    layer[index(x,y)]=ramp(trim,l,x,y);
  }
}
function polygons(points){
  const paths=[];
  for(const [x,y,t] of points){
    if(!t) paths.push([]);
    paths[paths.length-1].push([x,y]);
  }
  return paths;
}
function fit(key,x0,y0,width,height,bend){
  const paths=polygons(outlines[key]);
  const xs=paths.flat().map(p=>p[0]),ys=paths.flat().map(p=>p[1]);
  const left=Math.min(...xs),top=Math.min(...ys);
  const w=Math.max(...xs)-left,h=Math.max(...ys)-top;
  return paths.map(p=>p.map(([x,y])=>{
    x=x0+(x-left)*width/w;
    return [x,y0+(y-top)*height/h-bend*sag(x)];
  }));
}
function mask(paths) {
  const values=new Float32Array(W*H);
  for(let row=0; row<H*AA; row++){
    const y=(row+.5)/AA,cross=[];
    for(const p of paths){
      let prev=p[p.length-1];
      for(const pt of p){
        if((prev[1]>y)!=(pt[1]>y))cross.push(prev[0]+(pt[0]-prev[0])*(y-prev[1])/(pt[1]-prev[1]));
        prev=pt;
      }
    }
    cross.sort((a,b)=>a-b);
    for(let i=0;i<cross.length;i+=2){
      for(let x=Math.ceil(AA*cross[i]-.5);x<AA*cross[i+1]-.5;x++) values[index(Math.floor(x/AA),Math.floor(row/AA))]+=1/(AA*AA);
    }
  }
  return values;
}
// Decorative Cyrillic capital Г. Spur, curling terminal, notched upper arm.
const G=[[[116,5],[122,5],[131,10],[140,10],[149,13],[164,15],[177,14],[174,21],[172,31],[170,34],[168,26],[163,23],[150,20],[145,20],[145,42],[150,39],[155,39],[158,42],[151,43],[145,48],[145,67],[148,73],[154,77],[163,79],[157,83],[149,82],[143,79],[136,72],[131,70],[126,71],[125,68],[129,65],[132,59],[132,24],[129,19],[121,17],[125,15],[122,10]],
[[128,24],[125,27],[124,32],[126,36],[130,38],[127,39],[123,37],[121,33],[121,28],[123,23],[126,21]],
[[130,42],[127,46],[127,54],[124,59],[122,55],[122,50],[124,45]],
[[134,13],[139,7],[145,6],[148,7],[141,9],[139,13]]];
const dark=[130,128,126,124,122,120,119,118,117,116,112,111,110,109,108,108,10];
function gild(paths,style) {
  const m=mask(paths);
  for(let y=1;y<H-1;y++) for(let x=102;x<358;x++){
    const k=index(x,y), a=m[k], up=m[k-W],left=m[k-1],right=m[k+1],down=m[k+W];
    const n=noise(x+11,y);
    const under=Math.max(up,left,m[k-W-1],.6*m[k-W+1]);
    const around=Math.max(under,down,right,.66*m[k+W+1]);
    if(style<=1) {
      if(a<.14){
        if(under>.42) layer[k]=under>.7?33:57;
        else if(around>.55) layer[k]=n>.5?53:55;
        else if(m[k-W*2-1]>.58)layer[k]=57;
        continue;
      }
      let depth=style===0? (y-7)/74:(y+7*sag(x)-32)/36;
      const light=.48+.39*Math.sin(depth*3.65-.31)+.09*Math.sin(x*.075)+.045*Math.cos((x-y)*.34);
      let brightness=light+.14*(down-up)+.18*(right-left)+.065*(n-.5)+.08*(x-248)/124;
      if(a<.45)brightness*=.45;
      if(right<.12||down<.12)brightness-=.22;
      if(up<.12||left<.12)brightness+=.14;
      layer[k]=ramp(dark,brightness,x,y);
    }else{
      if(a<.13){
        if(under>.37)layer[k]=style===2?58:33;
        else if(around>.52)layer[k]=style===2?53:30;
        continue;
      }
      const d=(y+(style===2?7:7.7)*sag(x)-(style===2?74:103))/(style===2?15:12);
      const q=.79+.11*Math.sin(4*d)+.06*(n-.5)-.08*(left-right);
      layer[k]=ramp(dark,q*(.35+.65*a),x,y);
    }
  }
}
gild(G,0);
gild(fit('name',176,34,168,35,7),1);
gild(fit('line',178,74,164,15,7.3),2);
gild(fit('game',188,103,145,11.8,6.6),3);
fs.writeFileSync(path.join(__dirname,'ru-title.ink'),layer);
