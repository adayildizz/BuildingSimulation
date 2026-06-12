#version 410

layout(location = 0) in vec3 vCenter;
layout(location = 1) in vec2 vCorner;
layout(location = 2) in vec2 vSize;
layout(location = 3) in float vNoise;
layout(location = 4) in float vOpacity;

uniform mat4 gVP;
uniform vec3 gCameraRight;
uniform vec3 gCameraUp;
uniform float gTime;

out vec2 outUV;
out float outNoise;
out float outOpacity;

void main()
{
    vec3 worldPos = vCenter
        + gCameraRight * vCorner.x * vSize.x
        + gCameraUp    * vCorner.y * vSize.y;

    outUV      = vCorner * 0.5 + 0.5;
    outNoise   = vNoise;
    outOpacity = vOpacity;
    gl_Position = gVP * vec4(worldPos, 1.0);
}
