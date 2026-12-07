#version 430
in vec3 v2fTexCoord;
layout( binding = 0) uniform samplerCube uSkybox;
layout( binding = 1) uniform samplerCube uNightbox;
layout(location = 2) uniform float uSlider;

layout( location = 0) out vec3 oColor;


void main()
{   
    vec3 dayColor = texture(uSkybox, v2fTexCoord).rgb;
    vec3 NightColor = texture(uNightbox, v2fTexCoord).rgb;
    oColor = mix(dayColor, NightColor, uSlider); //interpolation

}
