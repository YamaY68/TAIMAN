#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "SkyCommon.hlsli"

// 空：カメラから見た向きで色を決める（ドームの UV やテクスチャは使わない）
// 色・太陽（月）・星の量は SkyCommon.hlsli の cbMaterial（空の種類ごとに SkyEventHandler が書き込む）
// 雲は別のドーム（CloudPS）が半透明で重ねる

struct SkyOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
    float4 normal : SV_TARGET2;
    float4 position : SV_TARGET3;
};

#define BELOW (g_skyBelow.rgb)   // 地平線より下（もや）

float3 Band(float t, float t0, float t1, float3 c0, float3 c1)
{
    float k = saturate((t - t0) / (t1 - t0));
    return lerp(c0, c1, k * k * (3.0f - 2.0f * k));
}

// 高さ（0：地平線 1：天頂）ごとの色
float3 Gradient(float t)
{
    if (t < 0.06f) return Band(t, 0.00f, 0.06f, g_sky[0].rgb, g_sky[1].rgb);
    if (t < 0.18f) return Band(t, 0.06f, 0.18f, g_sky[1].rgb, g_sky[2].rgb);
    if (t < 0.40f) return Band(t, 0.18f, 0.40f, g_sky[2].rgb, g_sky[3].rgb);
    return Band(t, 0.40f, 1.00f, g_sky[3].rgb, g_sky[4].rgb);
}

// 星：空を平面に写してマス目に分け、ごく一部のマスに小さな点を置く（0～1）
float Stars(float3 dir)
{
    float2 p = dir.xz / (dir.y + 1.0f) * 220.0f;
    float2 cell = floor(p);
    float h = SkyHash(cell);
    if (h < 0.985f) return 0.0f;    // 1.5% のマスだけ
    float2 center = cell + 0.5f + (float2(SkyHash(cell + 7.1f), SkyHash(cell + 3.7f)) - 0.5f) * 0.6f;
    float bright = 0.4f + 0.6f * (h - 0.985f) / 0.015f;
    return saturate(1.0f - length(p - center) / 0.35f) * bright;
}

SkyOutput main(PS_INPUT PSInput)
{
    float3 dir = normalize(PSInput.worldPos - g_cameraPos.xyz);
    float e = dir.y;

    // 空の色
    float3 col = (e >= 0.0f) ? Gradient(saturate(e)) : lerp(g_sky[0].rgb, BELOW, saturate(-e / 0.15f));

    // 星（地平線の近くは薄く）
    float star = (STARS > 0.0f && e > 0.0f) ? Stars(dir) * STARS * saturate(e / 0.15f) : 0.0f;
    col += star;

    // 太陽（月）（雲のドームの薄い所から透けて見える）
    float ang = acos(clamp(dot(dir, SunDir()), -1.0f, 1.0f));
    float disk = pow(saturate(1.0f - ang / SUN_SIZE), 0.5f);
    col += SUN_GLOW * SunGlow(ang);
    col = lerp(col, SUN_DISK, disk);

    SkyOutput output;
    output.color = float4(col, 1.0f);
    output.emissive = float4(SUN_DISK * disk * 0.8f + star * 0.5f, 1.0f);   // 太陽（月）と星を少し光らせる（ブルーム）
    output.normal = float4(0.0f, 0.0f, 0.0f, 1.0f);           // 光を当てない
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}
