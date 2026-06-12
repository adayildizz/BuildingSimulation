#version 410

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec2 vTexCoord;
layout(location = 2) in float vEdgeWeight;

uniform mat4 gVP;
uniform mat4 gModelMatrix;
uniform vec2 gWaterSize;
uniform float gTime;
uniform float gWaveStrength;
uniform float gOceanMask;

out vec3 outWorldPos;
out vec2 outTexCoord;
out float outWaveHeight;
out float outShoreAttenuation;
out float outEdgeWeight;

void main()
{
    vec3 localPosition = vPosition;
    vec4 baseWorldPosition = gModelMatrix * vec4(localPosition, 1.0);
    vec2 waveCoord = baseWorldPosition.xz * 0.018;
    float edgeDistance = max(abs(localPosition.x), abs(localPosition.z));
    float shoreMask = gOceanMask > 0.5 ? smoothstep(0.36, 0.50, edgeDistance) : 0.0;
    float waveScale = mix(1.0, 0.22, shoreMask);

    float largeWave = sin((waveCoord.x * 8.0) + gTime * 0.72) * 1.65;
    largeWave += cos((waveCoord.y * 6.5) + gTime * 0.58) * 1.30;
    float crossWave = sin((waveCoord.x - waveCoord.y) * 11.0 + gTime * 1.05) * 0.55;
    float ripple = sin((waveCoord.x + waveCoord.y) * 22.0 + gTime * 1.8) * 0.22;
    localPosition.y += (largeWave + crossWave + ripple) * gWaveStrength * waveScale;

    vec4 worldPosition = gModelMatrix * vec4(localPosition, 1.0);
    outWorldPos = worldPosition.xyz;
    outTexCoord = vTexCoord;
    outWaveHeight = localPosition.y;
    outShoreAttenuation = shoreMask;
    outEdgeWeight = vEdgeWeight;
    gl_Position = gVP * worldPosition;
}
