#version 430
layout(location = 0) in vec3 iPosition;
layout( location = 0) uniform mat4 uProj;
layout(location = 1) uniform mat4 uView;

out vec3 v2fTexCoord;

void main()
{
    v2fTexCoord= iPosition;
    mat4 rotView = mat4(mat3(uView));
    vec4 pos = uProj * rotView * vec4(iPosition, 1.0);
    gl_Position = pos.xyww;
    
}
