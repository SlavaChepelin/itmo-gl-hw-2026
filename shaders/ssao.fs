#version 330 core

// SSAO примерно по https://ogldev.org/www/tutorial46/tutorial46.html

in vec2 TexCoord;
in vec2 ViewRay;

out vec4 FragColor;

uniform sampler2D gDepthMap;
uniform mat4 gProj;
uniform mat4 gInvProj;
uniform vec2 gTexel;
uniform float gSampleRad;
uniform int gKernelSize;

const int MAX_KERNEL_SIZE = 64;
uniform vec3 gKernel[MAX_KERNEL_SIZE];

// [0, 1] -> позиция в view space
vec3 viewPosFromDepth(vec2 uv, float depth)
{
    // uv и depth сначала в NDC [-1..1]:
    // ndc.xy = uv * 2 - 1
    // ndc.z  = depth * 2 - 1
    vec4 ndc;
    ndc.x = uv.x * 2.0 - 1.0;
    ndc.y = uv.y * 2.0 - 1.0;
    ndc.z = depth * 2.0 - 1.0;
    ndc.w = 1.0;
    // умножаем на обратную проекцию: view = invProj * ndc
    vec4 view = gInvProj * ndc;

    return view.xyz / view.w;
}

vec3 normalFromDepth(vec2 uv, vec3 pos)
{
    // берем соседние пиксели справа и сверху
    vec2 uv_x = uv + vec2(gTexel.x, 0.0);
    vec2 uv_y = uv + vec2(0.0, gTexel.y);

    float depth_x = texture(gDepthMap, uv_x).x;
    float depth_y = texture(gDepthMap, uv_y).x;

    vec3 pos_x = viewPosFromDepth(uv_x, depth_x);
    vec3 pos_y = viewPosFromDepth(uv_y, depth_y);

    // два касательных вектора
    vec3 dx = pos_x - pos;
    vec3 dy = pos_y - pos;

    // нормаль = dx dy
    vec3 n = normalize(cross(dx, dy));

    // камера в (0,0,0), направление на точку = normalize(pos)
    // к камере смотрит -normalize(pos)
    if (dot(n, -normalize(pos)) < 0.0) {
        n = -n;
    }
    return n;
}

void main()
{
    float depth = texture(gDepthMap, TexCoord).x;

    // фон - без затенения, белый
    if (depth >= 0.999) {
        FragColor = vec4(1.0, 1.0, 1.0, 1.0);
        return;
    }

    // позиция текущего пикселя в view space
    vec3 pos = viewPosFromDepth(TexCoord, depth);
    vec3 normal = normalFromDepth(TexCoord, pos);

    // берем любой вектор != нормали
    vec3 rnd = normalize(vec3(0.5, 0.3, 0.0));
    // t = rnd - n * (rnd * n)
    vec3 t = normalize(rnd - normal * dot(rnd, normal));
    vec3 b = cross(normal, t);
    // матрица перехода из tangent space в view space
    mat3 TBN = mat3(t, b, normal);

    float ao = 0.0;
    int n = gKernelSize;
    if (n < 1) {
        n = 1;
    }
    if (n > MAX_KERNEL_SIZE) {
        n = MAX_KERNEL_SIZE;
    }

    // чТобы не затенять само себя
    float bias = 0.025;

    for (int i = 0; i < MAX_KERNEL_SIZE; i++) {
        if (i >= n) {
            break;
        }

        // samplePos = pos + TBN * kernel[i] * radius
        vec3 samplePos = pos + TBN * gKernel[i] * gSampleRad;

        vec4 offset = gProj * vec4(samplePos, 1.0);
        // перспектива
        offset.x = offset.x / offset.w;
        offset.y = offset.y / offset.w;
        offset.z = offset.z / offset.w;
        // [-1..1] -> uv [0..1]
        offset.x = offset.x * 0.5 + 0.5;
        offset.y = offset.y * 0.5 + 0.5;

        // если вылезли за экран — пропускаем
        if (offset.x < 0.0 || offset.x > 1.0 || offset.y < 0.0 || offset.y > 1.0) {
            continue;
        }

        float sampleDepth = texture(gDepthMap, offset.xy).x;

        // попали в небо/пустоту
        if (sampleDepth >= 0.999) {
            continue;
        }
        // реальная геометрия в этом uv
        vec3 sampleView = viewPosFromDepth(offset.xy, sampleDepth);

        // если точки слишком далеко по z - вклад меньше
        // w = smoothstep(0, 1, radius / |pos.z - sampleView.z|)
        float dz = abs(pos.z - sampleView.z);
        float rangeCheck = smoothstep(0.0, 1.0, gSampleRad / dz);

        // ближе к камере => z БОЛЬШЕ
        if (sampleView.z >= samplePos.z + bias) {
            ao = ao + rangeCheck;
        }
    }

    // AO = 1 - (число окклюзий / n)
    ao = 1.0 - ao / float(n);
    // усилим контраст
    ao = pow(clamp(ao, 0.0, 1.0), 1.5);
    FragColor = vec4(ao, ao, ao, 1.0);
}
