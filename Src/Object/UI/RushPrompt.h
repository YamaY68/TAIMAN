#pragma once
#include<DxLib.h>

// ラッシュ中にプレイヤーの横へ出す弱攻撃ボタン（連打を促す）
// ・押すたびにポンと大きくなり、一瞬青くなって、白い輪が広がる
// ・押していない間はゆっくり拡大縮小して「連打!」と出す
// ・ボタンを囲む輪のゲージで、時間切れまでの残りを見せる
class RushPrompt
{
public:
	// playerPos：プレイヤーの足元（ワールド座標）、remainRate：時間切れまでの残り（0～1）
	void Draw(const VECTOR& playerPos, float remainRate);
	// ラッシュでないときに呼ぶ（次のラッシュを最初の状態から始める）
	void Reset(void);

private:
	static constexpr int RING_NUM = 4;		// 同時に広がる輪の数

	int frame_ = 0;						// 拡大縮小用
	int popFrame_ = 1000;				// 押してからのフレーム
	int ringAge_[RING_NUM] = { 1000, 1000, 1000, 1000 };	// 広がる輪の経過フレーム
	int nextRing_ = 0;
};
