// Construct new instrument surrounds, structural metal and reflector glass.
// Run with Node and playwright-core to change the Redraw PNGs. No game art input.
const fs=require("fs"),path=require("path"),{chromium}=require("playwright-core");
const coords=JSON.parse(fs.readFileSync(path.join(__dirname,"coords.json"),"utf8").replace(/^\uFEFF/,""));
const names={'51':'p51','90':'fw190','86':'f86','15':'mig15','4':'f4','21':'mig21'};
function cockpit({id,dials}){
 const c=document.createElement("canvas");c.width=1280;c.height=800;
 const a=c.getContext('2d');a.scale(4,4);a.lineCap='round';a.lineJoin='round';
 const curve=(x,y,x1,y1,colors)=>{let g=a.createLinearGradient(x,y,x1,y1);colors.forEach((v,i)=>g.addColorStop(i/(colors.length-1),v));return g};
 const line=(p,w,col)=>{a.strokeStyle=col;a.lineWidth=w;a.stroke(typeof p==='string'?new Path2D(p):p)};
 const form=(p,col,stroke=null,w=.5)=>{p=typeof p==='string'?new Path2D(p):p;a.fillStyle=col;a.fill(p);if(stroke)line(p,w,stroke)};
 const ellipse=(x,y,rx,ry,fill,edge=null,w=.5)=>{let p=new Path2D();p.ellipse(x,y,rx,ry,0,0,7);form(p,fill,edge,w)};
 const box=(x,y,w,h,r,col,e=null,sw=.5)=>{let p=new Path2D();p.roundRect(x,y,w,h,r); form(p,col,e,sw)};
 const metal=curve(0,15,0,144,['#ccd4e2','#9caabd','#4a5267','#8d94a2','#414857','#252936']);
 const shell=curve(0,105,0,200,id===21?['#496366','#418785','#264545']:id===51?['#323719','#191f17','#0e110e']:id===86?['#73634a','#37291b','#1f1b15']:['#8a91a5','#454761','#202633']);
 const alloy=curve(0,90,0,132,['#838da0','#373d46','#434955','#171c22']);
 function bolt(x,y,r=1.05,theta=0){
  a.save();a.translate(x,y);a.rotate(theta);
  ellipse(0,.32,r*1.14,r,'#050910');ellipse(0,0,r,.83*r,curve(0,-r,0,r,['#ffffff','#a1afbd','#4d4c58']),'#222631',.3);
  line('M'+(-r*.62)+',0L'+r*.62+',0',.4,'#20242b');a.restore();
 }
 function rib(p,width,light=true){
  a.save();a.translate(0,1.45);line(p,width+2,'#0a1018');a.translate(0,-1.45);line(p,width+1,'#222935');
  line(p,width,light?metal:'#333641');a.translate(0,-1.7);line(p,width*.61,light?'#ffffff34':'#ffffff15');a.translate(0,-width*.26);line(p,.48,light?'#e0e7f7':'#73777c');a.restore();
 }
 function mirror(fn){fn();a.save();a.translate(320,0);a.scale(-1,1);fn();a.restore()}
 // Windshield posts. Use a smooth curve between each pair of stations.
 const profiles={
  51:[[4,143],[15,117],[26,96],[38,74],[51,54],[65,37],[78,25],[100,23],[127,23],[160,23]],
  90:[[3,143],[34,104],[67,64],[101,22],[120,21],[160,21]],
  86:[[21,138],[26,114],[38,89],[55,67],[74,51],[97,39],[119,31],[143,27],[160,27]],
  15:[[23,134],[42,99],[65,72],[89,52],[113,40],[138,35],[160,34]],
  4:[[7,145],[12,124],[23,102],[39,80],[61,58],[86,40],[111,29],[137,24],[160,24]],
  21:[[3,136],[34,131],[41,121],[43,99],[51,77],[67,56],[88,42],[112,31],[136,27],[160,26]]
 };
 const ribWidth=({51:9,90:12,86:10,15:10,4:7,21:11})[id];
 if(id===51||id===90)mirror(()=>{
  let x=id===51?75:108,dx=id===51?13:15;
  rib('M'+x+' 28 l'+dx+' 76',7);
  for(let i=1;i<=4;i++)bolt(x+i*dx/5,28+i*15,.95,.68*i)
 });
 let points=profiles[id],b=points.concat(points.slice(0,-1).reverse().map(([x,y])=>[320-x,y]));
 let d=new Path2D();d.moveTo(...b[0]);
 for(let i=1;i<b.length;i++){
  let [x,y]=b[i],u=b[i-1],s=b[Math.max(0,i-2)],t=b[Math.min(b.length-1,i+1)];
  let tension=(id===90||id===51)?.05:.158;
  d.bezierCurveTo(u[0]+(x-s[0])*tension,u[1]+(y-s[1])*tension,x-(t[0]-u[0])*tension,y-(t[1]-u[1])*tension,x,y);
 }
 rib(d,ribWidth,id!==4);b.forEach(([x,y],i)=>bolt(x,y,1.13,i*1.27));
 if(id===51||id===90){
  const fat=id===51?17:14;
  mirror(()=>{
   const p=id===51?'M-4 163 C47 125 65 113 96 108 Q118 104 136 106':'M-3 147 Q37 124 82 111 Q107 103 142 102';
   form(p+' L145 142 L-4 175 Z',shell);
   line(p,fat+3,'#15120d');line(p,fat+1,'#522709');
   line(p,fat,curve(0,96,50,163,['#faaf47','#b75716','#803109','#4c1c06']));
   a.save();a.translate(0,-3);line(p,4.5,'#ffd79742');a.translate(0,-2.2);line(p,1,'#ffd09060');
   a.translate(0,10);a.setLineDash([1.1,1]);line(p,.43,'#ffcb73aa');a.restore()
  });
 }else{
  const p=({86:'M-3 139 L48 128 59 121 116 121 127 128 199 128 207 121 257 121 271 130 324 139',15:'M-4 144 Q40 119 114 115 H206 Q280 119 324 144',4:'M0 151 L43 142 46 126 100 120 113 108 H207 L211 117 274 121 271 142 320 151',21:'M2 136 L46 126 57 111 69 108 78 96 H202 V106 H244 L273 124 320 137'})[id];
  a.save();a.beginPath();a.rect(0,0,320,id===4?124:id===21?113:134);a.clip();
  form(p+' L324 154 H-4 Z',shell);a.restore();
  line(p,7,'#08090c');line(p,5.25,alloy);a.save();a.translate(0,-2);line(p,.73,'#c6cede');a.restore();
 }
 if(id===90){
  box(143,103,34,25,2,shell,'#121519',.88);
  for(let u of [147,173])for(let v of [111,123])bolt(u,v,1,.75)
 }
 if(id===4){a.save();a.translate(97,47);a.rotate(-.35);box(0,-4,25,8,1,'#363847','#05090d');[6,13,20].forEach((x,j)=>ellipse(x,0,2.23,2,['#5e991e','#c38226','#8f1918'][j],'#aaa094'));a.restore()}
 let glass={51:[124,48,132,91],90:[133,55,138,90],86:[114,53,123,120],15:[120,55,125,106],4:[111,64,117,96],21:[128,55,128,95]}[id];
 let [x,y,u,z]=glass;
 if(id===51||id===86||id===15){
  let b=id===51?94:id===86?105:109;
  box(131,b-1,58,19,3,alloy,'#05090d',1);
  if(id===51){box(127,115,66,17,3,alloy,'#11161a',1);bolt(149,123,2.2,.9);bolt(173,123,2.2,-.9)}
  else if(id===86){box(131,112,57,14,3,alloy,'#141519');bolt(147,119,1.9,.8);bolt(172,119,1.9,-.9)}
 }else if(id===90){
  box(144,88,32,7,1,alloy,'#0e1012');box(151,94,18,19,1.2,alloy,'#0b0c0d');
  for(let y=96;y<111;y+=3)line('M150 '+y+'h20',1.2,'#11191d')
 }
 const rim='M'+u+' '+z+' L'+x+' '+y+(id===21?'Q160 36 192 55':id===4?'L139 50H181L209 64':'H'+(320-x))+' L'+(320-u)+' '+z;
 form(rim,curve(0,y,0,z,['#ffffff17','#82e1ef04','#82e1ef0b']));line(rim,id===4||id===90?1:2.25,curve(0,y,0,z,['#efffff','#76ccd4','#1b7873','#173a36']));line(rim,.36,'#ccf9ff');
 const panels={51:[60,143,186,58],90:[61,130,194,70],86:[74,133,184,67],15:[115,130,88,70],4:[87,144,122,56],21:[56,140,212,60]};
 const [px,py,pw,ph]=panels[id];
 box(px,py,pw,ph+6,3,shell,'#161921',.83);
 function face(cx,cy,r){
  let rx=r*1.2+3.1,ry=r+3.2;
  box(cx-rx,cy-ry,2*rx,2*ry,2,curve(0,cy-ry,0,cy+ry,['#838892','#242834','#141921','#3d4048']),'#090b0f',.66);
  ellipse(cx,cy,rx-.5,ry-.4,'#070b12','#a8aeb3',.47);
  for(let side of [-1,1])for(let sign of [-1,1])bolt(cx+(rx-1.96)*side,cy+(ry-1.96)*sign,.72,sign*.7+side*.2)
 }
 for(let [slot,cx,cy,r] of dials){if((id===51||id===90)&&slot===8)continue;face(cx+.5,cy+.5,r)}
 for(let [cx,cy,r] of ({51:[[141,160,11],[176,160,11]],90:[[122,148,12],[229,186,10]],86:[[201,179,12]],15:[[160,145,10]],4:[[160,125,11],[161,157,10],[230,149,8]],21:[[107,158,10],[177,175,16]]})[id])face(cx,cy,r);
 if(id===51){
  box(63,178.5,53,20,2,'#1d2125','#4e535b');
  a.fillStyle='#dcdabe';a.font='bold 3.4px Arial';a.textAlign='center';
  ['GRS','FLP','BRK'].forEach((caption,i)=>a.fillText(caption,70.5+19*i,195))
 }
 if(id===21){
  face(210,162,8);
  box(74,96,39,21,2,shell,'#10151c',.97);
  face(105,88,8);face(84,102,5);
  for(let u of [127,192]){
   box(u-6,106,12,37,1.5,alloy,'#0e1920',.6);
   box(u-4,110,8,12,1,'#a62918','#160b11',1);
   line('M'+(u-2)+' 111 v8',.88,'#ff855a');
   bolt(u,134,1.4)
  }
  box(194,123,49,16,2,'#23272a','#797c76');
  a.font='bold 3.25px Arial';a.textAlign='center';a.fillStyle='#e8c581';
  ['FLP','BRK','OVR'].forEach((caption,i)=>a.fillText(caption,202+16*i,128))
  box(137,100,46,39,2,alloy,'#141920',1);
  for(let v=119;v<136;v+=2)line('M142 '+v+'h36',.8,'#222831')
  line('M143 107 Q160 94 177 107',4,'#0f242c');
  line('M143 107 Q160 94 177 107',.64,'#98ebee')
 }
 if(id===51||id===90){
  const y=id===51?130:118;
  for(let u of id===51?[94,220]:[74,183]){
    box(u-18,y-9,36,15,2,alloy,'#10151a',.75);
    for(let j of [-9,0,9])ellipse(u+j,y-1,3.7,3.1,'#10161a','#b6b6a7',.45)
  }
 }
 return c.toDataURL('image/png').split(',')[1];
}
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true});
 try{const page=await browser.newPage();
 for(const [key,dials] of Object.entries(coords)){
  const png=await page.evaluate(cockpit,{id:+key,dials});
  fs.writeFileSync(path.join(__dirname,'../Art/Redraw',names[key]+'.png'),Buffer.from(png,'base64'));
 }
 }finally{await browser.close()}
})()
