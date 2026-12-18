#pragma once
#include "../SceneBase.h"
#include<vector>
#include<string>
#include<functional>

//ポーズ：現在のシーンの上に積む。下のシーンに応じてメニューが変わる
class ScenePause :
	public SceneBase
{
public:
	ScenePause(void);
	~ScenePause(void)override;

	SCENE_ID GetSceneID(void)const override { return SCENE_ID::PAUSE; }

protected:
	void SubLoad(void)override {}
	void SubInit(void)override;
	void SubUpdate(void)override;
	void SubDraw(void)override;
	void SubRelease(void)override {}

private:
	struct MenuItem
	{
		std::string label;
		std::function<void(void)> action;
	};

	static constexpr int MARGIN_SIZE = 150;		//枠の左右余白
	static constexpr int EXPAND_FRAMES = 30;	//開閉演出のフレーム数

	using Update_t = void(ScenePause::*)(void);
	using Draw_t = void(ScenePause::*)(void);
	Update_t update_ = nullptr;
	Draw_t draw_ = nullptr;

	int frame_ = 0;
	int selectedIndex_ = 0;
	std::vector<MenuItem> menuItems_;

	//YES/NO確認
	bool isYes_ = false;
	std::string yesNoTitle_;
	std::function<void(void)> execYesAction_;

	//タイトル用：終了確認のみ
	bool exitOnly_ = false;
	//決着後のリザルト表示（ゲームに戻る・Escで閉じるは無し、確認なし）
	bool isResult_ = false;

	void AppearUpdate(void);
	void NormalUpdate(void);
	void DisappearUpdate(void);
	void YesNoUpdate(void);
	//操作説明：決定かポーズで閉じてメニューへ戻る
	void ControlsUpdate(void);
	//何もしない（Pop・遷移の予約後に二重実行しないため）
	void WaitUpdate(void) {}

	void ExpandDraw(void);
	void NormalDraw(void);
	void YesNoDraw(void);
	//操作説明（キーボードとコントローラーの表）
	void ControlsDraw(void);

	void DrawFrame(float rate);
	void DrawMenu(void);

	//確認ダイアログを開く（初期選択はNO）
	void OpenYesNo(const std::string& title, std::function<void(void)> yesAction);
	//閉じる演出へ
	void Close(void);
};
