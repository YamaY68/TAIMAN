// 空と雲で共通のもの（SkyPS と CloudPS がインクルードする。先に Frame.hlsli をインクルードしておく）
#ifndef SKY_COMMON_HLSLI
#define SKY_COMMON_HLSLI

// ---- 太陽（月にするなら色・大きさ・光の強さを替える） ----
static const float SUN_ELEV = 0.10f;                       // 高さ（ラジアン。0 で地平線）
static const float SUN_SIZE = 0.025f;                      // 円の大きさ（ラジアン）
static const float3 SUN_DISK = float3(1.2f, 1.1f, 0.9f);   // 円の色
static const float3 SUN_GLOW = float3(1.0f, 0.65f, 0.35f); // 周りの光の色
static const float SUN_GLOW_POWER = 1.0f;                  // 周りの光の強さ

// ---- 雲 ----
static const float CLOUD = 1.0f;                           // 雲の量（0 でなし）
static const float CLOUD_SCALE = 1.6f;                     // 雲の細かさ
static const float CLOUD_ALPHA = 0.9f;                     // 一番濃い所の不透明度
static const float SILVER = 2.5f;                          // 太陽側の薄い縁が光る強さ
static const float3 CLOUD_DARK = float3(0.28f, 0.14f, 0.30f);  // 太陽と反対側の雲
static const float3 CLOUD_LIT = float3(1.0f, 0.62f, 0.50f);    // 太陽側の雲

// 太陽の向き（方位は平行光源の向き、高さは SUN_ELEV）
float3 SunDir(void)
{
    float3 h = normalize(float3(-g_lightDir.x, 0.0f, -g_lightDir.z) + float3(0.0f, 0.0f, 1e-5f));
    return normalize(h * cos(SUN_ELEV) + float3(0.0f, sin(SUN_ELEV), 0.0f));
}

// 太陽の周りの光（ang：太陽からの角度）
float SunGlow(float ang)
{
    return (exp(-ang / 0.35f) * 0.55f + exp(-ang / 0.08f) * 0.8f) * SUN_GLOW_POWER;
}

float SkyHash(float2 p)
{
    p = frac(p * float2(123.34f, 456.21f));
    p += dot(p, p + 45.32f);
    return frac(p.x * p.y);
}

float SkyNoise(float2 p)
{
    float2 i = floor(p);
    float2 f = frac(p);
    f = f * f * (3.0f - 2.0f * f);
    float a = SkyHash(i);
    float b = SkyHash(i + float2(1.0f, 0.0f));
    float c = SkyHash(i + float2(0.0f, 1.0f));
    float d = SkyHash(i + float2(1.0f, 1.0f));
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

float SkyFbm(float2 p)
{
    float s = 0.0f;
    float a = 0.5f;
    [unroll]
    for (int i = 0; i < 5; i++)
    {
        s += a * SkyNoise(p);
        p = p * 2.03f + float2(17.1f, 9.2f);
        a *= 0.5f;
    }
    return s / 0.96875f;
}

#endif
