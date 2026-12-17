#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Instance.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_color;  // rgb：色、a：光る強さ（ブルーム）
    float4 g_option; // x：1 なら明るさを不透明度にする（黒い背景のテクスチャを半透明で描く時）、yzw：予備
}

// g_instance.w：色（0 なら変えない。0xRRGGBB + 1 を float で渡す。EffectType.h の FxTint）
float3 Tint(float w)
{
    if (w < 0.5f)
    {
        return float3(1.0f, 1.0f, 1.0f);
    }
    uint p = (uint)(w + 0.5f) - 1u;
    return float3((p >> 16) & 255u, (p >> 8) & 255u, p & 255u) / 255.0f;
}

// 出力先：0番は色、1番は光る量（半透明は2枚とも必ず出す）
struct FxOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
};

// エフェクト用（半透明の段階で描く。光は当てない）
// g_instance：xy UVのずらし、z 不透明度、w 色（Tint）
FxOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv + g_instance.xy);
    float alpha = texColor.a * g_instance.z;
    if (g_option.x > 0.5f)
    {
        // 明るい所ほど不透明（中心が確実に不透明になるように 1.5 倍）
        float brightness = max(texColor.r, max(texColor.g, texColor.b));
        alpha *= saturate(brightness * 1.5f);
    }
    if (alpha < 0.01f)
    {
        discard;
    }

    float3 color = texColor.rgb * g_color.rgb * Tint(g_instance.w);

    FxOutput output;
    output.color = float4(color, alpha);
    output.emissive = float4(color * g_color.a, alpha);  // a は色と同じにする（README 3-2）
    return output;
}
