#version 410

layout(location = 0) out vec4 FragColor;

in vec3 outWorldPos;
in vec2 outTexCoord;
in float outRelief;

uniform sampler2D gSandTexture;
uniform vec3 gLightDirection;
uniform vec4 gTerrainBounds; // minX, maxX, minZ, maxZ
uniform float gOceanMask;
uniform float gShoreBand;

void main()
{
    bool insideTerrainRect = outWorldPos.x > gTerrainBounds.x && outWorldPos.x < gTerrainBounds.y &&
                             outWorldPos.z > gTerrainBounds.z && outWorldPos.z < gTerrainBounds.w;
    float distToTerrainEdge = min(min(outWorldPos.x - gTerrainBounds.x, gTerrainBounds.y - outWorldPos.x),
                                  min(outWorldPos.z - gTerrainBounds.z, gTerrainBounds.w - outWorldPos.z));
    if (gOceanMask > 0.5 && insideTerrainRect && distToTerrainEdge > gShoreBand) {
        discard;
    }

    vec3 sandA = texture(gSandTexture, outTexCoord).rgb;
    vec3 sandB = texture(gSandTexture, outTexCoord * 0.37 + vec2(0.19, 0.43)).rgb;
    vec3 sand = mix(sandA, sandB, 0.35);

    float shoreLight = gOceanMask > 0.5 && insideTerrainRect
        ? 1.0 - smoothstep(gShoreBand * 0.25, gShoreBand, distToTerrainEdge)
        : 0.0;
    float reliefShade = clamp(outRelief * 0.035 + 0.55, 0.36, 0.82);
    vec3 lightDir = normalize(gLightDirection);
    float light = 0.55 + max(lightDir.y, 0.0) * 0.28;

    vec3 underwaterTint = vec3(0.58, 0.88, 0.93);
    vec3 finalColor = mix(sand * reliefShade * light, underwaterTint, 0.22);
    finalColor = mix(finalColor, vec3(0.82, 0.79, 0.61), shoreLight * 0.45);

    FragColor = vec4(finalColor, 1.0);
}
