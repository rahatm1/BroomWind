#pragma once
namespace wind {
constexpr const char *skyVertex=R"(#version 300 es
out vec2 uv;
void main(){
    vec2 a=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
    uv=a;
    gl_Position=vec4(a,1.,1.);
})";
constexpr const char *skyFragment=R"(#version 300 es
precision highp float;
in vec2 uv;
uniform vec3 rightAxis,upAxis,forwardAxis;
uniform vec2 lens;
uniform sampler2D sky;
out vec4 frag;
void main(){
    vec3 ray=normalize(forwardAxis+uv.x*lens.x*rightAxis+uv.y*lens.y*upAxis);
    vec2 at=vec2(.39+atan(ray.x,ray.z)*.415,.913-asin(ray.y)*1.075);
    vec3 c=texture(sky,clamp(at,.002,.998)).rgb;
    frag=vec4(mix(c,vec3(.74,.836,.89),smoothstep(.927,1.07,at.y)),1);
})";
constexpr const char *sceneVertex=R"(#version 300 es
precision highp float;
layout(location=0) in vec3 pos;
layout(location=1) in vec3 color;
layout(location=2) in vec3 texCoord;
layout(location=3) in float texKind;
uniform vec3 eye,forwardAxis,rightAxis,upAxis;
uniform vec2 lens;
uniform float time;
uniform vec3 offset;
out vec2 st;
out vec3 tint;
out vec3 world;
out float depth;
flat out int mat;
void main(){
    world=pos+offset;
    mat=int(texKind+.1);
    st=texCoord.xy;
    tint=color;
    if(mat==4)world.x+=sin(time+world.z*.45+world.x*.6)*.084*(1.-st.y);
    if(mat==5)world.x+=cos(time*2.+world.x+world.z*.8)*.028*(1.-fract(st.y*2.));
    vec3 p=world-eye;
    depth=dot(p,forwardAxis);
    gl_Position=vec4(vec2(dot(p,rightAxis),dot(p,upAxis))/lens,1.00052*depth-.16,depth);
})";
constexpr const char *sceneFragment=R"(#version 300 es
precision highp float;
in vec2 st;
in vec3 tint;
in vec3 world;
in float depth;
flat in int mat;
uniform sampler2D surfaces,trees,grass;
uniform float time;
out vec4 frag;
float hash(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
float noise(vec2 p){
    vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);
    return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);
}
vec2 tile(vec2 x){return .008+.484*abs(fract(x*.5)*2.-1.);}
void main(){
    vec3 col=tint;
    float alpha=1.;
    if(mat==3){
        vec2 p=world.xz;
        float n=noise(p*.51);
        float j=noise(p*4.);
        float r=abs(st.x+.09*sin(p.y*.75)+.26*(n-.5));
        float w=abs(r-.74);
        vec3 field=texture(surfaces,tile(p*vec2(.31,.46))).rgb;
        vec3 dirt=texture(surfaces,vec2(.5,0)+tile(p*vec2(.43,.65))).rgb;
        float path=1.-smoothstep(.28,.66,w+.34*(j-.5)+.25*(n-.5));
        float forest=smoothstep(415.,490.,p.y);
        field=field*vec3(.84,.90,.85)+vec3(.08,.115,.145);
        col=mix(field*(.76+.47*n),dirt*vec3(.95,.97,1.02)*(.79+.29*j),path);
        col*=mix(.95,1.13,noise(p*.063));
        float water=smoothstep(.71,.80,noise(p*vec2(2.4,.89)))*(1.-smoothstep(.12,.24,w));
        col=mix(col,vec3(.56,.615,.72),water*.77);
        float canopy=noise(p*.19)+.32*noise(p*1.03)+.22*j;
        float shade=smoothstep(.6,.93,canopy)*(.93-.53*smoothstep(0.,3.,r));
        col*=mix(vec3(1),vec3(.41,.58,.74),shade*(.58+forest*.68));
        col*=1.-.36*smoothstep(1.16,1.6,r)*(1.-smoothstep(1.8,2.4,r));
        col+=.056*(hash(floor(p*80.))-.5)*(1.-smoothstep(4.,16.,depth));
        col*=mix(vec3(1.),vec3(.66,.79,.8),forest);
    } else if(mat==1 || mat==2){
        vec2 uv=clamp(st,.007,.993)*.5+vec2(mat==2?.5:0.,.5);
        vec3 tex=texture(surfaces,uv).rgb;
        col*=mat==2?tex*1.2:tex*1.65;
    } else if(mat==4||mat==5){
        vec4 tex;
        if(mat==4)tex=texture(trees,st);
        else tex=texture(grass,st);
        float limit=mat==4?.38:.854;
        if(mat==5){
            float edge=smoothstep(.0,.22,min(st.x,1.-st.x));
            float blade=hash(floor(st*vec2(654.,1.)));
            if(edge*(.6+.4*blade)<(1.-fract(st.y*2.))*.88+.06)discard;
            limit+=.09*(blade-.5);
        }
        if(tex.a<limit)discard;
        col*=tex.rgb;
        if(mat==4)col*=.8+.23*smoothstep(0.,14.,world.y+16.*smoothstep(438.,481.,world.z));
        if(mat==5) {
            col*=vec3(.96,1.,1.03)*(.8+.38*noise(world.xz*.77));
            col*=mix(.94,1.,smoothstep(0.,.43,world.y));
        }
    } else if(mat==8){
        alpha=pow(max(0.,1.-4.*dot(st-.5,st-.5)),2.)*tint.r;
        col=vec3(.039,.079,.16);
    } else if(mat==6||mat==7){
        float f=1.-4.*dot(st-.5,st-.5);
        if(f<=0.)discard;
        alpha=f*f*tint.b;
        if(mat==7) alpha*=.65+.42*noise(world.xy*1.5+world.z);
        col=vec3(tint.r,tint.g,1.);
    }
    float fog=1.-exp(-max(depth-8.,0.)*.0067);
    float forest=smoothstep(406.,500.,world.z);
    float gorge=smoothstep(180.,254.,world.z)*(1.-smoothstep(392.,469.,world.z));
    fog=max(fog,gorge*(1.-smoothstep(-39.,-6.,world.y))*.84);
    if(mat!=6 && mat!=7){
        vec3 haze=mix(vec3(.66,.81,.90),vec3(.53,.72,.75),forest);
        col*=mix(vec3(1),vec3(.75,.86,.93),forest*.62);
        col=mix(col,haze,min(1.,fog*(1.+forest*.55)));
        col=mix(col,vec3(.73,.835,.89),smoothstep(126.,212.,depth));
        if(forest>0. && depth>6.) {
            float shaft=world.x+.52*world.y+.42*world.z;
            float ray=pow(max(0.,sin(shaft*.87)),8.)*.09+pow(max(0.,sin(shaft*.38)),4.)*.14;
            col=mix(col,vec3(1.,.97,.71),forest*ray*smoothstep(6.,25.,depth));
        }
        if(mat==3 && gorge>0.)col=mix(col,vec3(.74,.836,.89),smoothstep(46.,106.,abs(world.x))*gorge);
    }
    frag=vec4(col,alpha);
})";
}
