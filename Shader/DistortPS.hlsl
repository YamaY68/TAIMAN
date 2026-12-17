#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

// 後ろを歪ませる（陽炎）。マスクが白い所だけ、後ろの絵をずらして読む
Texture2D g_distortMask : register(t5);	// 歪ませる強さ（r）。EffectManager が描く

cbuffer cbDistort : register(SK_B(SK_CB_MATERIAL))
{
    float g_strength;   // 一番強い所のずらし量（画面の幅に対する割合）
    float g_time;       // 経過フレーム（揺らぎを動かす）
    float g_waveScale;  // 揺らぎの細かさ
    float g_pad;        // 16バイトにそろえるため
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float mask = g_distortMask.Sample(texSampler, PSInput.uv).r;
    float2 wave = float2(sin(PSInput.uv.y * g_waveScale + g_time * 0.3f),
                         cos(PSInput.uv.x * g_waveScale + g_time * 0.25f));
    float2 uv = PSInput.uv + wave * mask * g_strength;
    float4 color = tex.Sample(texSampler, uv);
    return float4(color.rgb, 1.0f);
}
