#version 410

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec2 vTexCoord;

uniform mat4 gVP;
uniform mat4 gModelMatrix;

out vec3 outWorldPos;
out vec2 outTexCoord;
out float outRelief;

void main()
{
    vec3 localPosition = vPosition;
    float broadRipple = sin(localPosition.x * 18.0) * 1.4 + cos(localPosition.z * 15.0) * 1.0;
    float fineRipple = sin((localPosition.x + localPosition.z) * 44.0) * 0.35;
    localPosition.y += broadRipple + fineRipple;

    vec4 worldPosition = gModelMatrix * vec4(localPosition, 1.0);
    outWorldPos = worldPosition.xyz;
    outTexCoord = worldPosition.xz * 0.035;
    outRelief = localPosition.y;
    gl_Position = gVP * worldPosition;
}
