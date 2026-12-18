#pragma once
#include<ShaderKit/ShaderKit.h>
#include"SkyType.h"

// SkyPS / CloudPS の cbMaterial と同じ並び（SkyCommon.hlsli。float4 × 11）
struct SkyShaderParams
{
	sk::Float4 sky[5];		// 空の色（rgb）：0 地平線 → 4 天頂
	sk::Float4 below;		// 地平線より下（rgb）
	sk::Float4 sunDisk;		// 太陽（月）の円の色（rgb）、w：円の大きさ（ラジアン）
	sk::Float4 sunGlow;		// 周りの光の色（rgb）、w：光の強さ
	sk::Float4 cloudDark;	// 太陽と反対側の雲（rgb）、w：縁が光る強さ
	sk::Float4 cloudLit;	// 太陽側の雲（rgb）、w：雲の不透明度
	sk::Float4 misc;		// x：太陽（月）の高さ（ラジアン）、y：星の量、z：雲の量、w：未使用
};

// 空1種類ぶんの設定（シェーダーの値と、霧・光の色）
struct SkyPreset
{
	SkyShaderParams shader;
	sk::Float3 fog;			// 霧の色
	sk::Float3 light;		// 平行光源の色（向きは変えない）
	sk::Float3 ambient;		// 環境光
	// フォグの濃さ（色は fog）
	float fogStart;			// 距離：かかり始める距離
	float fogEnd;			// 距離：一番濃くなる距離
	float fogMax;			// 距離：一番濃い時の割合（0～1）
	float fogHeightTop;		// 高さ：これより下でかかる（ワールドの y）
	float fogHeightAmount;	// 高さ：一番濃い時の割合（0～1）
	float miasmaPerSec;		// 床から湧くもやの量（1秒に出す数。0 で出さない）
};

// 種類ごとの設定
const SkyPreset& GetSkyPreset(SKY_TYPE type);

// a → b を t（0～1）で混ぜる
SkyPreset LerpSkyPreset(const SkyPreset& a, const SkyPreset& b, float t);
