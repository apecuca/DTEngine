#version 330 core

layout (location = 0) in vec2 aPos;
layout (location = 1) in vec2 aTexCoord;
layout (location = 2) in vec4 aColor;

out vec2 TexCoord;
out vec4 VertexColor;

// Window pixels (top-left origin, Y down) to clip space
uniform mat3 projection;

void main()
{
   vec3 pos = projection * vec3(aPos, 1.0f);
   gl_Position = vec4(pos.xy, 0.0f, 1.0f);
   TexCoord = aTexCoord;
   VertexColor = aColor;
}
