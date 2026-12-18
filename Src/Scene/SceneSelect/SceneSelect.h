#pragma once
#include "../SceneBase.h"
#include"../../Common/GameSettings.h"

// セレクト画面：難易度を選ぶ（上下で選んで、決定でゲームへ）
class SceneSelect :
    public SceneBase
{
public:
    SceneSelect(void);
    ~SceneSelect(void);

    void SubLoad(void) override;
    void SubInit(void) override;
    void SubUpdate(void) override;
    void SubDraw(void) override;
    void SubRelease(void) override;

    SCENE_ID GetSceneID(void)const override { return SCENE_ID::SELECT; }

private:
    int selectedIndex_ = (int)DIFFICULTY::NORMAL;   // 選んでいる難易度
};
