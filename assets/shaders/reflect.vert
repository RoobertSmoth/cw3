#version 430
//copy of default.vert
layout( location = 0 ) in vec3 iPosition;
layout( location = 1) in vec2 iTexCoord;
layout( location = 2 ) in vec3 iNormal;
layout( location = 0 ) uniform mat4 uProjCameraWorld;
layout( location = 9) uniform mat4 uModel; //everything up to 8 is occupied

out vec3 v2fPosition;
out vec2 v2fTexCoord;
out vec3 v2fNormal;
void main()
{
    
    // Copy position to the built-in gl Position attribute
    // This attribute is the clip space position (homogeneous vertex position), which is always a vec4. For
    // now, we set z and w to zero and one, respectively. (z = zero is in the middle of the OpenGL clip space.
    // w = one, since this is a point and not a direction.)
    //gl_Position = uProjCameraWorld * vec4( iPosition, 1.0 );
    gl_Position = uProjCameraWorld * uModel * vec4( iPosition, 1.0 );

    //1.6 new:
    vec3 worldPos = (uModel * vec4(iPosition, 1.0)).xyz;
    vec3 worldNorm = normalize(mat3(uModel) * iNormal);
    v2fPosition = worldPos;
    v2fNormal = worldNorm;

    //old@
    // v2fPosition = iPosition;
    // v2fNormal = iNormal;
    v2fTexCoord = iTexCoord;
}