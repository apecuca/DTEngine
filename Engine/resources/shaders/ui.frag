#version 330 core

out vec4 FragColor;

in vec2 TexCoord;
in vec4 VertexColor;

// Solid fills sample a 1x1 white texture, so one shader covers fills and images
uniform sampler2D tex;

// 1 for text: tex is a font's signed distance field (Font, red channel),
// with the glyph outline at 0.5, inside above it
uniform bool sdf;

void main()
{
   if (sdf) {
      float distance = texture(tex, TexCoord).r;

      // Antialiasing ramp of about one screen pixel at any scale: fwidth is
      // how much the distance changes from one pixel to the next
      float ramp = max(fwidth(distance) * 0.75, 1e-4);
      float coverage = smoothstep(0.5 - ramp, 0.5 + ramp, distance);

      FragColor = vec4(VertexColor.rgb, VertexColor.a * coverage);
   } else {
      FragColor = texture(tex, TexCoord) * VertexColor;
   }
}
