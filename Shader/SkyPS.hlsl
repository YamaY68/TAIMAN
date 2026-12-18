#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "SkyCommon.hlsli"

// 夕焼けの空：カメラから見た向きで色を決める（ドームの UV やテクスチャは使わない）
// 雲は別のドーム（CloudPS）が半透明で重ねる。太陽と雲の設定は SkyCommon.hlsli

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_diffColor; // 全体に掛ける色（明るさの調整用）
}

struct SkyOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
    float4 normal : SV_TARGET2;
    float4 position : SV_TARGET3;
};

// ---- 空の色 ----
static const float3 C0 = float3(1.00f, 0.55f, 0.32f);   // 地平線：オレンジ
static const float3 C1 = float3(0.98f, 0.42f, 0.42f);   // ピンク
static const float3 C2 = float3(0.80f, 0.30f, 0.52f);   // マゼンタ
static const float3 C3 = float3(0.45f, 0.22f, 0.50f);   // 紫
static const float3 C4 = float3(0.10f, 0.08f, 0.24f);   // 天頂：紺
static const float3 BELOW = float3(0.35f, 0.18f, 0.30f);       // 地平線より下（もや）

float3 Band(float t, float t0, float t1, float3 c0, float3 c1)
{
    float k = saturate((t - t0) / (t1 - t0));
    return lerp(c0, c1, k * k * (3.0f - 2.0f * k));
}

// 高さ（0：地平線 1：天頂）ごとの色
float3 Gradient(float t)
{
    if (t < 0.06f) return Band(t, 0.00f, 0.06f, C0, C1);
    if (t < 0.18f) return Band(t, 0.06f, 0.18f, C1, C2);
    if (t < 0.40f) return Band(t, 0.18f, 0.40f, C2, C3);
    return Band(t, 0.40f, 1.00f, C3, C4);
}

SkyOutput main(PS_INPUT PSInput)
{
    float3 dir = normalize(PSInput.worldPos - g_cameraPos.xyz);
    float e = dir.y;

    // 空の色
    float3 col = (e >= 0.0f) ? Gradient(saturate(e)) : lerp(C0, BELOW, saturate(-e / 0.15f));

    // 太陽（雲のドームの薄い所から透けて見える）
    float ang = acos(clamp(dot(dir, SunDir()), -1.0f, 1.0f));
    float disk = pow(saturate(1.0f - ang / SUN_SIZE), 0.5f);
    col += SUN_GLOW * SunGlow(ang);
    col = lerp(col, SUN_DISK, disk);

    SkyOutput output;
    output.color = float4(col * g_diffColor.rgb, 1.0f);
    output.emissive = float4(SUN_DISK * disk * 0.8f, 1.0f);   // 夕日だけ少し光らせる（ブルーム）
    output.normal = float4(0.0f, 0.0f, 0.0f, 1.0f);           // 光を当てない
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}
