#version 330 core

in vec2 uv;
out vec4 out_col;

uniform sampler2D color_tex;
uniform sampler2D ao_tex;
uniform int show_ao;

void main()
{
    float ao = texture(ao_tex, uv).r;
    if (show_ao == 1){
        out_col = vec4(vec3(ao), 1.0);
    }
    else{
        out_col = vec4(texture(color_tex, uv).rgb * ao, 1.0);
    }
}
