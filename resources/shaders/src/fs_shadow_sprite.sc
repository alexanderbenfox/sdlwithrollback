$input v_texcoord0

#include <bgfx_shader.sh>

SAMPLER2D(s_spriteTex, 0);

// Alpha-tested depth: transparent texels write no depth, so the sprite's silhouette casts the shadow (not its rectangle)
void main()
{
    vec4 texColor = texture2D(s_spriteTex, v_texcoord0);
    if (texColor.a < 0.5)
        discard;

    gl_FragColor = vec4(0.0, 0.0, 0.0, 1.0);
}
