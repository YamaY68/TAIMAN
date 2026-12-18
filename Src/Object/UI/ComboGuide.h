#pragma once

// 左下に出すコンボ表（無双シリーズのような遷移図）
//   列1    列2    列3    列4    列5
//   弱1 → 弱2 → 弱3 → 弱4 → Finish
//   強1    強2    強3    強4  （強2～強4 へは1つ前の列の弱から斜めの矢印）
// 強1 は最初の一撃、強2～強4 は1つ前の列の弱から遷移する
// コントローラーがつながっていればボタン（X / A）、なければキー（J / H）で表示する
// ふだんは白、このコンボで一度出した攻撃は、コンボが終わるまで青
class ComboGuide
{
public:
	~ComboGuide(void);

	// stateName：プレイヤーの今のステート名
	// inCombo：コンボが続いているか（攻撃中か、次の入力の受付中）。false になったら青を消す
	void Draw(const char* stateName, bool inCombo);

private:
	// 1つのボタン（キー）を描く
	void DrawButton(float x, float y, bool isLight, bool isActive) const;
	// Finish（横長の札）を描く
	void DrawFinish(float x, float y, bool isActive) const;

	// ボタンの文字を真ん中に描く（ふちなしの字。GameFont の筆文字＋黒いふちだとつぶれるため）
	void DrawLabel(float x, float y, const char* text, unsigned int color) const;

	mutable int font_ = -1;	// ボタンの文字のフォント（最初に描くときに作る）
	int checkTimer_ = 0;	// コントローラーを調べるまでのフレーム
	bool usePad_ = false;	// コントローラーがつながっているか
	unsigned int visited_ = 0;	// このコンボで出した攻撃（ビット。弱 0～3、強 4～7、Finish 8）
	int lastActive_ = -1;		// 前のフレームの攻撃
};
