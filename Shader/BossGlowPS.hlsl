#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#define BUMPMAP 1   // 共通ヘッダーで法線マップ（t1）を宣言させる
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "NormalMap.hlsli"
#include "Surface.hlsli"

// 刃の所だけ白いマスク（MaterialManager が BladeMask.png を付ける。Tools/Blender/gen_blade_mask.py で作る）
Texture2D g_glowMask : register(t6);

cbuffer cbMaterial : register(SK_B(SK_CB_MATERIAL))
{
    float4 g_diffColor; // テクスチャに掛ける色
}

// 出力先：0番は色、1番は光る量、2番は法線、3番は位置
struct GBufferOutput
{
    float4 color : SV_TARGET0;
    float4 emissive : SV_TARGET1;
    float4 normal : SV_TARGET2;
    float4 position : SV_TARGET3;
};

// ボス：GBufferPS と同じで、マスクの白い所（刃）だけ g_instance.rgb で光らせる（Submit ごとに渡す。0 なら光らない）
// 光っている間は刃を黒くし、赤い筋だけを光らせて赤黒く見せる
static const float BLADE_DARK = 0.15f;   // 光り切った時の刃の色の明るさ（1：そのまま、0：真っ黒）
GBufferOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }
    float3 N = GetWorldNormal(PSInput);

    GBufferOutput output;
    float mask = g_glowMask.Sample(diffuseMapSampler, PSInput.uv).r;
    float glow = saturate(max(g_instance.r, max(g_instance.g, g_instance.b)));   // 光り始めたら暗くする（0：普段のまま）
    float3 base = texColor.rgb * g_diffColor.rgb;
    output.color = float4(lerp(base, base * BLADE_DARK, mask * glow), 1.0f);
    float red = saturate((texColor.r - max(texColor.g, texColor.b)) * 2.5f - 1.0f);   // 特に赤い所（刃の約14%）だけ光る
    output.emissive = float4(g_instance.rgb * mask * red, 1.0f);
    output.normal = float4(N * (g_surfaceId.x + 1.0f), 1.0f);
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}
