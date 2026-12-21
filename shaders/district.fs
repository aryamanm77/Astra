#version 120
varying vec4 tint;
varying vec3 world,N;
varying vec2 uv;
varying vec3 nearCoord,farCoord;
uniform sampler2D texture0,texture1,texture2,texture3,texture4,texture5,texture6;
uniform vec4 sky,sun,shadows,drive,fire;
uniform vec3 eye;
uniform float quality,hdrTarget,wetMode;
varying float invW;

float noise(vec2 p){return fract(sin(dot(p,vec2(17.73,51.33)))*3211.49);}
vec3 linearize(vec3 s){return mix(s/12.92,pow((s+.055)/1.055,vec3(2.4)),step(.04045,s));}
vec3 srgb(vec3 s){return mix(s*12.92,1.055*pow(max(s,vec3(.000001)),vec3(.4166667))-.055,step(.0031308,s));}
vec3 film(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
float visibility(sampler2D sm,vec2 tc,float d){
    vec2 encoded=texture2D(sm,tc).rg;
    return step(d,dot(encoded,vec2(1.,.00392156863)));
}
float pcf(sampler2D sm,vec3 tc,float texel,float bias){
    float d=tc.z-bias;
    vec2 r=vec2(.33,.94)*shadows.z*texel;
    if(shadows.z==0.)return visibility(sm,tc.xy,d);
    return .25*(visibility(sm,tc.xy+r,d)+visibility(sm,tc.xy-r,d)
       +visibility(sm,tc.xy+vec2(r.y,-r.x),d)+visibility(sm,tc.xy+vec2(-r.y,r.x),d));
}
float sunlit(float ndl){
    if(shadows.x==0.)return 1.;
    vec2 e=abs(nearCoord.xy-.5);
    float edge=max(e.x,e.y);
    float bias=(.000083+.00023*(1.-ndl))*(1.+shadows.w*4.);
    float a=1.;
    if(edge<.497)a=pcf(texture3,nearCoord,shadows.x,bias);
    if(edge<.438)return a;
    float b=1.;
    if(shadows.y>0.&&max(abs(farCoord.x-.5),abs(farCoord.y-.5))<.49)
        b=pcf(texture6,farCoord,shadows.y,bias*3.5);
    return mix(a,b,smoothstep(.438,.497,edge));
}
vec3 brdf(vec3 n,vec3 V,vec3 base,float rough,float metal){
    vec3 H=normalize(V+sun.xyz);
    float nv=max(.03,dot(n,V)),nl=max(.01,dot(n,sun.xyz));
    float nh=max(dot(n,H),0.);
    float a=rough*rough;
    float x=nh*nh*(a*a-1.)+1.;
    float D=a*a/max(.00003,3.14159*x*x);
    float k=(rough+1.)*(rough+1.)*.125;
    float smith=1./(4.*(nv*(1.-k)+k)*(nl*(1.-k)+k));
    vec3 f0=mix(vec3(.04),base,metal);
    vec3 F=f0+(1.-f0)*pow(1.-clamp(dot(V,H),0.,1.),5.);
    return (1.-F)*(1.-metal)*base*.31831+min(vec3(3.),D*smith*F);
}
void main(){
    if(wetMode<0.&&world.y<.24)discard;
    float k=floor(tint.a*255.+.5);
    vec3 base=tint.rgb, n=normalize(N);
    vec3 v=normalize(eye-world);
    float day=sky.x, dark=1.-day, rain=step(2.5,sky.y);
    float rough=.78,metal=0.,ao=1.,env=0.;
    vec3 emit=vec3(0.);
    bool road=(k==4.||k==7.);
    bool pavement=(k==6.);
    if(k==9.||k==10.){
        vec4 detail=texture2D(texture4,uv);
        if(k==9.&&detail.a<.36)discard;
        base*=detail.rgb/max(detail.a,.6);
        if(k==9.)n=normalize(vec3(n.x*.5,1.,n.z*.5));
        else emit=base*(.05+dark*.37);
    }else if(k==1.||k==2.||k==4.||k==5.||pavement||k==21.||k==23.){
        bool turf=k==5.||k==21.;
        vec2 page=k==4.?vec2(0.):k==2.?vec2(0.,1.):turf?vec2(1.):vec2(1.,0.);
        vec2 p=abs(n.y)>.65?world.xz:vec2(abs(n.x)>.5?world.z:world.x,-world.y);
        vec2 coord=p/(k==4.?9.5:k==2.?4.2:6.5);
        vec2 tc=(page+.003+.994*fract(coord))*.5;
        vec3 tex=texture2D(texture0,tc).rgb;
        vec3 arm=texture2D(texture2,tc).rgb;
        ao=.54+.46*arm.r; rough=clamp(arm.g,.42,.98);metal=arm.b;
        float strength=k==4.?.68:k==2.?.72:turf?.64:.29;
        base=mix(base,tex*base*(k==4.?2.0:k==2.?2.15:turf?2.05:1.52),strength);
        if(quality>1.){
            vec2 bump=texture2D(texture1,tc).rg*2.-1.;
            n=normalize(n+vec3(bump.x,bump.y,bump.y)*(.09+.12*rain));
        }
        if(pavement){
            vec2 seam=abs(fract(p/1.52)-.5);
            base*=1.-.18*smoothstep(.476,.50,max(seam.x,seam.y));
        }
        if(k==4.){
            vec2 g=abs(mod(world.xz+50.,100.)-50.);
            float lane=min(g.x,g.y);
            float tire=abs(abs(mod(lane,3.8)-1.9)-.8);
            base*=1.-.084*(1.-smoothstep(.13,.47,tire))*smoothstep(9.,17.,max(g.x,g.y));
            base*=1.-.31*smoothstep(7.22,8.,lane);
            if(rain>0.){rough=.19+.19*tex.g;base*=.69;env=.34;
                vec2 laneCoord=abs(mod(world.xz+50.,100.)-50.);
                float across=min(laneCoord.x,laneCoord.y);
                float streak=pow(max(0.,1.-abs(across-5.7)*.63),3.);
                emit+=vec3(.19,.12,.047)*streak*dark*tex.g;}
        }
    }else if(k==3.||k==11.){
        vec2 cell=uv;
        vec2 t=fract(cell);
        vec2 border=min(t,1.-t);
        float id=noise(floor(cell)+floor(world.xz*.002));
        float edge=min(border.x,border.y);
        float borderWidth=k==11.?.026:.055;
        if(edge<borderWidth||abs(t.x-.5)<.011||abs(t.y-.76)<.012){
            base=vec3(.14,.165,.17);metal=.5;
        }else{
            float blind=step(.88-id*.53,t.y)*step(.44,id);
            base=mix(vec3(.105,.166,.209)+vec3(id*.08),vec3(.54,.52,.46),.53*blind);
            if(t.y>.53&&id<.19)base*=.58;
            rough=.12;env=.48-.2*blind;
            ao=.65+.35*smoothstep(.051,.15,edge);
            if(id>.52||k==11.)emit=vec3(1.,.59+.28*id,.29+.31*id)*dark*(.14+id*.43)*(1.-.62*blind)*(k==11.?.57:1.);
        }
    }else if(k==8.||k==15.||k==25.){metal=.68;rough=.37;env=.12;}
    else if(k==12.){metal=.28;rough=.26;env=.185;}
    else if(k==13.){rough=.13;env=.24;}
    else if(k==16.)emit=vec3(1.,.91,.71)*(.19+2.2*dark);
    else if(k==17.)emit=vec3(1.,.021,.005)*(.12+drive.z);
    else if(k==18.)emit=vec3(1.,.29,.025)*abs(drive.w);
    else if(k==19.)emit=base*2.7;
    else if(k==20.)emit=vec3(1.,.73,.51)*dark*2.;
    else if(k==22.)base*=.65+.26*step(.5,fract(uv.y*9.));

    vec3 albedo=linearize(clamp(base,0.,1.));
    float nl=max(0.,dot(n,sun.xyz));
    float shade=sunlit(nl);
    float hemi=clamp(.61+.39*n.y,.2,1.);
    vec3 ambient=mix(vec3(.032,.057,.112),vec3(.38,.466,.57),day)*hemi;
    if(quality>2.){
        float bearing=.5+atan(n.z+.0001,n.x+.0001)*.159155;
        vec2 probe=(vec2(512.5,80.5)+vec2(31.,15.)*vec2(fract(bearing+.5),n.y*.5+.5))/vec2(1024.,256.);
        vec3 irradiance=texture2D(texture5,probe,-5.).rgb;
        ambient=mix(ambient,irradiance*irradiance*(.1+.91*day),.27);
    }
    if(sky.y>0.5)ambient*=1.25;
    float ground=1.-.36*(1.-smoothstep(0.,3.,world.y))*(1.-abs(n.y));
    vec3 light=albedo*ambient*ao*ground;
    vec3 sunColor=mix(vec3(1.,.952,.87),vec3(1.13,.60,.29),sky.z);
    vec3 reflectance=quality>1.||env>.0?brdf(n,v,albedo,rough,metal):albedo*.31831;
    light+=reflectance*sunColor*nl*shade*sun.w*2.62;
    if(env>0.){
        vec3 rr=reflect(-v,n);
        vec2 coord=vec2(.5+atan(rr.x,rr.z)*.159155,clamp(.46+rr.y*.47,.01,.99));
        coord.x=.002+.495*coord.x;
        vec3 mirror=texture2D(texture5,coord,rough*3.).rgb;
        float f=pow(1.-clamp(abs(dot(n,v)),0.,1.),4.);
        vec3 brdfEnv=vec3(.38+f);
        if(quality>=3.){
            vec2 address=(vec2(512.5,.5)+63.*vec2(abs(dot(n,v)),rough))/vec2(1024.,256.);
            vec2 lut=texture2D(texture5,address,-5.).rg;
            brdfEnv=mix(vec3(.31),albedo,metal)*lut.x+lut.y+.12;
        }
        light+=mirror*mirror*env*brdfEnv*(.36+.64*shade)*(.23+.77*day);
    }
    if(dark>.01&&(road||pavement)){
        vec2 d=abs(mod(world.xz+50.,100.)-50.);
        vec2 lamp=vec2(min(d.x,d.y)-6.7,abs(max(d.x,d.y)-25.));
        float pool=max(0.,1.-length(lamp)/16.);
        float center=max(0.,1.-length(d-vec2(7.))/13.);
        light+=dark*vec3(1.,.69,.37)*(.42*pool*pool+.25*center*center)*(albedo+.086);
    }
    if(fire.w>0.){
        vec3 delta=fire.xyz-world;
        light+=(albedo+.04)*vec3(1.,.32,.067)*fire.w*87./(9.+dot(delta,delta));
    }
    if(wetMode>.5&&(road||pavement)){
        vec2 tc=farCoord.xy/max(.001,invW);
        vec2 ripple=texture2D(texture1,.49*fract(world.xz*.22)).rg-.5;
        tc+=ripple*vec2(.018,.085);
        vec3 ref=texture2D(texture6,clamp(tc,.001,.999)).rgb;
        float fresnel=.19+.65*pow(1.-abs(v.y),2.);
        light+=linearize(ref)*fresnel*(pavement?.44:1.3)*(.83+.46*ripple.x);
    }
    light+=emit;
    float fog=smoothstep(28.,sky.y==2.?129.:440.,length(eye-world))*sky.w;
    light=mix(light,mix(vec3(.018,.034,.076),vec3(.59,.72,.82),day),fog);
    light*=mix(1.23,.83,day);
    gl_FragColor=vec4(hdrTarget>.5?light:srgb(film(light)),1.);
}
