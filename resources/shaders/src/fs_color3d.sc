$input v_color0, v_worldPos, v_normal

#include <bgfx_shader.sh>

uniform mat4 u_lightMtx;
uniform vec4 u_lightDir;
uniform vec4 u_shadowParams;
SAMPLER2DSHADOW(s_shadowMap, 1);

void main()
{
    // project world pos into light's clip space
    vec4 shadowCoord = mul(u_lightMtx, vec4(v_worldPos, 1.0));

    // apply bias
    // later do this: slope-scaled bias, bias = max(k × (1 − N·L), minBias). Surfaces hit by light at a grazing angle need more bias, because one shadow-map texel covers a longer stretch of them.
    shadowCoord.z -= u_shadowParams.x;

    // Shadow comparison: returns 0.0 (in shadow) or 1.0 (lit)
    float shadow = shadow2D(s_shadowMap, shadowCoord.xyz);

    // calculate N dot L
    vec3 lightDir = normalize(u_lightDir.xyz);
    vec3 normal = normalize(v_normal.xyz);
    float ndotl = max(dot(normal, lightDir), 0.0);

    float lighting = 0.4 + 0.6 * ndotl * shadow;
    gl_FragColor = vec4( v_color0.rgb * lighting, v_color0.a);

    // Blend: full color when lit, dimmed when shadowed
    //float shadowFactor = 0.4 + 0.6 * shadow;
    //gl_FragColor = vec4(v_color0.rgb * shadowFactor, v_color0.a);
    //gl_FragColor = vec4(shadowCoord.xy, 0.0, 1.0);
}
