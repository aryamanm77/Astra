#version 120
attribute vec3 vertexPosition;
attribute vec4 vertexColor;
attribute vec2 vertexTexCoord;
uniform mat4 mvp;
varying vec3 uv;
void main(){
    uv=vec3(vertexTexCoord,vertexColor.a*255.);
    gl_Position=mvp*vec4(vertexPosition,1.);
}
