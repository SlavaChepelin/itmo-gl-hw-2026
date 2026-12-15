#version 330 core

in vec3 frag_norm;
in vec3 frag_pos;

uniform vec3 view_pos;

uniform vec3 dir_light_dir;
uniform vec3 dir_light_color;

uniform vec3 spot_pos;
uniform vec3 spot_dir;
uniform vec3 spot_color;
uniform float spot_inner;
uniform float spot_outer;

out vec4 out_col;

vec3 diffuse_specular(vec3 light_dir, vec3 light_color, vec3 normal, vec3 view_dir, vec3 frag_color)
{
    float diffuse_cosine = max(dot(normal, light_dir), 0.0);
    vec3 diffuse = 0.7 * diffuse_cosine * mix(frag_color, light_color, 0.5);

    vec3 reflect_dir = reflect(-light_dir, normal);
    float specular_factor = pow(max(dot(view_dir, reflect_dir), 0.0), 32.0);
    vec3 specular = 0.5 * specular_factor * light_color;

    return diffuse + specular;
}

void main()
{
    vec3 frag_color = vec3(1.0, 1.0, 1.0);
    vec3 view_dir = normalize(view_pos - frag_pos);

    vec3 normal = normalize(frag_norm);
    if (dot(normal, view_dir) < 0.0){
        normal = -normal;
    }

    vec3 result = 0.2 * frag_color;

    vec3 dir_L = normalize(-dir_light_dir);
    result += diffuse_specular(dir_L, dir_light_color, normal, view_dir, frag_color);

    vec3 spot_L = normalize(spot_pos - frag_pos);
    float theta = dot(spot_L, normalize(-spot_dir));
    float spot_intensity = clamp((theta - spot_outer) / (spot_inner - spot_outer), 0.0, 1.0);
    result += diffuse_specular(spot_L, spot_color, normal, view_dir, frag_color) * spot_intensity;

    out_col = vec4(result, 1.0);
}
