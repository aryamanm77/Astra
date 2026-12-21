#version 120
uniform sampler2D texture0;
varying vec3 uv;
void main(){
    if(abs(uv.z-4.)<.5||abs(uv.z-6.)<.5||abs(uv.z-7.)<.5)discard;
    if(abs(uv.z-9.)<.5&&texture2D(texture0,uv.xy).a<.4)discard;
    float s=gl_FragCoord.z*255.;
    gl_FragColor=vec4(floor(s)/255.,fract(s),0.,1.);
}
