"use strict";
// WebGL2 display target for the engine's mesh buffers and ES 3 shaders.
async function makeScene(canvas,assets={}) {
  const gl=canvas.getContext("webgl2",{antialias:true,alpha:false,depth:true,powerPreference:"high-performance"});
  if (!gl) throw Error("WebGL 2 is unavailable");
  function compile(type,source){
    const s=gl.createShader(type);
    gl.shaderSource(s,source);gl.compileShader(s);
    if(!gl.getShaderParameter(s,gl.COMPILE_STATUS))throw Error(gl.getShaderInfoLog(s));
    return s;
  }
  function program(vert,frag){
    const p=gl.createProgram();
    gl.attachShader(p,compile(gl.VERTEX_SHADER,vert));
    gl.attachShader(p,compile(gl.FRAGMENT_SHADER,frag));
    gl.linkProgram(p);
    if(!gl.getProgramParameter(p,gl.LINK_STATUS))throw Error(gl.getProgramInfoLog(p));
    const loc={};
    for(let i=0;i<gl.getProgramParameter(p,gl.ACTIVE_UNIFORMS);i++){
      const {name}=gl.getActiveUniform(p,i);
      loc[name]=gl.getUniformLocation(p,name);
    }
    return {p,loc};
  }
  const sky=program(skyVertex,skyFragment);
  // Decode quantized buffers before the native wind and projection stages.
  const geometry=program(sceneVertex.replace('void main(){',`
    uniform float packedMesh;
    uniform float spin;
    uniform vec3 pivot;
    void main(){`).replace("world=pos+offset;",`
    vec3 local=packedMesh>0.5?pos/vec3(160.,480.,224.):pos;
    if(spin!=0.){
        vec2 d=local.xy-pivot.xy;
        local.xy=pivot.xy+mat2(cos(spin),sin(spin),-sin(spin),cos(spin))*d;
    }
    world=local+offset;`).replace('tint=color;',`
    tint=color;
    if(packedMesh>0.5){
        st/=vec2(mat==3?160.:30000.,30000.);
        tint/=128.;
    }`),sceneFragment);
  const textures=[];
  async function texture(file,slot) {
    const image=new Image();
    image.src=assets[file+".png"] || file+".png";
    await image.decode();
    const tex=gl.createTexture();
    textures[slot]=tex;
    gl.activeTexture(gl.TEXTURE0+slot);
    gl.bindTexture(gl.TEXTURE_2D,tex);
    gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL,gl.NONE);
    gl.texImage2D(gl.TEXTURE_2D,0,gl.RGBA,gl.RGBA,gl.UNSIGNED_BYTE,image);
    gl.generateMipmap(gl.TEXTURE_2D);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MIN_FILTER,gl.LINEAR_MIPMAP_LINEAR);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_MAG_FILTER,gl.LINEAR);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_S,gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D,gl.TEXTURE_WRAP_T,gl.CLAMP_TO_EDGE);
  }
  const data=async ()=>{
    const url='world.bin.gz';
    const res=await fetch(assets[url] || url);
    if(!res.ok)throw Error('Missing scene');
    const packed=await res.arrayBuffer(),bytes=new Uint8Array(packed);
    if(bytes[0]!==31||bytes[1]!==139)return packed;
    const stream=new Blob([packed]).stream().pipeThrough(new DecompressionStream("gzip"));
    return new Response(stream).arrayBuffer();
  };
  const [world]=await Promise.all([data(),...['Sky','Materials','Trees','Grass'].map(texture)]);
  const view=new DataView(world);
  let cursor=0;
  function count(){ const n=view.getUint32(cursor,true); cursor+=4;return n; }
  function bindMesh(data,packed) {
    const vao=gl.createVertexArray(),vbo=gl.createBuffer();
    gl.bindVertexArray(vao);gl.bindBuffer(gl.ARRAY_BUFFER,vbo);
    gl.bufferData(gl.ARRAY_BUFFER,data,packed?gl.STATIC_DRAW:gl.DYNAMIC_DRAW);
    const attrib=(slot,n,type,start)=> {
      gl.enableVertexAttribArray(slot);
      gl.vertexAttribPointer(slot,n,type,false,packed?14:36,start);
    };
    if(packed){
      attrib(0,3,gl.SHORT,0);attrib(1,3,gl.UNSIGNED_BYTE,10);
      attrib(2,2,gl.SHORT,6);attrib(3,1,gl.UNSIGNED_BYTE,13);
    }else{
      attrib(0,3,gl.FLOAT,0);attrib(1,3,gl.FLOAT,12);
      attrib(2,2,gl.FLOAT,24);attrib(3,1,gl.FLOAT,32);
    }
    return {vao,vbo,count:packed?data.byteLength/14:0};
  }
  function mesh(){
    const n=count();
    if(!n)return null;
    cursor+=n*14;
    return bindMesh(new Uint8Array(world,cursor-n*14,n*14),true);
  }
  const train=mesh(),windmill=mesh();
  const chunks=Array.from({length:46},()=>({land:mesh(),detail:mesh(),shadow:mesh()}));
  const size=count(),indices=new Uint16Array(size),riderData=new Float32Array(9*size);
  for(let i=0;i<size;i++){
    indices[i]=view.getUint16(cursor,true);
    for(let j=0;j<3;j++)riderData[9*i+j+3]=view.getUint8(cursor+2+j)/220;
    cursor+=6;
  }
  const n=count()*3,frames=count(),poses=new Int16Array(world,cursor).slice();
  if(poses.length!==n*frames*2)throw Error('Invalid rider pose data');
  const points=new Float32Array(n),rider=bindMesh(riderData,false);
  const effects=new Float32Array(9*6*400),particles=bindMesh(effects,false);
  let elements=0;
  function dynamic(buf,array,len) {
    gl.uniform1f(geometry.loc.packedMesh,0);
    gl.uniform3f(geometry.loc.offset,0,0,0);
    gl.bindVertexArray(buf.vao);gl.bindBuffer(gl.ARRAY_BUFFER,buf.vbo);
    gl.bufferSubData(gl.ARRAY_BUFFER,0,array,0,len);
    gl.drawArrays(gl.TRIANGLES,0,len/9);
  }
  function actor(f) {
    const [pitch,yaw,roll]=angles(f);
    const cp=Math.cos(pitch),sp=Math.sin(pitch),cy=Math.cos(yaw),sy=Math.sin(yaw),cr=Math.cos(roll),sr=Math.sin(roll);
    const moving=clamp(f.velocity/22,0,1)*(1-.57*smooth(442,517,f.z));
    // Ping-pong the motion cache, avoiding a jump between the last and first pose.
    const frame=frames-1-Math.abs((f.t*15)%(2*(frames-1))-(frames-1));
    const a=Math.floor(frame),b=frame-a,l=a*n,r=Math.min(frames-1,a+1)*n,k=frames*n;
    for(let i=0;i<n;i++){
      const still=poses[l+i]*(1-b)+poses[r+i]*b;
      const tuck=poses[l+k+i]*(1-b)+poses[r+k+i]*b;
      points[i]=(still+(tuck-still)*moving)/15000;
    }
    for(let i=0;i<n;i+=3){
      const x=points[i]*cr-points[i+1]*sr,y=points[i]*sr+points[i+1]*cr;
      const z=y*sp+points[i+2]*cp;
      points[i]=f.rider.x+x*cy+z*sy;
      points[i+1]=f.rider.y+y*cp-points[i+2]*sp;
      points[i+2]=f.rider.z+z*cy-x*sy;
    }
    for(let i=0;i<size;i++){
      const j=indices[i]*3;
      riderData[i*9]=points[j];riderData[i*9+1]=points[j+1];riderData[i*9+2]=points[j+2];
    }
    dynamic(rider,riderData,riderData.length);
  }
  function point(p,c,u,v,m){
    const i=elements;
    effects[i]=p.x;effects[i+1]=p.y;effects[i+2]=p.z;
    effects[i+3]=c[0];effects[i+4]=c[1];effects[i+5]=c[2];
    effects[i+6]=u;effects[i+7]=v;effects[i+8]=m;
    elements+=9;
  }
  function card(p,x,y,c,m){
    const a=p.sub(x).add(y),b=p.add(x).add(y),d=p.sub(x).sub(y),e=p.add(x).sub(y);
    point(a,c,0,0,m);point(b,c,1,0,m);point(e,c,1,1,m);
    point(a,c,0,0,m);point(e,c,1,1,m);point(d,c,0,1,m);
  }
  function leaves(f,sim){
    elements=0;
    for(let i=f.nextLeaf;i<f.count;i++){
      const p=sim.leaf(i);
      if(p.z-f.z>95)break;
      const a=Math.sin(f.t*4+i)*.69,w=vec(Math.cos(a)*.23,Math.sin(a)*.23,.053),tip=vec(-.061,.32,.07);
      for(const s of [-1,1]){
        const c=s<0?[1,.715,.15]:[1,.925,.48];
        for(const q of [p.sub(tip),p.add(w.scale(s)),p.add(tip)])point(q,c,0,0,0);
      }
      card(p,vec(.014,0,0),tip,[1,.98,.74],0);
    }
    if(elements)dynamic(particles,effects,elements);
  }
  let seed=67317;
  const rand=(l,h)=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return l+(h-l)*seed/4294967296};
  const clouds=Array.from({length:130},()=>vec(rand(-65,72),rand(-36,-16),rand(188,440)));
  function mist(f,sim){
    elements=0;
    if(f.z<171||f.z>490)card(vec(f.rider.x,ground(f.z)+.047,f.z),vec(.83,0,0),vec(0,0,1.35),[.86/(.5+f.rider.y-ground(f.z)),0,0],8);
    const steam=(base,len,drift)=>{
      for(let j=0;j<60;j++){
        const s=(j/60+f.t*.24)%1, p=base.add(vec(.33*Math.sin(6*s+f.t)+drift*s,6*s,-len*s));
        const size=(.47+s*1.87)*(len<3?.77:1);
        card(p,f.right.scale(size),Y.scale(size),[.99,.99,.59*(1-s)],7);
      }
    };
    if(f.z<31)steam(vec(-6.52,6.66,27),2,-1.13);
    if(f.z>19&&f.z<329)steam(vec(railX,4.96,f.train-1.2),36,-2);
    clouds.forEach((p,i)=>{
      if(p.z>f.z&&p.z<f.z+140)card(p.add(vec(3*Math.sin(.18*f.t+i),6.5,0)),X.scale(22),Y.scale(6.5),[.92,.95,.72],6);
    });
    if(f.started&&f.nextLeaf<f.count)card(sim.leaf(f.nextLeaf),f.right.scale(.66),Y.scale(.66),[1,.89,.24],6);
    if(f.z>412)for(let i=0;i<9;i++){
      const z=f.z+22+i*9;
      card(vec(14,ground(z)+6,z),X.scale(24),Y.scale(11),[.88,.97,.14],6);
    }
    if(elements)dynamic(particles,effects,elements);
  }
  const empty=gl.createVertexArray();
  const uniform=(loc,v)=>gl.uniform3f(loc,v.x,v.y,v.z);
  const draw=mesh=>{if(mesh){gl.bindVertexArray(mesh.vao);gl.drawArrays(gl.TRIANGLES,0,mesh.count)}};
  function render(sim) {
    const f=sim.read(),aspect=canvas.width/canvas.height;
    const lens=f.fov*Math.max(1,1.48/aspect);
    function camera(program){
      gl.useProgram(program.p);
      const loc=program.loc;
      uniform(loc.rightAxis,f.right);uniform(loc.forwardAxis,f.front);uniform(loc.upAxis,f.up);
      gl.uniform2f(loc.lens,lens*aspect,lens);
    }
    gl.viewport(0,0,canvas.width,canvas.height);
    gl.disable(gl.BLEND);gl.disable(gl.DEPTH_TEST);gl.depthMask(true);gl.clear(gl.DEPTH_BUFFER_BIT);
    camera(sky);gl.bindVertexArray(empty);
    gl.uniform1i(sky.loc.sky,0);gl.drawArrays(gl.TRIANGLES,0,3);
    gl.enable(gl.DEPTH_TEST);gl.depthFunc(gl.LEQUAL);camera(geometry);
    const loc=geometry.loc;
    gl.uniform1i(loc.surfaces,1);gl.uniform1i(loc.trees,2);gl.uniform1i(loc.grass,3);
    uniform(loc.eye,f.eye);gl.uniform1f(loc.time,f.t);
    gl.uniform1f(loc.packedMesh,1);
    const first=Math.floor(f.z/20),end=Math.min(first+12,chunks.length);
    for(let i=first;i<end;i++){
      gl.uniform3f(loc.offset,0,0,i*20-20);
      draw(chunks[i].land);
      if(i<first+5)draw(chunks[i].detail);
    }
    if(f.z<327){gl.uniform3f(loc.offset,railX,0,f.train);draw(train)}
    if(f.z<46){
      gl.uniform3f(loc.offset,0,0,0);
      gl.uniform3f(loc.pivot,8,7.65,37.3);gl.uniform1f(loc.spin,f.t*.45);
      draw(windmill);gl.uniform1f(loc.spin,0);
    }
    actor(f);
    if(f.started)leaves(f,sim);
    gl.enable(gl.BLEND);gl.blendFunc(gl.SRC_ALPHA,gl.ONE_MINUS_SRC_ALPHA);gl.depthMask(false);
    gl.uniform1f(loc.packedMesh,1);
    for(let i=first;i<Math.min(first+5,end);i++){
      gl.uniform3f(loc.offset,0,0,i*20-20);
      draw(chunks[i].shadow);
    }
    mist(f,sim);
    gl.depthMask(true);gl.disable(gl.BLEND);
  }
  return render;
}
