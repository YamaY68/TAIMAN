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

// 床用：GBufferPS と同じ。ただし接線は頂点のものを使わず、画面上の変化から求める
// （床の mv1 は接線が 0 で入っていて、頂点の接線だと法線マップが効かないため）
static const float NORMAL_Y_SIGN = -1.0f;   // 法線マップの G の向き（光が逆なら 1）

GBufferOutput main(PS_INPUT PSInput)
{
    float4 texColor = diffuseMapTexture.Sample(diffuseMapSampler, PSInput.uv);
    if (texColor.a < 0.01f)
    {
        discard;
    }

    float3 N = normalize(PSInput.normal);
    if (g_options.x > 0.5f)
    {
        // 位置と UV の変化から、接線（U の向き）と従法線（V の向き）を作る
        float3 dp1 = ddx(PSInput.worldPos);
        float3 dp2 = ddy(PSInput.worldPos);
        float2 duv1 = ddx(PSInput.uv);
        float2 duv2 = ddy(PSInput.uv);
        float3 dp2perp = cross(dp2, N);
        float3 dp1perp = cross(N, dp1);
        float3 T = dp2perp * duv1.x + dp1perp * duv2.x;
        float3 B = dp2perp * duv1.y + dp1perp * duv2.y;
        float len2 = max(dot(T, T), dot(B, B));
        if (len2 > 1e-20f)
        {
            float inv = rsqrt(len2);
            float3 nm = normalMapTexture.Sample(normalMapSampler, PSInput.uv).xyz * 2.0f - 1.0f;
            nm.y *= NORMAL_Y_SIGN;
            N = normalize(T * inv * nm.x + B * inv * nm.y + N * nm.z);
        }
    }

    GBufferOutput output;
    output.color = float4(texColor.rgb * g_diffColor.rgb, 1.0f);
    output.emissive = float4(0.0f, 0.0f, 0.0f, 1.0f);
    output.normal = float4(N * (g_surfaceId.x + 1.0f), 1.0f);
    output.position = float4(PSInput.worldPos, 1.0f);
    return output;
}
