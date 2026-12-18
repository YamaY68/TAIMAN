// 空と雲で共通のもの（SkyPS と CloudPS がインクルードする。先に Frame.hlsli をインクルードしておく）
#ifndef SKY_COMMON_HLSLI
#define SKY_COMMON_HLSLI

// ---- 空・太陽・雲の値（SkyEventHandler が空の種類ごとに書き込む。C++ の SkyShaderParams と同じ並び） ----
cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_sky[5];      // 空の色：0 地平線 → 4 天頂
    float4 g_skyBelow;    // 地平線より下
    float4 g_sunDisk;     // 太陽（月）の円の色、w：大きさ
    float4 g_sunGlow;     // 周りの光の色、w：強さ
    float4 g_cloudDark;   // 太陽と反対側の雲、w：縁が光る強さ
    float4 g_cloudLit;    // 太陽側の雲、w：不透明度
    float4 g_skyMisc;     // x：太陽（月）の高さ、y：星の量、z：雲の量
}

#define SUN_ELEV        (g_skyMisc.x)        // 高さ（ラジアン。0 で地平線）
#define SUN_SIZE        (g_sunDisk.w)        // 円の大きさ（ラジアン）
#define SUN_DISK        (g_sunDisk.rgb)      // 円の色
#define SUN_GLOW        (g_sunGlow.rgb)      // 周りの光の色
#define SUN_GLOW_POWER  (g_sunGlow.w)        // 周りの光の強さ
#define STARS           (g_skyMisc.y)        // 星の量（0 でなし）
#define CLOUD           (g_skyMisc.z)        // 雲の量（0 でなし）
#define CLOUD_ALPHA     (g_cloudLit.w)       // 一番濃い所の不透明度
#define SILVER          (g_cloudDark.w)      // 太陽側の薄い縁が光る強さ
#define CLOUD_DARK      (g_cloudDark.rgb)    // 太陽と反対側の雲
#define CLOUD_LIT       (g_cloudLit.rgb)     // 太陽側の雲

static const float CLOUD_SCALE = 1.6f;      // 雲の細かさ（空の種類で変えない）

// 太陽（月）の向き（方位は平行光源の向き、高さは SUN_ELEV）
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
