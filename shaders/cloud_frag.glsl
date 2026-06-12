#version 410

layout(location = 0) out vec4 FragColor;

in vec2 outUV;
in float outNoise;
in float outOpacity;

uniform float gTime;
uniform vec3 gSkyColor;
uniform vec3 gSunDir;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i),           hash(i + vec2(1.0, 0.0)), u.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), u.x), u.y);
}
float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.5;
    for (int i = 0; i < 6; i++) {
        v += a * noise(p);
        p  = p * 2.13 + vec2(1.7, 9.2);
        a *= 0.52;
    }
    return v;
}

void main()
{
    vec2 drift = vec2(gTime * 0.012 + outNoise * 7.3, gTime * 0.004 + outNoise * 3.1);
    vec2 uv    = outUV * 3.5 + drift;

    float density = fbm(uv);

    vec2 centered = outUV * 2.0 - 1.0;
    float edgeDist = 1.0 - dot(centered, centered);
    float edgeMask = smoothstep(0.0, 0.45, edgeDist);

    float cloud = smoothstep(0.46, 0.75, density) * edgeMask;

    if (cloud < 0.01) discard;

    float sunInfluence = max(dot(gSunDir, vec3(0.0, 1.0, 0.0)), 0.0);
    vec3 brightSide = mix(vec3(0.88, 0.88, 0.88), vec3(0.98, 0.97, 0.96), sunInfluence);
    vec3 darkSide   = mix(vec3(0.55, 0.58, 0.65), vec3(0.75, 0.76, 0.78), sunInfluence);
    vec3 cloudColor = mix(darkSide, brightSide, cloud);

    float alpha = cloud * outOpacity;
    alpha = clamp(alpha, 0.0, 0.92);

    FragColor = vec4(cloudColor, alpha);
}
