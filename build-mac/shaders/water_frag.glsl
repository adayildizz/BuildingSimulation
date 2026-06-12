#version 410

layout(location = 0) out vec4 FragColor;

in vec3 outWorldPos;
in vec2 outTexCoord;
in float outWaveHeight;
in float outShoreAttenuation;
in float outEdgeWeight;

uniform sampler2D gDudvMap;
uniform sampler2D gNormalMap;
uniform sampler2D gSceneDepth;
uniform sampler2D gSceneColor;
uniform vec3 gCameraPosition;
uniform vec3 gLightDirection;
uniform vec3 gSkyColor;
uniform vec3 gShallowColor;
uniform vec3 gDeepColor;
uniform float gTime;
uniform float gNormalScale;
uniform vec2 gViewportSize;
uniform vec4 gTerrainBounds; // minX, maxX, minZ, maxZ
uniform float gOceanMask;
uniform float gShoreBand;
uniform bool gIsLakeMesh;

vec2 rotate2D(vec2 value, float angle)
{
    float s = sin(angle);
    float c = cos(angle);
    return vec2(value.x * c - value.y * s, value.x * s + value.y * c);
}

void main()
{
    bool insideTerrainRect = outWorldPos.x > gTerrainBounds.x && outWorldPos.x < gTerrainBounds.y &&
                             outWorldPos.z > gTerrainBounds.z && outWorldPos.z < gTerrainBounds.w;
    float distToTerrainEdge = min(min(outWorldPos.x - gTerrainBounds.x, gTerrainBounds.y - outWorldPos.x),
                                  min(outWorldPos.z - gTerrainBounds.z, gTerrainBounds.w - outWorldPos.z));
    if (gOceanMask > 0.5 && insideTerrainRect && distToTerrainEdge > gShoreBand) {
        discard;
    }
    float oceanShoreFade = gOceanMask > 0.5 && insideTerrainRect
        ? 1.0 - smoothstep(gShoreBand * 0.35, gShoreBand, distToTerrainEdge)
        : 1.0;

    vec2 screenUV = gl_FragCoord.xy / gViewportSize;
    float sceneDepth = texture(gSceneDepth, screenUV).r;
    float waterDepth = gl_FragCoord.z;
    bool hasSceneSurface = sceneDepth < 0.9999 && sceneDepth > waterDepth;
    float depthGap = hasSceneSurface ? max(sceneDepth - waterDepth, 0.0) : 1.0;
    float terrainContact = (!gIsLakeMesh && hasSceneSurface) ? (1.0 - smoothstep(0.00012, 0.0024, depthGap)) : 0.0;
    terrainContact *= oceanShoreFade;
    float shallowWater = hasSceneSurface ? (1.0 - smoothstep(0.0007, 0.018, depthGap)) : 0.42;

    vec2 flowA = vec2(gTime * 0.035, gTime * 0.018);
    vec2 flowB = vec2(-gTime * 0.022, gTime * 0.030);
    vec2 worldUV = outWorldPos.xz * 0.0045;
    vec2 worldUV2 = rotate2D(outWorldPos.xz * 0.0075, 0.83);
    vec2 worldUV3 = rotate2D(outWorldPos.xz * 0.0130, -0.58);

    vec2 distortionA = texture(gDudvMap, worldUV + flowA).rg * 2.0 - 1.0;
    vec2 distortionB = texture(gDudvMap, worldUV2 + flowB).rg * 2.0 - 1.0;
    vec2 distortionC = texture(gDudvMap, worldUV3 - flowA * 0.65).rg * 2.0 - 1.0;
    vec2 distortion = (distortionA * 0.48 + distortionB * 0.34 + distortionC * 0.18) *
                      mix(0.070, 0.020, max(terrainContact, outShoreAttenuation));

    vec3 normalA = texture(gNormalMap, worldUV + distortion + flowA).rgb * 2.0 - 1.0;
    vec3 normalB = texture(gNormalMap, worldUV2 - distortion + flowB).rgb * 2.0 - 1.0;
    vec3 normalC = texture(gNormalMap, worldUV3 + distortion * 0.55 - flowA).rgb * 2.0 - 1.0;
    vec3 normal = normalize(vec3((normalA.xz * 0.46 + normalB.xz * 0.34 + normalC.xz * 0.20) * gNormalScale,
                                 normalA.y * 0.46 + normalB.y * 0.34 + normalC.y * 0.20).xzy);
    normal = normalize(mix(vec3(0.0, 1.0, 0.0), normal, 0.78));

    vec3 viewDir = normalize(gCameraPosition - outWorldPos);
    vec3 lightDir = normalize(gLightDirection);
    vec3 reflectedView = reflect(-viewDir, normal);
    vec2 reflectionUV = vec2(screenUV.x, 1.0 - screenUV.y);
    reflectionUV += normal.xz * 0.045 + distortion * 0.35;
    reflectionUV = clamp(reflectionUV, vec2(0.002), vec2(0.998));
    vec3 sceneReflection = texture(gSceneColor, reflectionUV).rgb;

    float fresnel = pow(1.0 - clamp(dot(viewDir, normal), 0.0, 1.0), 4.0);
    fresnel = clamp(fresnel + 0.18, 0.0, 1.0);

    float waveTint = clamp(outWaveHeight * 0.12 + 0.5, 0.0, 1.0);
    vec3 waterColor = mix(gDeepColor, gShallowColor, max(waveTint * 0.55, shallowWater));
    vec3 skyReflection = mix(gSkyColor, vec3(0.72, 0.88, 1.0), clamp(reflectedView.y * 0.5 + 0.5, 0.0, 1.0));
    skyReflection = mix(skyReflection, sceneReflection, 0.48);

    float sparkle = pow(max(dot(reflect(-lightDir, normal), viewDir), 0.0), 96.0);
    sparkle += pow(max(dot(reflect(-lightDir, normal), viewDir), 0.0), 18.0) * 0.16;

    vec3 finalColor = mix(waterColor, skyReflection, fresnel);
    finalColor += vec3(1.0, 0.92, 0.72) * sparkle;
    finalColor += gShallowColor * 0.08;

    float foamNoise = texture(gDudvMap, worldUV3 * 1.35 + flowA * 2.0).r;
    float foam = terrainContact * smoothstep(0.68, 0.92, foamNoise + shallowWater * 0.10);
    foam = max(foam, outShoreAttenuation * terrainContact * 0.18);
    foam = clamp(foam, 0.0, 0.55);
    finalColor = mix(finalColor, vec3(0.92, 0.98, 1.0), foam);

    float alpha = mix(0.70, 0.94, max(fresnel, shallowWater * 0.55));
    if (!gIsLakeMesh) {
        alpha = mix(alpha * 0.70, alpha, smoothstep(0.00025, 0.004, depthGap));
        alpha *= oceanShoreFade;
    } else {
        alpha = max(alpha, 0.78);
    }
    alpha = clamp(alpha + foam * 0.12, 0.0, 0.96);
    if (!gIsLakeMesh && alpha < 0.02) {
        discard;
    }
    if (gIsLakeMesh) {
        float edgeFade = smoothstep(0.0, 0.75, outEdgeWeight);
        alpha *= edgeFade;
        if (alpha < 0.01) discard;
    }
    FragColor = vec4(finalColor, alpha);
}
