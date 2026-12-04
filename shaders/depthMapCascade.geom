#version 410 core

// primeste triunghiuri, si ruleaza per triunghi de 5 ori
layout(triangles, invocations = 5) in;

layout(triangle_strip, max_vertices = 3) out;

layout (std140) uniform LightSpaceMatrices
{
    mat4 lightSpaceMatrices[5];
};
/*
uniform mat4 lightSpaceMatrices[16];
*/

void main()
{
    for (int i = 0; i < 3; ++i)
    {
        gl_Position = lightSpaceMatrices[gl_InvocationID] * gl_in[i].gl_Position;

        // spune pe care pozitite din shadowMapArray sa mearga
        gl_Layer = gl_InvocationID;
        EmitVertex();
    }
    EndPrimitive();
}