#version 330 core

out vec4 FragColor;

in vec2 TexCoord;

uniform sampler2D tex;

// Must match UISystem's SOLID_ALPHA_THRESHOLD: the CPU hit-test and this
// stamp read the same texel with the same rule, so they agree pixel by pixel
const float SOLID_ALPHA_THRESHOLD = 0.5;

// Stamps the opaque pixels of a GUI sprite on the solid FBO. Only the
// texture's alpha counts, not the tint's: an invisible sprite (tint alpha 0)
// still catches the mouse in its shape. The texel is read unfiltered, exactly
// like the CPU alpha mask. Transparent pixels are discarded instead of
// writing 0, so they never erase what is under them
void main()
{
    ivec2 size = textureSize(tex, 0);
    ivec2 texel = clamp(ivec2(TexCoord * vec2(size)), ivec2(0), size - ivec2(1));

    if (texelFetch(tex, texel, 0).a <= SOLID_ALPHA_THRESHOLD)
        discard;

    FragColor = vec4(1.0, 0.0, 0.0, 1.0);
}
