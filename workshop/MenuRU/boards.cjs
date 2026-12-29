// Cyrillic brush strokes, scaled and spaced by eye for each wooden panel.
const fs=require('node:fs'),path=require('node:path');
const {draw,shield}=require('./lettering.cjs');
shield();
const clamp=(v,l=0,h=1)=>Math.max(l,Math.min(v,h));
const grain=(x,y)=>((Math.imul(x+47,2377)^Math.imul(y+51,6379)^Math.imul(x*y+9,23003))>>>0)%277/277;
function paint(key,W,H,lines,wood){
 const mask=new Float32Array(W*H), buf=Buffer.alloc(W*H*3);
 // The chisel has a wide edge on the downstroke and a narrower return.
 function segment([a,b,r],[c,d,s]){
   for(let y=Math.floor(Math.min(b,d))-2;y<=Math.ceil(Math.max(b,d))+2;y++)
   for(let x=Math.floor(Math.min(a,c))-2;x<=Math.ceil(Math.max(a,c))+2;x++){
    const t=clamp(((x-a)*(c-a)+(y-b)*(d-b))/((c-a)**2+(d-b)**2||1));
    const k=x+y*W, dx=x-a-t*(c-a),dy=y-b-t*(d-b);
    const alpha=clamp(.54+r+(s-r)*t-Math.sqrt(dx*dx+.23*dx*dy+1.12*dy*dy));
    if(alpha>0) mask[k]=Math.max(mask[k],alpha);
   }
 }
 for(const line of lines) for(const glyph of line) for(const stroke of glyph)
   for(let i=1;i<stroke.length;i++)segment(stroke[i-1],stroke[i]);
 let bounds=[W,H,0,0];
 for(let y=0;y<H;y++) for(let x=0;x<W;x++){
   const k=y*W+x,alpha=mask[k], noise=grain(x,y);
   let tone=wood(x,y,noise);
   if(alpha>.12) {
     if(!tone) throw Error(key+' outside panel '+x+','+y);
     bounds=[Math.min(bounds[0],x),Math.min(bounds[1],y),Math.max(bounds[2],x),Math.max(bounds[3],y)];
     const light=mask[k-W]<.4?1:0;
     const gold=clamp(Math.round(127-8.45*alpha+1.45*(mask[k+1]-mask[k-1]))+Math.floor(3*noise)-1-light,116,128);
     buf[k]=gold;
     buf[k+W*H]=Math.max(108,gold-3-Math.floor(6*alpha)-light);
     buf[k+W*H*2]=Math.min(130,gold+2);
   } else if(tone){
     if(mask[k-W-1]>.32) tone=62;
     for(let i=0;i<3;i++)buf[k+i*W*H]=tone;
   }
 }
 fs.writeFileSync(path.join(__dirname,'ru-'+key+'.ink'),buf);
 console.log(key,bounds);
}
const wood=(level,n)=>clamp(Math.round(level+3.1*(n-.5)),48,62);
paint('load',80,77,[
 draw('ЗАГРУЗИТЬ',[[8.69,21.94,4.84,15.36,.807,-.35],[15.62,22.35,5.05,14.51,.76],[22.94,22.46,4.05,14.13,.76,-.23],
  [29.14,22.29,4.64,14.56,.74,-.3],[36.17,22.39,4.66,15,.76],[42.99,22.7,4.88,14.12,.76],[50.1,22.15,4.96,14.9,.758],
  [57.39,22.07,5,14.67,.77,-.32],[64.63,22.3,5.42,14.64,.8,.28]]),
 draw('ИГРУ',[[16.52,43.04,9.88,16.78,1.14,-.3],[30.47,43.25,8.93,16.27,1.12,-.5],[43.29,43.42,8.91,15.91,1.078,-.5],[55.2,42.86,9.11,16.7,1.14,.28]])
 ],(x,y,n)=>{
 if(y<18||y>63||x<6||x>73)return 0;
 if(x===29||x===50)return 36;
 if(x===30||x===51)return n>.45?54:56;
 return wood(59.3-2.7*Math.sin(Math.PI*(x-6)/68)+1.4*Math.cos(x*1.35)+1.3*Math.sin(x*3.4)+.04*Math.abs(y-38),n);
});
paint('scores',80,76,[
 draw('ЗАЛ',[[22.71,12,10.69,19.17,1.15,-.4],[36.05,13.49,10.33,16.07,1.07],[51.48,12.25,10.53,17.58,1.13,.7]]),
 draw('СЛАВЫ',[[13,36.44,9.41,16.91,1.06],[25.55,36.1,8.21,17.1,1.04],[36.95,37,8.68,16.4,1.08],[48.52,36.46,8.6,17.2,1.13,-.65],[59.91,36.43,11.1,16.77,1.13,.37]])
 ],(x,y,n)=>{
 if(!((y>=9&&y<36&&x>=19&&x<=66)||(y>=34&&y<=57&&x>=9&&x<=75)))return 0;
 return wood(58.1-5.3*Math.exp(-(((x-53)/20)**2))+.075*(y-23)+.56*Math.cos(y*1.7)+.33*Math.sin(x*.5),n);
});
paint('credits',76,43,[
 draw('АВТОРЫ',[[6.32,11.88,8.22,16.38,1.01],[17.47,12.86,7.32,14.17,.975,-.43],[27.84,12.31,7.49,14.85,.986,-.16],
  [37.17,12.87,8.22,14.22,.974],[48,12.04,7.71,15.96,.97,-.33],[58.89,12.45,10.17,14.94,.974,.28]])
 ],(x,y,n)=>{
 if(x<2||x>73||y<10||y>31)return 0;
 return wood(59.5-4*Math.exp(-(((x-28)/21)**2))+.65*Math.sin(y*2.9)+.55*Math.cos(y*1.23)+.09*(y-21),n);
});
const curve=x=>10*((x-14)/63)**2;
paint('quit',86,44,[
 draw('ВЫХОД',[[16.47,19.41,8.6,14.95,1.1],[27.51,20.05,11,13.02,1.06],[41.54,19.52,8.47,13.71,1.04],[52.23,19.83,9.39,13.13,1.04],[64.37,19.26,10.1,14.88,1.05]],(x,y)=>[x+.12*(y-26),y-curve(x)])
 ],(x,y,n)=>{
 if(x<12||x>79||y+curve(x)<16||y+curve(x)>37.8)return 0;
 return wood(60-4*Math.exp(-(((x-37)/18)**2))+.36*Math.sin(x*.68)+.12*(y+curve(x)-24),n);
});
