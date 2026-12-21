#version 120
// Motion pass on low-end adapters. Reuse the same material IDs, sun and cached depth.
varying vec4 tint;
varying vec3 world,N;
varying vec2 uv;
varying vec3 nearCoord;
uniform sampler2D texture0,texture3,texture4;
uniform vec4 sky,sun,shadows;
uniform vec3 eye;
void main(){
    vec3 base=tint.rgb;
    float k=floor(tint.a*255.+.5);
    vec3 n=normalize(N);
    if(k==4.||k==6.||k==2.||k==5.){
        vec2 tile=k==4.?vec2(0.):k==6.?vec2(1.,0.):k==2.?vec2(0.,1.):vec2(1.);
        vec2 coord=k==2.?vec2(abs(n.z)>.5?world.x:world.z,-world.y):world.xz;
        vec3 tex=texture2D(texture0,.5*(tile+.003+.994*fract(coord/(k==4.?9.5:5.)))).rgb;
        base*=.48+tex*(k==6.?.77:1.08);
    }else if(k==3.||k==11.){
        vec2 t=abs(fract(uv)-.5);
        float id=fract(sin(dot(floor(uv),vec2(17.73,51.33)))*3211.49);
        base=vec3(.15,.22,.255)+id*.121;
        if(max(t.x,t.y)>.45||t.x<.015||abs(t.y-.26)<.012)base=vec3(.17,.19,.22);
    }else if(k==9.||k==10.){
        vec4 decal=texture2D(texture4,uv);
        if(k==9.&&decal.a<.36)discard;
        base*=decal.rgb/max(decal.a,.6);
        if(k==9.)n=vec3(0.,1.,0.);
    }
    float vis=1.;
    if(shadows.x>0.&&max(abs(nearCoord.x-.5),abs(nearCoord.y-.5))<.49){
        vec2 rg=texture2D(texture3,nearCoord.xy).rg;
        vis=step(nearCoord.z-.0002,rg.r+rg.g/255.);
    }
    vec3 light=(vec3(.55,.63,.71)*(.78+.22*n.y)+vec3(.54,.47,.37)*max(0.,dot(n,sun.xyz))*vis*sun.w);
    vec3 col=base*light;
    gl_FragColor=vec4(mix(col,vec3(.74,.81,.87),smoothstep(35.,400.,length(eye-world))*.75),1.);
}
