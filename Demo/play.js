"use strict";
(() => {
 const $=id=>document.getElementById(id), canvas=$("world"),body=document.body;
 let sim=newFlight(), draw=null, pending=false, startTime=0;
 let last=0, pointer=null, x0=0,y0=0, axisX=0,axisY=0;
 let best=0;
 const keys=new Set();
 try{best=Number(localStorage.getItem("valleyBest")||0)}catch{}
 const mode=()=>body.dataset.mode;
 const message=(s)=>{$("status").textContent=s;$("status").hidden=!s};
 function release(){
   keys.clear();pointer=null;axisX=axisY=0;
   $("knob").hidden=true;
 }
 function setMode(next){
   release();last=0;
   body.dataset.mode=next;
   $("help").style.opacity="0";
   if(next==="pause"||next==="end"){
     const f=sim.read(),done=next==="end";
     const score=Math.floor(f.points);
     if(done){
       best=Math.max(best,score);
       try{localStorage.setItem("valleyBest",best)}catch{}
     }
     $("state").textContent=done?"Flight complete":"Paused";
     $("result").textContent=f.leaves+" / "+f.count+" leaves   ·   "+score+" points"+(done?"   ·   Best "+best:"");
     $("resume").textContent=done?"Fly again":"Resume";
     $("restart").hidden=done;
   }
 }
 function hud(f){
   $("leaves").textContent=f.leaves+" / "+f.count;
   $("points").textContent=Math.floor(f.points);
   $("progress").style.transform="scaleX("+f.z/endZ+")";
   $("help").style.opacity=f.t-startTime<3.2 && pointer===null?"1":"0";
 }
 function launch(){
   if(!draw){pending=true;message("Loading the valley…");return}
   sim=newFlight();sim.camera(0);sim.launch();startTime=0;
   setMode("play");hud(sim.read());
 }
 function home(){
   sim=newFlight();setMode("home");
   if(draw)draw(sim);
 }
 function resume(){if(mode()==="end")launch();else setMode("play")}
 function pause(){if(mode()==="play")setMode("pause")}
 let scale=1,slowFrames=0;
 function size(){
   const ratio=scale*Math.min(1.65,devicePixelRatio||1,1660/canvas.clientWidth,1050/canvas.clientHeight);
   canvas.width=Math.round(canvas.clientWidth*ratio);canvas.height=Math.round(canvas.clientHeight*ratio);
   if(draw)draw(sim);
 }
 const watch=()=>{
   pending=false;
   setMode("film");
   $("movie").currentTime=0;
   $("movie").play().catch(()=>{});
 };
 function close(){
   $("movie").pause();setMode("home");
   if(draw)message("");
 }
 $("start").onclick=launch;$("watch").onclick=watch;$("close").onclick=close;
 $("home").onclick=home;$("restart").onclick=launch;
 $("pause").onclick=pause;$("resume").onclick=resume;
 const scene=$("scene");
 scene.addEventListener("pointerdown",e=>{
   if(mode()!=="play"||pointer!==null)return;
   e.preventDefault();scene.setPointerCapture(e.pointerId);
   pointer=e.pointerId;x0=e.clientX;y0=e.clientY;
   const knob=$("knob");knob.style.left=x0+"px";knob.style.top=y0+"px";
   knob.style.setProperty("--x","0px");knob.style.setProperty("--y","0px");
   knob.hidden=false;
 });
 scene.addEventListener("pointermove",e=>{
   if(pointer!==e.pointerId)return;
   const reach=Math.max(60,Math.min(innerHeight*.24,innerWidth*.28));
   axisX=clamp((e.clientX-x0)/reach,-1,1);axisY=clamp((y0-e.clientY)/reach,-1,1);
   $("knob").style.setProperty("--x",24*axisX+"px");$("knob").style.setProperty("--y",-24*axisY+"px");
 });
 for(const event of ["pointerup","pointercancel","lostpointercapture"])
   scene.addEventListener(event,e=>{if(e.pointerId===pointer)release()});
 window.addEventListener("keydown",e=>{
   if(e.metaKey||e.ctrlKey||e.altKey)return;
   if(e.key==="Escape"||e.code==="KeyP"){
     if(e.repeat)return;
     if(mode()==="film")close();
     else if(mode()==="pause")resume();
     else pause();
   }else if(e.code==="Space"&&mode()!=="film"){
     e.preventDefault();
     if(!e.repeat){
       if(mode()==="home")launch();
       else if(mode()==="play")pause();
       else resume();
     }
   }else if(mode()==="play"){keys.add(e.code)}
 });
 window.addEventListener("keyup",e=>keys.delete(e.code));
 window.addEventListener("resize",size);
 document.addEventListener("visibilitychange",()=>{if(document.hidden)pause();last=0});
 window.addEventListener("blur",pause);
 function fail(error){
   console.error(error); pending=false;draw=null;
   body.classList.remove("ready");
   if(mode()!=="film")setMode("home");
   $("start").hidden=true; $("watch").className="primary";
   message($("watch").hidden?"Open in a browser with WebGL 2 and gzip support.":"3D unavailable in this browser. The film is ready.");
 }
 canvas.addEventListener("webglcontextlost",e=>{e.preventDefault();fail("Graphics context lost")});
 canvas.addEventListener("webglcontextrestored",()=>location.reload());
 function tick(time){
   if(!draw)return;
   const playing=mode()==="play";
   if(playing||mode()==="home"){
     if(!playing&&last&&time-last<50){requestAnimationFrame(tick);return}
     const x=axisX+Number(keys.has("ArrowRight")||keys.has("KeyD"))-Number(keys.has("ArrowLeft")||keys.has("KeyA"));
     const y=axisY+Number(keys.has("ArrowUp")||keys.has("KeyW"))-Number(keys.has("ArrowDown")||keys.has("KeyS"));
     if(playing&&last&&scale>.52){
       slowFrames=time-last>55?slowFrames+1:Math.max(0,slowFrames-1);
       if(slowFrames>=8){scale*=.8;slowFrames=0;size()}
     }
     let dt=last?Math.min(.1,(time-last)*.001):0;
     last=time;
     while(dt>0){
       const step=Math.min(1/90,dt);
       sim.advance(step,clamp(x,-1,1),clamp(y,-1,1));
       dt-=step;
     }
     draw(sim);
     if(playing){
       const f=sim.read();hud(f);
       if(f.finished)setMode("end");
     }
   }
   requestAnimationFrame(tick);
 }
 size();
 makeScene(canvas,window.bundledAssets).then(render=>{
   draw=render;draw(sim);body.classList.add("ready");message("");
   if(pending){pending=false;launch()}
   requestAnimationFrame(tick);
 }).catch(fail);
})();
