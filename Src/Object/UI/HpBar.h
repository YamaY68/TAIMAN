#pragma once
#include<DxLib.h>

// HPバーを HpBarPS で描く（ボス・プレイヤー共通。1本ごとに1つ持つ）
// 減った分が遅れて縮む・被弾で白く光るため、毎フレーム Draw を呼ぶ（時間は Draw の中で進める）
// シェーダーが読めないときは、前と同じ DrawBox で描く
class HpBar
{
public:
	explicit HpBar(COLOR_F fill);
	~HpBar(void);

	// x, y, w, h：中身の位置と大きさ（枠はこの外側に BORDER ぶん描く）、rate：今のHP（0～1）
	void Draw(int x, int y, int w, int h, float rate);

private:
	static constexpr int BORDER = 1;				// 枠の太さ（ピクセル）
	static constexpr float BG_ALPHA = 0.45f;		// 背景の不透明度
	static constexpr float HOLD_SEC = 0.6f;			// 減ってから遅れて縮み始めるまで
	static constexpr float TRAIL_SPEED = 0.5f;		// 遅れて縮む速さ（バー全体を 1 として 1 秒あたり）
	static constexpr float FLASH_SEC = 0.2f;		// 白く光る長さ

	COLOR_F fill_;
	float rate_ = -1.0f;		// 前のフレームのHP（-1：まだ）
	float trail_ = 1.0f;		// 遅れて減る分の端
	float holdTimer_ = 0.0f;
	float flashTimer_ = 0.0f;

	// シェーダーは全部の HpBar で1つを使い回す（最後の1つが消えたら消す）
	static int ps_;
	static int cb_;
	static int users_;

	void DrawFallback(int x, int y, int w, int h, float rate) const;
};
