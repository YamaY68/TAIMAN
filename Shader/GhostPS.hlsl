#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "Instance.hlsli"

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_color;  // rgb：残像の色、a：光る強さ（ブルーム）
}

// 出力先：0番は色、1番は光る量（半透明は2枚とも必ず出す）
struct FxOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
};

// 残像：縁ほど濃い半透明（アルファで重ねる）
// g_instance.z：不透明度（消えていく）
FxOutput main(PS_INPUT PSInput)
{
    float3 N = normalize(PSInput.normal);
    float3 V = normalize(g_cameraPos.xyz - PSInput.worldPos);
    float rim = pow(1.0f - saturate(abs(dot(N, V))), 2.0f);   // 縁ほど 1
    float alpha = (0.5f + rim * 0.5f) * g_instance.z;
    if (alpha < 0.01f)
    {
        discard;
    }

    FxOutput output;
    output.color = float4(g_color.rgb, alpha);
    output.emissive = float4(g_color.rgb * g_color.a, alpha);  // a は色と同じにする（README 3-2）
    return output;
}
