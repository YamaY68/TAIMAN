#pragma once

// 難易度
enum class DIFFICULTY
{
	EASY,
	NORMAL,
	HARD,
	MAX,
};

// ゲーム全体の設定（選ぶ画面はまだ無いので、変えるときは Difficulty() の初期値か SetDifficulty）
class GameSettings
{
public:
	static DIFFICULTY GetDifficulty(void) { return Difficulty(); }
	static void SetDifficulty(DIFFICULTY d) { Difficulty() = d; }

private:
	static DIFFICULTY& Difficulty(void)
	{
		static DIFFICULTY difficulty = DIFFICULTY::NORMAL;
		return difficulty;
	}
};
