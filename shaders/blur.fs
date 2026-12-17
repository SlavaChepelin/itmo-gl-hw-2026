#version 330 core

in vec2 uv;
out vec4 out_col;

uniform sampler2D ssao_tex;
uniform vec2 texel;
uniform int radius;

void main()
{
    float sum = 0.0;
    int r = max(radius, 0);
    int cnt = 0;
    for (int x = -r; x <= r; x++){
        for (int y = -r; y <= r; y++){
            sum += texture(ssao_tex, uv + vec2(x, y) * texel).r;
            cnt++;
        }
    }
    float a = sum / float(max(cnt, 1));
    out_col = vec4(vec3(a), 1.0);
}
