#version 430
in vec3 v2fColor;
in vec3 v2fNormal;
layout( location = 2 ) uniform vec3 uBaseColor;
layout( location = 0 ) out vec3 oColor;
layout( location = 3 ) uniform vec3 uLightDir; // should be normalized! ∥uLightDir∥ = 1
layout( location = 4 ) uniform vec3 uLightDiffuse;
layout( location = 5 ) uniform vec3 uSceneAmbient;
layout( location = 10) uniform int uLightCount; //0..6
layout(location = 11 ) uniform vec3 uLightPositions[6]; //locations 11..16
//11...6
layout( location = 17) uniform vec3 uLightColors[6]; //17..22
void main()
{
    //oColor = v2fColor;
    vec3 normal = normalize(v2fNormal);
    float nDotL = max( 0.0, dot( normal, uLightDir ) );
    oColor = normal;
    //oColor = (uSceneAmbient + nDotL * uLightDiffuse) * v2fColor;
    
}