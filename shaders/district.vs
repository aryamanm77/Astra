#version 120
attribute vec3 vertexPosition;
attribute vec4 vertexColor;
attribute vec2 vertexTexCoord;
uniform mat4 mvp;
varying vec4 tint;
varying vec3 world;
varying vec2 uv;
varying float depth;
void main(){
 world=vertexPosition;
 uv=vertexTexCoord;
 tint=vertexColor;
 gl_Position=mvp*vec4(world,1.0);
 depth=gl_Position.w;
}
