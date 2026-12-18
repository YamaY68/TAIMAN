#include "SoundManager.h"
#include<DxLib.h>
#include<string>
#include<fstream>
#include"../../Application.h"

int SoundManager::se_[(int)SE::MAX] = {};
int SoundManager::seLastMs_[(int)SE::MAX] = {};
int SoundManager::bgm_[(int)BGM::MAX] = {};
BGM SoundManager::currentBgm_ = BGM::NONE;

namespace
{
	// ===== 調整用 =====
	// ファイル名（拡張子なし）と音量（0～255）。並びは SE と同じ順
	struct SeDef { const char* name; int volume; };
	const SeDef SE_TABLE[(int)SE::MAX] =
	{
		{ "UI_Cursor",    200 },	// UI_CURSOR
		{ "UI_Decide",    200 },	// UI_DECIDE
		{ "UI_Cancel",    200 },	// UI_CANCEL
		{ "UI_Pause",     200 },	// UI_PAUSE
		{ "Attack",       200 },	// SWING_LIGHT（前からあるファイル）
		{ "SwingHeavy",   200 },	// SWING_HEAVY
		{ "SlashWave",    180 },	// SLASH_WAVE
		{ "Finish",       220 },	// FINISH
		{ "HitLight",     200 },	// HIT_LIGHT
		{ "HitHeavy",     220 },	// HIT_HEAVY
		{ "Evade",        180 },	// EVADE
		{ "JustEvade",    220 },	// JUST_EVADE（前からあるファイル）
		{ "Parry",        230 },	// PARRY（前からあるファイル）
		{ "Guard",        200 },	// GUARD
		{ "SlowStart",    200 },	// SLOW_START
		{ "SlowEnd",      180 },	// SLOW_END
		{ "RushHit",      190 },	// RUSH_HIT
		{ "BreakCharge",  220 },	// BREAK_CHARGE
		{ "BreakImpact",  240 },	// BREAK_IMPACT
		{ "PlayerDamage", 210 },	// PLAYER_DAMAGE
		{ "PlayerDeath",  220 },	// PLAYER_DEATH
		{ "BossSwing",    200 },	// BOSS_SWING
		{ "BossJumpLand", 230 },	// BOSS_JUMP_LAND
		{ "BossClawWave", 200 },	// BOSS_CLAW_WAVE
		{ "BossBreak",    230 },	// BOSS_BREAK
		{ "BossPhase2",   230 },	// BOSS_PHASE2
	};

	// ファイル名・音量・ループするか。並びは BGM と同じ順
	struct BgmDef { const char* name; int volume; bool loop; };
	const BgmDef BGM_TABLE[(int)BGM::MAX] =
	{
		{ "BGM_Title",     160, true  },	// TITLE
		{ "BGM_Select",    160, true  },	// SELECT
		{ "BGM_Battle",    160, true  },	// BATTLE
		{ "BGM_Battle2",   160, true  },	// BATTLE2
		{ "Jingle_Clear",  200, false },	// JINGLE_CLEAR
		{ "Jingle_Failed", 200, false },	// JINGLE_FAILED
	};

	constexpr int SAME_SE_INTERVAL_MS = 30;	// 同じ効果音を重ねない間隔（ミリ秒。2フレーム分くらい）
	const char* EXTS[] = { ".wav", ".ogg", ".mp3" };	// 探す順

	// Data/Sound/名前.拡張子 を探す（無ければ空）
	std::string FindFile(const char* name)
	{
		for (const char* ext : EXTS)
		{
			const std::string path = Application::PATH_SOUND + name + ext;
			if (std::ifstream(path).good()) return path;
		}
		return "";
	}

	// 読み込んで音量を設定（無ければ -1）。stream：BGM はファイルから少しずつ読む
	int LoadOne(const char* name, int volume, bool stream)
	{
		const std::string path = FindFile(name);
		if (path.empty()) return -1;
		if (stream) SetCreateSoundDataType(DX_SOUNDDATATYPE_FILE);
		const int h = LoadSoundMem(path.c_str());
		SetCreateSoundDataType(DX_SOUNDDATATYPE_MEMNOPRESS);
		if (h != -1) ChangeVolumeSoundMem(volume, h);
		return h;
	}
}

void SoundManager::Load(void)
{
	for (int i = 0; i < (int)SE::MAX; i++)
	{
		se_[i] = LoadOne(SE_TABLE[i].name, SE_TABLE[i].volume, false);
		seLastMs_[i] = -SAME_SE_INTERVAL_MS;
	}
	for (int i = 0; i < (int)BGM::MAX; i++)
	{
		bgm_[i] = LoadOne(BGM_TABLE[i].name, BGM_TABLE[i].volume, true);
	}
	currentBgm_ = BGM::NONE;
}

void SoundManager::Release(void)
{
	StopBGM();
	for (int& h : se_)  { if (h != -1) DeleteSoundMem(h); h = -1; }
	for (int& h : bgm_) { if (h != -1) DeleteSoundMem(h); h = -1; }
}

void SoundManager::PlaySE(SE se)
{
	const int i = (int)se;
	if (i < 0 || i >= (int)SE::MAX || se_[i] == -1) return;
	const int now = GetNowCount();
	if (now - seLastMs_[i] < SAME_SE_INTERVAL_MS) return;	// 同じ音を重ねない
	seLastMs_[i] = now;
	PlaySoundMem(se_[i], DX_PLAYTYPE_BACK, TRUE);
}

void SoundManager::PlayBGM(BGM bgm)
{
	const int i = (int)bgm;
	if (i < 0 || i >= (int)BGM::MAX) return;
	// 同じ曲が流れていればそのまま
	if (bgm == currentBgm_ && bgm_[i] != -1 && CheckSoundMem(bgm_[i]) == 1) return;
	StopBGM();
	if (bgm_[i] == -1) return;	// ファイルが無い曲は流さない（無音）
	PlaySoundMem(bgm_[i], BGM_TABLE[i].loop ? DX_PLAYTYPE_LOOP : DX_PLAYTYPE_BACK, TRUE);
	currentBgm_ = bgm;
}

void SoundManager::StopBGM(void)
{
	if (currentBgm_ != BGM::NONE && bgm_[(int)currentBgm_] != -1)
	{
		StopSoundMem(bgm_[(int)currentBgm_]);
	}
	currentBgm_ = BGM::NONE;
}

bool SoundManager::HasBGM(BGM bgm)
{
	const int i = (int)bgm;
	return i >= 0 && i < (int)BGM::MAX && bgm_[i] != -1;
}
