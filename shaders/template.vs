#version 330 core

layout(location = 0) in vec3 norm;
layout(location = 1) in vec3 pos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 trs;
uniform float morph;
// 0 = модель
// 1 = сфера

out vec3 frag_norm;
out vec3 frag_pos;

vec3 cubeToSphere(vec3 p)
{
    float x2 = p.x * p.x;
    float y2 = p.y * p.y;
    float z2 = p.z * p.z;

    vec3 s;
    s.x = p.x * sqrt(max(1.0 - y2 / 2.0 - z2 / 2.0 + y2 * z2 / 3.0, 0.0));
    s.y = p.y * sqrt(max(1.0 - x2 / 2.0 - z2 / 2.0 + x2 * z2 / 3.0, 0.0));
    s.z = p.z * sqrt(max(1.0 - x2 / 2.0 - y2 / 2.0 + x2 * y2 / 3.0, 0.0));
    return s;
}

void main()
{
    vec3 localPos = vec3(trs * vec4(pos, 1.0));
    vec3 localNorm = mat3(transpose(inverse(trs))) * norm;

    vec3 spherePos = cubeToSphere(localPos);
    vec3 morphedPos = mix(localPos, spherePos, morph);
    vec3 morphedNorm = normalize(mix(normalize(localNorm), normalize(spherePos), morph));

    frag_pos = vec3(model * vec4(morphedPos, 1.0));
    frag_norm = mat3(transpose(inverse(model))) * morphedNorm;

    gl_Position = projection * view * model * vec4(morphedPos, 1.0);
}
