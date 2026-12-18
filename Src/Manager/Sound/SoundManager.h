#pragma once

// 効果音の種類（増やすときは、ここに1つと、SoundManager.cpp の SE_TABLE に1行）
enum class SE
{
	// ---- UI ----
	UI_CURSOR,		// 選択肢を動かす
	UI_DECIDE,		// 決定
	UI_CANCEL,		// 戻る・NO
	UI_PAUSE,		// ポーズを開く
	// ---- プレイヤー ----
	SWING_LIGHT,	// 弱攻撃の振り
	SWING_HEAVY,	// 強攻撃の振り
	SLASH_WAVE,		// 飛ぶ斬撃が出る
	FINISH,			// フィニッシュ攻撃
	HIT_LIGHT,		// 敵に当たる（弱）
	HIT_HEAVY,		// 敵に当たる（強）
	EVADE,			// 回避
	JUST_EVADE,		// ジャスト回避
	PARRY,			// パリィ成功
	GUARD,			// ガードで防ぐ（プレイヤー・ボスどちらも）
	SLOW_START,		// スローの開始
	SLOW_END,		// スローの終了
	RUSH_HIT,		// ラッシュの1発ごと
	BREAK_CHARGE,	// ブレイク攻撃の溜め
	BREAK_IMPACT,	// ブレイク攻撃が当たった瞬間
	PLAYER_DAMAGE,	// 被弾
	PLAYER_DEATH,	// 死亡
	// ---- ボス ----
	BOSS_SWING,		// 攻撃の振り
	BOSS_JUMP_LAND,	// ジャンプ攻撃の着地
	BOSS_CLAW_WAVE,	// 赤黒い斬撃が出る
	BOSS_BREAK,		// ブレイクした瞬間
	BOSS_PHASE2,	// 第2段階に入った瞬間
	MAX,
};

// BGM・ジングルの種類（増やすときは、ここに1つと、SoundManager.cpp の BGM_TABLE に1行）
enum class BGM
{
	TITLE,			// タイトル
	SELECT,			// 難易度選択
	BATTLE,			// ボス戦
	BATTLE2,		// ボス戦（第2段階）
	JINGLE_CLEAR,	// 勝利
	JINGLE_FAILED,	// 敗北
	MAX,
	NONE = MAX,
};

// 音の読み込みと再生
// ・Data/Sound/ に、表の名前のファイル（.wav / .ogg / .mp3 のどれか）を入れるだけで鳴る
// ・ファイルが無い音は鳴らさない（エラーにもならない）
class SoundManager
{
public:
	// 全部読み込む（DxLib_Init の後）／全部消す（DxLib_End の前）
	static void Load(void);
	static void Release(void);

	// 効果音を鳴らす（同じ音は SAME_SE_INTERVAL_MS 以内に重ねない）
	static void PlaySE(SE se);

	// BGM を流す（同じ曲が流れていればそのまま。違う曲なら今の曲を止めてから）
	static void PlayBGM(BGM bgm);
	static void StopBGM(void);
	// その BGM のファイルがあるか
	static bool HasBGM(BGM bgm);

private:
	static int se_[(int)SE::MAX];
	static int seLastMs_[(int)SE::MAX];	// 最後に鳴らした時刻（重ね鳴らし防止）
	static int bgm_[(int)BGM::MAX];
	static BGM currentBgm_;
};
