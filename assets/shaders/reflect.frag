// //reflect color from skybox * material specular color + output color

#version 430

//basic
in vec3 v2fPosition; //world-space frag pos
in vec3 v2fNormal;  //world-space surf norm
in vec2 v2fTexCoord;


layout( location = 0 ) out vec3 oColor;
layout( binding = 0) uniform sampler2D uTexture;

//camera + scene stuff
layout( location = 1) uniform vec3 uCameraPos; //got it <-
layout( location = 2 ) uniform vec3 uSunDirection;
layout( location = 3 ) uniform vec3 uSunColor;
layout( location = 4 ) uniform vec3 uSceneAmbient;

layout( location = 5 ) uniform vec3  uMatKa;
layout( location = 6 ) uniform vec3  uMatKd;
layout( location = 7 ) uniform vec3  uMatKs; //<- need this
layout( location = 8 ) uniform float uMatNs;

layout( location = 10) uniform int uLightCount;
layout( location = 11) uniform vec3 uLightPositions[6]; //11..16 again

layout(location = 17) uniform vec3 uLightColors[6]; //17..22 

//needs world-space camera pos, location 1
//need cubemap sampler
layout( binding = 18) uniform samplerCube uSkybox;
layout( binding = 19) uniform samplerCube uNightbox;
layout(location = 23) uniform float uSlider; //17..22 
//plus material specular colro, location 7

void main()
{   
    vec3 texColor = texture(uTexture, v2fTexCoord).rgb;

    vec3 ka = uMatKa * texColor; //ambient reflectance 
    vec3 ia = uSceneAmbient;    //incoming ambient light

    vec3 kd = uMatKd * texColor; //diffuse reflectance
    vec3 il = uSunColor; 
    float PI = 3.14159265359;     //get pi

    vec3 n = normalize (v2fNormal);
    vec3 l = normalize (uSunDirection); //normalized light direction

    float a = uMatNs;

    vec3 v = normalize( uCameraPos - v2fPosition); //view vector
    vec3 h = normalize( l + v);

  
    vec3 ks = uMatKs;

    float ie = 0.0;

    vec3 ambient = ka * ia;
    vec3 diffuse = kd * (il/PI);
    vec3 specular = ((a + 2.0)/8.0) * ks * il * pow(  max(0.0,dot (h, n)), a);

    vec3 reflected = reflect(-v, n); //-v so camera to frag


    oColor = ambient + (diffuse * max(0.0,dot(n, l))) + specular + ie;
    // p ios for the point lights coming in for 1.7
    for (int i = 0; i < uLightCount; i++){
        vec3 toLight = uLightPositions[i] - v2fPosition;
        float distSq = dot(toLight, toLight);
        vec3 pL = normalize(toLight);
        vec3 pIL = uLightColors[i]/distSq;

        vec3 pH = normalize(pL + v);
        vec3 pDiffuse = kd * (pIL/PI);
        vec3 pSpecular = ((a + 2.0)/8.0) * ks * pIL * pow(max(0.0, dot(pH, n)),a);
        oColor += pSpecular + (pDiffuse * max(0.0, dot(n, pL))) + ie;
    }
    //skybox reflect independent of point lights
    vec3 dayReflection = texture(uSkybox, reflected).rgb * ks;
    vec3 nightReflection = texture(uNightbox, reflected).rgb * ks;
    vec3 reflectionColor = mix(dayReflection, nightReflection, uSlider) * ks; //interpolation again
    oColor += reflectionColor;
    vec3 normal = normalize(v2fNormal);

}