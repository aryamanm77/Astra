#version 120
varying vec4 tint;
varying vec3 world;
varying vec2 uv;
varying float depth;
uniform vec4 sky;
float noise(vec2 p){return fract(sin(dot(p,vec2(17.73,51.33)))*3211.49);}
void main(){
 vec3 base=tint.rgb;
 float k=floor(tint.a*255.0+.5);
 float lamp=0.0;
 if(k<5.0){
 vec2 cell=uv/vec2(k==2.0?1.7:3.1,3.35);
 vec2 t=fract(cell);
 float id=noise(floor(cell)+floor(world.xz*.001));
 float dx=abs(t.x-.5);
 float dy=abs(t.y-.5);
 float width=k==2.0?.485:k==3.0?.31:.397;
 float height=k==2.0?.45:.355;
 if(dx<width&&dy<height){
 vec3 window=mix(vec3(.085,.14,.18),vec3(.42,.58,.65),.15+world.y*.012+id*.32);
 if(t.y>.66+id*.18)window*=.58;
 if(id<.19)window+=vec3(.19,.17,.145);
 if(dx<.009||dy>.325||dx>width-.026||t.y<.29&&t.y>.26)window*=.48;
 else if(id>.54)lamp=.82;
 base=window;
 }else{
 if(dy>.474)base*=.74;
 if(t.y<.13)base*=1.14;
 if(k==3.0)base*=.91+.09*noise(floor(uv*vec2(4.,10.)));
 }
 base*=.76+.24*smoothstep(0.,10.,world.y);
 }else if(k==5.0){
 float grain=noise(floor(world.xz*13.0));
 base*=.91+grain*.14+.045*noise(floor(world.xz*.95));
 if(sky.y>2.5)base=base*.68+vec3(.09,.14,.18)*grain;
 }
 vec3 color=mix(base*vec3(.19,.255,.37),base*mix(vec3(1.1,.77,.56),vec3(1.02,1.01,.98),sky.w),sky.x);
 color=mix(color,vec3(1.,.79,.47),lamp*(1.-sky.x));
 float fog=smoothstep(22.,sky.y==2.?139.:430.,depth);
 color=mix(color,mix(vec3(.055,.1,.18),vec3(.73,.82,.87),sky.x),fog*.87*(1.0-sky.z));
 gl_FragColor=vec4(color,1.);
}

