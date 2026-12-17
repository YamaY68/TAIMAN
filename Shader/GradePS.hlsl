#include "Common/Pixel/PixelShader2DHeader.hlsli"
#include "SlotConfig.h"

// 画面全体の色味：色を掛けて、周りを暗くする
cbuffer cbGrade : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_tint;      // rgb：掛ける色、a：強さ（0：変えない 1：全部掛ける）
    float4 g_vignette;  // x：周りの暗さ（0～1）、y：暗くなり始める距離（中心から角までを 1）、z：暗くなりきるまでの幅、w：予備
}

float4 main(PS_INPUT PSInput) : SV_TARGET0
{
    float4 color = tex.Sample(texSampler, PSInput.uv);
    color.rgb = lerp(color.rgb, color.rgb * g_tint.rgb, g_tint.a);

    float dist = length(PSInput.uv - 0.5f) / 0.7071f;
    float v = smoothstep(g_vignette.y, g_vignette.y + g_vignette.z, dist);
    color.rgb *= 1.0f - v * g_vignette.x;
    return float4(color.rgb, 1.0f);
}
