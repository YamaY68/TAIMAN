#include "SkVertexToPixel.hlsli"
#define PS_INPUT SkVertexToPixel
#define BUMPMAP 1   // 共通ヘッダーで法線マップ（t1）を宣言させる
#include "Common/Pixel/PixelShader3DHeader.hlsli"
#include "Frame.hlsli"
#include "NormalMap.hlsli"
#include "Surface.hlsli"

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

// 一時的：床の法線マップが効かない原因の確認用（MATERIAL::STAGE だけこれに替える）
// 赤：接線が 0（法線マップ用の形式として届いていない）
// 黄：法線マップを使う設定がオフ（g_options.x）
// それ以外：法線マップの色そのもの（水色と紫のタイル模様なら正常。黒や一色ならテクスチャが t1 に来ていない）
GBufferOutput main(PS_INPUT PSInput)
{
    float3 dbg;
    if (dot(PSInput.tangent, PSInput.tangent) < 0.0001f)
    {
        dbg = float3(1.0f, 0.0f, 0.0f);
    }
    else if (g_options.x < 0.5f)
    {
        dbg = float3(1.0f, 1.0f, 0.0f);
    }
    else
    {
        dbg = normalMapTexture.Sample(normalMapSampler, PSInput.uv).rgb;
    }

    GBufferOutput output;
    output.color = float4(dbg, 1.0f);
    output.emissive = float4(dbg * 0.5f, 1.0f);   // 霧に負けないように光らせる
    output.normal = float4(normalize(PSInput.normal) * (g_surfaceId.x + 1.0f), 1.0f);
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}
