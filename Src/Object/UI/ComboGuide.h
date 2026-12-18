#pragma once

// 左下に出すコンボ表（無双シリーズのような遷移図）
//   列1    列2    列3    列4    列5
//   弱1 → 弱2 → 弱3 → 弱4 → Finish
//   強1    強2    強3    強4  （強2～強4 へは1つ前の列の弱から斜めの矢印）
// 強1 は最初の一撃、強2～強4 は1つ前の列の弱から遷移する
// コントローラーがつながっていればボタン（X / A）、なければキー（J / H）で表示する
// ふだんは白、今出している攻撃は青
class ComboGuide
{
public:
	// stateName：プレイヤーの今のステート名（今出している攻撃を青くする）
	void Draw(const char* stateName);

private:
	// 1つのボタン（キー）を描く
	void DrawButton(float x, float y, bool isLight, bool isActive) const;
	// Finish（横長の札）を描く
	void DrawFinish(float x, float y, bool isActive) const;

	int checkTimer_ = 0;	// コントローラーを調べるまでのフレーム
	bool usePad_ = false;	// コントローラーがつながっているか
};
