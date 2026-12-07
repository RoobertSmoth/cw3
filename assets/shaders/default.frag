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
    float PI = 3.14159265359;     //get pi

    vec3 texColor = texture(uTexture, v2fTexCoord).rgb;

    vec3 ka = uMatKa * texColor; //ambient reflectance 
    vec3 kd = uMatKd * texColor; //diffuse reflectance
    vec3 ks = uMatKs;
    float a = uMatNs;
    vec3 ia = uSceneAmbient;    //incoming ambient light

    vec3 n = normalize (v2fNormal);
    vec3 v = normalize( uCameraPos - v2fPosition); //view vector
    float ie = 0.0;
   
    vec3 il = uSunColor; 
    //all this stuff stays 

    vec3 ambient = ka * ia;
    oColor = ambient; //default

    //fix the issue
    if (length(uSunDirection )> 0.0)
    {
        vec3 l = normalize (uSunDirection); //normalized light direction
        float nDotL = max(0.0, dot(n, l));
        vec3 diffuse = kd * (il/PI);

        vec3 specular = vec3(0.0);
        if (dot(n, l) > 0.0) {
            vec3 h = normalize(l + v);
            specular = ((a + 2.0)/8.0) * ks * il * pow(  max(0.0,dot (h, n)), a);
        }
        oColor += (diffuse * nDotL) + specular;

    }

    //oColor = ambient + (diffuse * max(0.0,dot(n, l))) + specular + ie;
    // p ios for the point lights coming in for 1.7
    for (int i = 0; i < uLightCount; i++){
        vec3 toLight = uLightPositions[i] - v2fPosition;
        float distSq = dot(toLight, toLight);
        vec3 pL = normalize(toLight);
        vec3 pIL = uLightColors[i] / distSq;

        float pNDotL = max(0.0, dot(n, pL));
        vec3 pDiffuse = kd * (pIL/PI);
        vec3 pSpecular = vec3(0.0);
        if (dot(n, pL)> 0.0){
            vec3 pH = normalize(pL + v);
            pSpecular = ((a + 2.0)/8.0) * ks * pIL * pow(max(0.0, dot(pH, n)),a);
        }

        //vec3 pSpecular = ((a + 2.0)/8.0) * ks * pIL * pow(max(0.0, dot(pH, n)),a);
        //oColor += pSpecular + (pDiffuse * max(0.0, dot(n, pL))) + ie;
        oColor += (pDiffuse * pNDotL) + pSpecular + ie;
    }
    vec3 normal = normalize(v2fNormal);
    //float nDotL = max( 0.0, dot( normal, vec3(0.0, 1.0, -1.0) ) );

    //oColor = vec3((0.15 + nDotL * 0.85));
    //oColor = texture(uTexture, v2fTexCoord).rgb;
    //oColor = vec3(v2fTexCoord.x, v2fTexCoord.y, 0.0);
    //oColor = vec3(1.0,0.0,0.0);
    /*
    pass stuff like normal/ambient/specular to debug if they're right (into oColor)    
    
    */
    //oColor = normal;
}