#shader vertex
#version 330 core

layout(location = 0) in vec3 a_Position;
layout(location = 1) in vec3 a_Normal;

out vec3 v_Normal;

uniform mat4 u_MVP;
uniform mat4 u_Model;

void main()
{
    // Model only has translation + axis-aligned scale, so this keeps the normal axis-aligned
    v_Normal = mat3(u_Model) * a_Normal;
    gl_Position = u_MVP * vec4(a_Position, 1.0);
}

#shader fragment
#version 330 core

in vec3 v_Normal;
out vec4 color;

uniform vec4 u_Color;
uniform vec4 u_LightDir; // xyz = direction the light travels

void main()
{
    vec3 n = normalize(v_Normal);
    float diffuse = max(dot(n, normalize(-u_LightDir.xyz)), 0.0);
    float light = 0.35 + 0.65 * diffuse; // ambient + diffuse
    color = vec4(u_Color.rgb * light, u_Color.a);
}
