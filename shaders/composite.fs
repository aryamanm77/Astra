#version 120
varying vec2 fragTexCoord;
uniform sampler2D texture0,sceneDepth;
uniform vec2 pixel;
uniform float hdrTarget;
vec3 display(vec3 x){
    vec3 s=clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);
    return mix(12.92*s,1.055*pow(max(s,vec3(.000001)),vec3(.4166667))-.055,step(.0031308,s));
}
// Reconstruct static depth before drawing traffic. Filter high-contrast diagonals only.
void main(){
    vec2 uv=fragTexCoord;
    vec3 base=texture2D(texture0,uv).rgb;
    if(pixel.x>0.){
        vec3 a=texture2D(texture0,uv+vec2(pixel.x,0.)).rgb;
        vec3 b=texture2D(texture0,uv-vec2(pixel.x,0.)).rgb;
        vec3 c=texture2D(texture0,uv+vec2(0.,pixel.y)).rgb;
        vec3 d=texture2D(texture0,uv-vec2(0.,pixel.y)).rgb;
        vec3 avg=.25*(a+b+c+d);
        float edge=dot(abs(a-b)+abs(c-d),vec3(.2,.54,.26));
        base=mix(base,avg,.48*smoothstep(.16,.64,edge));
    }
    gl_FragColor=vec4(hdrTarget>.5?display(base):base,1.);
    gl_FragDepth=texture2D(sceneDepth,uv).r;
}
