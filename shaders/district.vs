#version 120
attribute vec3 vertexPosition;
attribute vec3 vertexNormal;
attribute vec4 vertexColor;
attribute vec2 vertexTexCoord;
uniform mat4 mvp,matModel,sunVP,farVP;
uniform vec4 body,drive;
varying vec4 tint;
varying vec3 world,N;
varying vec2 uv;
varying vec3 nearCoord,farCoord;
varying float invW;

void main(){
    vec3 p=vertexPosition;
    vec3 n=vertexNormal;
    uv=vertexTexCoord;
    tint=vertexColor;
    float k=floor(tint.a*255.0+.5);
    if(k==12.0)tint.rgb=body.rgb;
    if(k==18.0&&p.z*drive.w<0.)tint.a=1.;
    if(k==14.0||k==15.0||k==24.0||k==25.0){
        vec3 center=vec3(uv.x,uv.y,sign(p.z)*body.w);
        vec3 q=p-center;
        float t=drive.x;
        mat2 spin=mat2(cos(t),-sin(t),sin(t),cos(t));
        q.xy=spin*q.xy;
        n.xy=spin*n.xy;
        if(k>=24.0){
            t=drive.y;
            mat2 steer=mat2(cos(t),sin(t),-sin(t),cos(t));
            q.xz=steer*q.xz;
            n.xz=steer*n.xz;
        }
        p=q+center;
    }
    world=(matModel*vec4(p,1.0)).xyz;
    N=mat3(matModel)*n;
    nearCoord=(sunVP*vec4(world,1.)).xyz*.5+.5;
    vec4 projected=farVP*vec4(world,1.);
    farCoord=projected.xyz*.5+projected.w*.5;
    invW=projected.w;
    gl_Position=mvp*vec4(p,1.);
}
