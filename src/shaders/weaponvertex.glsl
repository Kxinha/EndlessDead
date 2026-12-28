R"GLSL(
#version 120
attribute vec3 vertexPosition;
attribute vec2 vertexTexCoord;
attribute vec3 vertexNormal;
uniform mat4 mvp;
uniform mat4 matNormal;
varying vec2 uv;
varying vec3 normal;
void main() {
    uv = vertexTexCoord;
    normal = (matNormal * vec4(vertexNormal, 0.)).xyz;
    gl_Position = mvp * vec4(vertexPosition, 1.);
}
)GLSL"
