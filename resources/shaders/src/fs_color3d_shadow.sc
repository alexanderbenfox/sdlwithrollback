$input v_color0, v_worldPos
#include <bgfx_shader.sh>

// light view projection matrix
uniform mat4 u_lightMtx;
SAMPLER2DSHADOW(s_shadowMap, 1);

void main()
{
    // transform fragment world position into light clip space
    vec4 lightSpacePos = mul(u_lightMtx, vec4(v_worldPos, 1.0));
    vec3 shadowCoord = lightSpacePos.xyz / lightSpacePos.w;

    // remap from [-1,1] to [0,1] for texture lookup
    shadowCoord.xy = shadowCoord.xy * 0.5 + 0.5;

    // compare depth: shadow2D return 0.0 (shadowed) or 1.0 (lit)
    float shadow = shadow2D(s_shadowMap, shadowCoord);

    // apply shadow (darken ambient-only in shadow, full lighting when lit)
    float lighting = 0.4 + 0.6 * shadow;
    gl_FragColor = vec4(v_color0.rgb * lighting, v_color0.a);
}