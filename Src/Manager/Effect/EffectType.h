#pragma once

// エフェクトの種類（増やすときは、ここに1つと、EffectManager.cpp の表に1行）
// ※AttackParam などから使うので、ここには種類だけを置く（ShaderKit を読み込まない）
enum class EFFECT
{
	HIT,		// 攻撃が当たった時の閃光（弱）
	HIT_HEAVY,	// 攻撃が当たった時の閃光（強）
	HIT_BREAK,	// 攻撃が当たった時の閃光（ブレイク）
	HIT_DAMAGE,	// プレイヤーが被弾した時の閃光（赤）
	PARRY,		// パリィが成功した時の閃光（青白）
	GUARD,		// ガードで防いだ時の火花
	SLASH,		// 斬撃（弱）
	SLASH_HEAVY,// 斬撃（強・フィニッシュ）
	SLASH_WAVE,	// 飛ぶ斬撃（攻撃そのものに付いていく）
	MIASMA,		// 床から湧くもや（赤黒い。周りに出し続ける）
	SHOCKWAVE,	// 衝撃波（後ろを歪ませるだけで、見た目には描かない）
	SLASH_BREAK,// 斬撃（ブレイク攻撃。青白い）
	CHARGE_MOTE,// 溜めで剣に集まる粒（青白い）
	MAX,
	NONE = MAX,	// 出さない
};
