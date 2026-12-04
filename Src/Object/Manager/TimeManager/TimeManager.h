#pragma once

class TimeManager
{
public:
	TimeManager(void);
	~TimeManager(void);
	void Update(void);

	void StartBulletTime(float duration, float scale = 0.5f)
	{
		bulletTimer_ = duration;
		bulletTimeScale_ = scale;
		isBulletTime_ = true;
	}

	//バレットタイムの残り時間を延長（バレットタイム中のみ有効、フレーム）
	void ExtendBulletTime(float duration)
	{
		if (isBulletTime_) bulletTimer_ = duration;
	}

	//バレットタイムを即時終了
	void EndBulletTime(void)
	{
		bulletTimer_ = 0.0f;
		bulletTimeScale_ = 1.0f;
		isBulletTime_ = false;
	}

	bool IsBulletTime(void)const { return isBulletTime_; }
	//バレットタイムの残りフレーム
	float GetBulletTimer(void)const { return bulletTimer_; }

	float GetTimeScale(void);

private:

	float globalTimeScale_;
	float bulletTimer_;
	float bulletTimeScale_;
	bool isBulletTime_;
};

