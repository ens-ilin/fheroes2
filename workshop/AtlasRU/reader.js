// Read ICN frames directly from the selected local archive. Transform pixels use transparency.
function openAGG(bytes){
 const f=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength),u16=n=>f.getUint16(n,true),u32=n=>f.getUint32(n,true),count=u16(0),idx=new Map();
 if(!count||count*27+2>bytes.length)throw Error('Неверный размер каталога');
 for(let i=0;i<count;i++){
  const p=bytes.length-15*(count-i),name=String.fromCharCode(...bytes.slice(p,p+15)).split('\0')[0].toUpperCase(),start=u32(6+i*12),end=start+u32(10+i*12);
  if(end>bytes.length-15*count)throw Error('Неверная граница записи');
  idx.set(name,[start,end]);
 }
 if(!idx.has('KB.PAL')||!idx.has('BTNNEWGM.ICN'))throw Error('Выберите HEROES2.AGG');
 const [pal,pend]=idx.get('KB.PAL');if(pend-pal!==768)throw Error('Не найдена палитра');
 return function frame(name,num,showEffects=false){
  if(!idx.has(name))throw Error('Нет записи '+name);
  const [a,b]=idx.get(name),n=u16(a),p=a+6+13*num;
  if(num<0||num>=n||p+13>b)throw Error('Нет кадра');
  const w=u16(p+4),h=u16(p+6),end=num+1===n?b:a+6+u32(p+22);
  let k=a+6+u32(p+9),x=0,y=0;
  if(end>b||k>end||w*h>4000000)throw Error('Границы кадра');
  const rgba=new Uint8ClampedArray(w*h*4),mask=bytes[p+8]===32;
  function byte(){if(k>=end)throw Error('Конец потока');return bytes[k++]}
  function put(color){
   if(x>=w||y>=h)throw Error('Выход за край');
   const pos=4*(w*y+x++),rgb=pal+3*color;
   for(let c=0;c<3;c++)rgba[pos+c]=bytes[rgb+c]*4;
   rgba[pos+3]=255;
  }
  while(k<end){
   const type=byte();
   if(type===128)break;
   if(!type){x=0;y++;continue}
   if(type<128){for(let j=0;j<type;j++)put(mask?10:byte());continue}
   if(mask){x+=type-128;continue}
   if(type<192){x+=type-128;continue}
   if(type===192){
    const t=byte(),n=(t&3)||byte();
    if(showEffects&&(t&64)&&(t&60)<56){for(let j=0;j<n;j++)put(21)}else{x+=n}
    continue
   }
   const repeat=type===193?byte():type-192,color=byte();
   for(let j=0;j<repeat;j++)put(color);
  }
  return {w,h,rgba};
 }
}
if(typeof module!=="undefined"&&module.exports)module.exports={openAGG};
