$input a_position, a_normal, a_color0
$output v_color0, v_worldPos, v_normal

#include <bgfx_shader.sh>

void main()
{
    gl_Position = mul(u_modelViewProj, vec4(a_position, 1.0));

    // pass world position to fragment shader for shadow
    v_worldPos = mul(u_model[0], vec4(a_position, 1.0)).xyz;

    v_color0 = vec4(a_color0.rgb, a_color0.a);

    vec3 normal = normalize(mul(u_model[0], vec4(a_normal, 0.0)).xyz);
    v_normal = normal;
}
