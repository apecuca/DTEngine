#version 330 core

out vec4 FragColor;

in vec2 TexCoord;
in vec4 VertexColor;

// Solid fills sample a 1x1 white texture, so one shader covers fills and images
uniform sampler2D tex;

void main()
{
   FragColor = texture(tex, TexCoord) * VertexColor;
}
