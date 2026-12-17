#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

// 画面全体の彩度を落として暗くする（ジャスト回避など）
cbuffer cbGrade : register(SK_B(SK_CB_MATERIAL))
{
    float g_desat;   // 彩度を落とす量（0：そのまま、1：白黒）
    float g_darken;  // 暗くする量（0：そのまま、1：真っ黒）
    float g_amount;  // かかり具合（入り・戻りで 0～1）
    float g_flash;   // 白く光らせる量（0：そのまま、1：真っ白）
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float3 color = tex.Sample(texSampler, PSInput.uv).rgb;
    float luma = dot(color, float3(0.299f, 0.587f, 0.114f));
    color = lerp(color, luma.xxx, g_desat * g_amount);
    color *= 1.0f - g_darken * g_amount;
    color = lerp(color, float3(1.0f, 1.0f, 1.0f), g_flash);
    return float4(color, 1.0f);
}
