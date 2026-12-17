#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Instance.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_color; // rgb：色、a：光る強さ（ブルーム）
}

// 出力先：0番は色、1番は光る量（半透明は2枚とも必ず出す）
struct FxOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
};

// エフェクト用（半透明の段階で描く。光は当てない）
// g_instance：xy UVのずらし、z 不透明度、w 予備
FxOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv + g_instance.xy);
    float alpha = texColor.a * g_instance.z;
    if (alpha < 0.01f)
    {
        discard;
    }

    float3 color = texColor.rgb * g_color.rgb;

    FxOutput output;
    output.color = float4(color, alpha);
    output.emissive = float4(color * g_color.a, alpha);  // a は色と同じにする（README 3-2）
    return output;
}
