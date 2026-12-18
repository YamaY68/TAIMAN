#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

// HPバー（HpBar が枠ごと1枚の四角で描く。uv は枠の外側で 0～1）
// ・背景は半透明
// ・減った分は少し遅れて縮む（g_trail）
// ・中身は単色に、時々流れる光の筋
// ・被弾の瞬間に白く光る（g_flash）

cbuffer cbHpBar : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_fill;      // 中身の色（rgb）、w：背景の不透明度
    float g_rate;       // 今のHP（0～1）
    float g_trail;      // 遅れて減る分の端（0～1。g_rate 以上）
    float g_flash;      // 白く光る強さ（0～1）
    float g_time;       // 経過秒（光を流す）
    float2 g_size;      // 枠の外側の大きさ（ピクセル）
    float g_border;     // 枠の太さ（ピクセル）
    float g_pad;
}

static const float3 FRAME = float3(0.06f, 0.06f, 0.06f);   // 枠の色
static const float3 BACK = float3(0.04f, 0.04f, 0.05f);    // 背景の色
static const float SHINE_PERIOD = 2.5f;                    // 光が流れる間隔（秒）

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float2 px = PSInput.uv * g_size;
    float2 inner = g_size - g_border * 2.0f;
    float2 p = (px - g_border) / inner;     // 中身の中での位置（0～1）

    // 枠
    if (p.x < 0.0f || p.x > 1.0f || p.y < 0.0f || p.y > 1.0f)
    {
        return float4(FRAME, 0.85f);
    }

    // 背景（半透明）
    float3 col = BACK;
    float alpha = g_fill.w;

    // 遅れて減る分（明るいオレンジ寄りの色で残す）
    if (p.x < g_trail)
    {
        col = lerp(g_fill.rgb, float3(1.0f, 0.9f, 0.7f), 0.6f);
        alpha = 0.9f;
    }

    // 今のHP
    if (p.x < g_rate)
    {
        col = g_fill.rgb;

        // 斜めの光の筋が左から右へ流れる
        float t = frac(g_time / SHINE_PERIOD) * 1.6f - 0.3f;
        float d = p.x - t - (p.y - 0.5f) * 0.08f;
        col += exp(-d * d / 0.0015f) * 0.5f;

        // 中身の右端を少し明るく
        float edge = saturate(1.0f - (g_rate - p.x) * g_size.x / 3.0f);
        col += edge * 0.3f;
        alpha = 1.0f;
    }

    // 被弾の瞬間に白く光る（背景以外）
    if (p.x < g_trail)
    {
        col = lerp(col, float3(1.0f, 1.0f, 1.0f), g_flash);
    }

    return float4(saturate(col), alpha);
}
