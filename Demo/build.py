"""Build the WebGL demo from the native scene and control sources (Python 3, C++17, Node)."""
import gzip, os, re, shutil, subprocess, tempfile
from pathlib import Path
here=Path(__file__).resolve().parent
os.chdir(here)
game=here.parent/'Broomwind'
engine=game/'Engine'
out=here/'out'
out.mkdir(exist_ok=True)

# This small binding covers the arithmetic in Flight.hpp. Keep movement,
# constraints, collision tests, score and chase camera in the native source.
# Fail the build if the translated controller diverges from the C++ test inputs.
def flight_module():
    geometry=(engine/'Geometry.hpp').read_text()
    flight=(engine/'Flight.hpp').read_text()
    helpers=geometry[geometry.index('inline float sat'):geometry.index('struct V')]
    flight=flight[flight.index('constexpr float endZ'):flight.rindex('};')]
    source=helpers+flight
    vector_ops={
        'return {route(distance)+side[i],height(distance)+.34f+.92f*sinf(i*1.43f),distance};':
        'return vec(route(distance)+side[i],height(distance)+.34f+.92f*sinf(i*1.43f),distance);',
        'V delta=target-rider-Y*.34f;':'let delta=target.sub(rider).sub(Y.scale(.34));',
        'V rider,eye,front,right,up;':'let rider=vec(),eye,front,right,up;',
        'rider={x,y+.065f*sinf(t*3.75f),z};':'rider=vec(x,y+.065f*sinf(t*3.75f),z);',
        'eye=rider+V{side,rise,-dist};':'eye=rider.add(vec(side,rise,-dist));',
        'V target=rider+V{0,.53f-.17f*low,-.025f}+X*(lean*.24f);':
        'let target=rider.add(vec(0,.53f-.17f*low,-.025f)).add(X.scale(lean*.24f));',
        'front=(target-eye).unit();':'front=target.sub(eye).unit();',
        'right=horiz*cosf(bank)+front.cross(horiz)*sinf(bank);':
        'right=horiz.scale(cosf(bank)).add(front.cross(horiz).scale(sinf(bank)));',
    }
    for native,web in vector_ops.items():
        if source.count(native)!=1: raise ValueError('Check updated vector expression: '+native)
        source=source.replace(native,web)
    source=source.replace('struct Flight {','function newFlight(){')
    source=source.replace('static constexpr int','const').replace('constexpr float side[]={','const side=[').replace('1.42f};','1.42f];')
    source=source.replace('constexpr float','const')
    source=re.sub(r'(?:inline |static )?(?:float|V|void) (\w+)\((.*?)\)(?:const)? *\{',
                 lambda m:'function '+m[1]+'('+re.sub(r'(float|int) ','',m[2])+'){',source)
    source=re.sub(r'\b(float|int|bool|V) ', 'let ',source)
    source=source.replace('std::','')
    source=re.sub(r'(?<=[\d.])f\b','',source)
    # The two rotations are also used in the browser for the baked broom mesh.
    rider=(engine/'Rider.hpp').read_text()
    angles=rider[rider.index('float yaw='):rider.index('for(auto& vert:')]
    angles=re.sub(r'(?<=[\d.])f\b','',angles.replace('std::','').replace('float ','let '))
    return '''"use strict";
const {abs:fabsf,sin:sinf,cos:cosf,min,max}=Math;
const clamp=(x,a,b)=>max(a,min(x,b));
function vec(x=0,y=0,z=0){return new Vector(x,y,z)}
class Vector {
 constructor(x,y,z){this.x=x;this.y=y;this.z=z}
 add(b){return vec(this.x+b.x,this.y+b.y,this.z+b.z)}
 sub(b){return vec(this.x-b.x,this.y-b.y,this.z-b.z)}
 scale(a){return vec(this.x*a,this.y*a,this.z*a)}
 unit(){return this.scale(1/Math.hypot(this.x,this.y,this.z))}
 cross(b){return vec(this.y*b.z-this.z*b.y,this.z*b.x-this.x*b.z,this.x*b.y-this.y*b.x)}
}
const X=vec(1,0,0),Y=vec(0,1,0);
''' +source+'''
    camera(0);
    return {
        advance,leaf,camera,launch(){started=true},
        read(){return {t,z,lean,velocity,train:train(),leaves,nextLeaf,count,points,finished,started,rider,eye,front,right,up,fov,vx,vy}}
    };
}
function angles(f){
 const speed=f.velocity/25;
 '''+angles+'''
 return [pitch,yaw,f.lean];
}
'''
def verify(tmp,js,samples):
    test=tmp/'compare.js'
    test.write_text(js+"""
for(let pass=0;pass<3;pass++){
 const sim=newFlight();sim.launch();
 for(let i=0;i<2900;i++){
   sim.advance(1/96,[0,.22,-.29][pass],[0,-.13,.33][pass]);
   if(i%100===0||i===2899){
     const f=sim.read();
     console.log(pass,i,f.z,f.rider.x,f.rider.y,f.front.x,f.front.y,f.fov,f.leaves,f.points);
   }
 }
}""")
    results=subprocess.check_output(['node',test],text=True).splitlines()
    assert len(samples)==len(results)>0
    for a,b in zip(samples,results):
        for x,y,tol in zip(map(float,a.split()),map(float,b.split()),[0,0,.01,.01,.01,.002,.002,.002,0,.1]):
            if abs(x-y)>tol: raise ValueError(f'Flight mismatch\n{a}\n{b}')
    print(f'{len(samples)} native/browser flight samples matched')
with tempfile.TemporaryDirectory(dir=here) as d:
    tmp=Path(d)
    subprocess.run([os.getenv('CXX','c++'),'-std=c++17','-O2','export.cpp','-o',tmp/'exporter'],check=True)
    samples=subprocess.check_output([tmp/'exporter'],cwd=tmp,text=True).splitlines()
    js=flight_module()
    verify(tmp,js,samples)
    (out/'world.bin.gz').write_bytes(gzip.compress((tmp/'world.bin').read_bytes(),compresslevel=6,mtime=0))
    (out/'flight.js').write_text(js+(tmp/'shaders.js').read_text())
for texture in (game/'Scenery').glob('*.png'): shutil.copyfile(texture,out/texture.name)
for name in ('index.html','display.js','play.js'):
    if Path(name).is_file(): shutil.copyfile(name,out/name)
shutil.copyfile(here.parent/'Preview'/'0.jpg',out/'start.jpg')
shutil.copyfile(here.parent/'Preview'/'Flight.mp4',out/'Flight.mp4')
