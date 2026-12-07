#version 430

in vec3 v2fPosition;
in vec3 v2fNormal;
in vec2 v2fTexCoord;

layout( location = 0 ) out vec3 oColor;
layout( binding = 0 ) uniform sampler2D uTexture;

// Camera + scene uniforms
layout( location = 1 ) uniform vec3 uCameraPos;
layout( location = 2 ) uniform vec3 uSunDirection;
layout( location = 3 ) uniform vec3 uSunColor;
layout( location = 4 ) uniform vec3 uSceneAmbient;

// Material uniforms
layout( location = 5 ) uniform vec3  uMatKa;
layout( location = 6 ) uniform vec3  uMatKd;
layout( location = 7 ) uniform vec3  uMatKs;
layout( location = 8 ) uniform float uMatNs;

// Point lights
layout( location = 10 ) uniform int  uLightCount;
layout( location = 11 ) uniform vec3 uLightPositions[6]; // 11..16
layout( location = 17 ) uniform vec3 uLightColors[6];    // 17..22

void main()
{
    const float PI = 3.14159265359;

    vec3 texColor = texture(uTexture, v2fTexCoord).rgb;

    vec3 ka = uMatKa * texColor;
    vec3 kd = uMatKd * texColor;
    vec3 ks = uMatKs;
    float a = uMatNs;

    vec3 n = normalize(v2fNormal);
    vec3 v = normalize(uCameraPos - v2fPosition);

    // Ambient term
    oColor = ka * uSceneAmbient;

    // Directional Sun (only evaluate if uSunDirection is non-zero to avoid normalize(0) -> NaN)
    if (length(uSunDirection) > 0.0) {
        vec3 l = normalize(uSunDirection);
        float nDotL = max(0.0, dot(n, l));

        vec3 diffuse = kd * (uSunColor / PI);
        vec3 specular = vec3(0.0);
        if (dot(n, l) > 0.0) {
            vec3 h = normalize(l + v);
            specular = ((a + 2.0) / 8.0) * ks * uSunColor * pow(max(0.0, dot(h, n)), a);
        }

        oColor += (diffuse * nDotL) + specular;
    }

    // Local Point Lights
    for (int i = 0; i < uLightCount; i++) {
        vec3 toLight = uLightPositions[i] - v2fPosition;
        float distSq = dot(toLight, toLight);
        vec3 pL = normalize(toLight);
        vec3 pIL = uLightColors[i] / distSq;

        float pNDotL = max(0.0, dot(n, pL));
        vec3 pDiffuse = kd * (pIL / PI);
        vec3 pSpecular = vec3(0.0);
        if (dot(n, pL) > 0.0) {
            vec3 pH = normalize(pL + v);
            pSpecular = ((a + 2.0) / 8.0) * ks * pIL * pow(max(0.0, dot(pH, n)), a);
        }

        oColor += (pDiffuse * pNDotL) + pSpecular;
    }
}