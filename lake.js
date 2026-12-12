// The same six ridgelines, sky and lake as the DeskClock film. Paint each scene once.
function paint(canvas, n) {
const ctx=canvas.getContext('2d',{alpha:false}), W=1920,H=1080,pi=Math.PI,tau=2*pi,{abs,sin,pow,cos}=Math;
ctx.lineCap='round';ctx.lineJoin='round';
const clamp=x=>Math.min(1,Math.max(0,x)),lin=(x,y,k)=>x+(y-x)*k;
function color(a,b,t){
  let s='#';for(let i=1;i<7;i+=2)s+=Math.round(lin(parseInt(a.slice(i,i+2),16),parseInt(b.slice(i,i+2),16),t)).toString(16).padStart(2,'0');return s;
}
function group(x,y,s,alpha,fn,rot=0){
 if(alpha<=0||s<=0)return;
 ctx.save();ctx.translate(x,y);ctx.scale(s,s);ctx.rotate(rot);ctx.globalAlpha*=clamp(alpha);fn();ctx.restore();
}
function fill(c,x=0,y=0,w=W,h=H){ctx.fillStyle=c;ctx.fillRect(x,y,w,h)}
function circle(x,y,r,c){if(r<=0)return;ctx.fillStyle=c;ctx.beginPath();ctx.arc(x,y,r,0,tau);ctx.fill()}
function stroke(c,width){ctx.strokeStyle=c;ctx.lineWidth=width;ctx.stroke()}
function line(x,y,u,v,c,w=1){
 ctx.beginPath();ctx.moveTo(x,y);ctx.lineTo(u,v);stroke(c,w);
}
function grad(x,y,u,v,colors){
 let g=ctx.createLinearGradient(x,y,u,v);colors.forEach((c,i)=>g.addColorStop(i/(colors.length-1),c));return g;
}
function glow(x,y,r,c){
 let g=ctx.createRadialGradient(x,y,0,x,y,r);g.addColorStop(0,c);g.addColorStop(1,c.slice(0,7)+'00');fill(g,x-r,y-r,r*2,r*2)
}
function random(i){let n=sin(i*137.213+478.123)*12954.239;return n-Math.floor(n)}
function ridge(j,x){
 let amp=[94,111,130,146,138,123][j],h=[516,580,658,703,767,795][j];
 let p=x/1920;
 let v=h-amp*(Math.pow(Math.abs(p-.52)*1.7,1.6)*1.45+.28*Math.sin(x/245+j*2.36)+.24*Math.cos(x/127-j*2.2)+.095*Math.cos(x/52+j*47));
 for(let i=0;i<5;i++)v+=amp*.049*pow(.55,i)*sin(x/(19*pow(.44,i))+i*45+j*86);
 return v;
}
const day=['#9ab9b8','#f1dabe','#ffe2af','#d5b29d','#c0aca0','#91a2a2','#719396','#487480','#295263','#7ba6a6','#395f6b'];
const night=['#081931','#173858','#638b9b','#45667d','#395c75','#254763','#1b4055','#133348','#102939','#24485d','#0c2337'];
function landscape(t,n,progress=.3,birds=true){
 const C=day.map((c,i)=>color(c,night[i],n)),water=790;
 fill(grad(0,0,0,800,C.slice(0,3)));
 const sx=1658,sy=370-50*n;
 glow(sx,sy,685,color('#ffd088','#80ceec',n)+Math.round(lin(129,82,n)).toString(16));
 group(0,0,1,n,()=>{
   for(let i=0;i<205;i++){
    let x=random(i+12)*1950,y=random(i+473)*505;
    circle(x,y,.6+random(i+190)*1.6,'rgba(232,247,255,'+(.42+.34*sin(i*4+t*1.2))+')')
   }
   for(let j=0;j<8;j++){
     let x=100+random(j+145)*1720,y=66+random(j+830)*260;
     line(x-5,y,x+5,y,'#c6e6ffb0',1);line(x,y-6,x,y+6,'#c6e6ffd0',1)
   }
 });
 ctx.save();
 ctx.beginPath();ctx.arc(sx,sy,94,0,tau);ctx.clip();
 ctx.fillStyle=grad(0,sy-95,0,sy+95,[color('#fff2b4','#fffde2',n),color('#ff8554','#c6e5dd',n)]);
 ctx.beginPath();ctx.arc(sx,sy,94,0,tau);ctx.moveTo(sx-201+n*151+85,sy-48);ctx.arc(sx-201+n*151,sy-48,85,0,tau);ctx.fill('evenodd');ctx.restore();
 for(let j=0;j<6;j++){
   let off=(progress-.5)*(95+j*55),base=water+5;
   ctx.beginPath();ctx.moveTo(-4,base);
   for(let x=-4;x<=1924;x+=3)ctx.lineTo(x,ridge(j,x+off));
   ctx.lineTo(1924,base);ctx.closePath();
   ctx.fillStyle=grad(0,360+j*51,0,802,[C[j+3],color(C[j+3],C[2],.38-j*.052)]);
   ctx.fill();
   if(j>=3){
     const limit=400+j*50;
     ctx.beginPath();
     for(let i=0;i<limit;i++){
       let x=(i*1928/limit)-4-off%1928;
       if(x<0)x+=1928;
       let y=ridge(j,x+off)+1,ht=(j-2)*(1+random(i+101*j)*4);
       ctx.moveTo(x-ht*.26,y+2);ctx.lineTo(x,y-ht);ctx.lineTo(x+ht*.26,y+2)
     }
     ctx.fillStyle=C[j+3];ctx.fill()
   }
 }
 fill(grad(0,water,0,H,[C[9],C[10]]),0,water,W,H-water);
 glow(sx,water,306,color('#ffdc88','#8cd4e1',n)+'42');
 for(let i=0;i<530;i++){
   let d=random(i+740),y=water+2+288*d,x=random(i+1231)*2010-55+sin(t*.62+i)*9;
   let bright=abs(sx-x)<(28+154*d)*random(i+14);
   let length=4+(8+d*52)*random(i*2+85);
   line(x,y,x+length,y,bright?color('#ffedbd','#b1dfeb',n)+'a8':(i%2?'#eff8f624':'#0e283721'),.7+1.45*d)
 }
 for(let i=0;i<80;i++){
    let u=random(i+88),y=water+268*u;
    let x=sx+(random(i+208)*2-1)*(18+u*79)+sin(i+t*.64)*12;
    line(x-5,y,x+4+random(i+33)*48,y,color('#fff2cb','#aad9ed',n)+'bb',.9+1.9*random(i+73))
 }
 if(birds)group(0,0,1,1-.84*n,()=>{
    for(let i=0;i<5;i++){
      let x=664+progress*210+i*42,y=347-i*15-58*progress+25*sin(i*4);
      const w=10+random(i+312)*10,h=5+3*sin(t*3+i);
      ctx.beginPath();ctx.moveTo(x-w,y-h);ctx.quadraticCurveTo(x-w*.32,y-h,x,y+1);ctx.quadraticCurveTo(x+w*.32,y-1.7*h,x+w,y-1.2*h);stroke('#244250bb',2.3)
    }
 });
 // Hills close to the lens frame the lake.
 for(let j=0;j<2;j++){
  let reach=430+(-1)**j*(progress-.55)*230;
  group(j*1920,1080,1,1,()=>{
   if(j)ctx.scale(-1,1);
   ctx.beginPath();ctx.moveTo(-3,1);
   for(let x=-3;x<reach;x+=4)ctx.lineTo(x,(-225-40*sin(x/85+3*j)-4*sin(x/9))*(1-x/reach));
   ctx.lineTo(reach,1);ctx.fillStyle=color('#183f4c','#071827',n);ctx.fill()
  })
 }
}

landscape(1.4,n,.78);
}
paint(document.querySelector('#dawn'),0);
paint(document.querySelector('#night'),1);
