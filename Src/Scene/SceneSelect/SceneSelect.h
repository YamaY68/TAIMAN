#pragma once
#include "../SceneBase.h"
#include"../../Common/GameSettings.h"
#include"../../Manager/Sky/SkyPreset.h"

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
    // 背景の空（選んでいる難易度の空。ゲームと同じプリセットの色）
    void DrawSky(void);
    // 月の下の富士山と、右下の湖（色は空に合わせる）
    void DrawScenery(const SkyShaderParams& sky, float sunX);

    int selectedIndex_ = (int)DIFFICULTY::NORMAL;   // 選んでいる難易度

    static constexpr int STAR_NUM = 80;
    SkyPreset skyFrom_ = {};        // 切り替え前の空
    float sunYFrom_ = 0.0f;         // 切り替え前の太陽（月）の高さ
    SKY_TYPE skyTo_ = SKY_TYPE::DUSK; // 切り替え先の空
    float skyBlend_ = 1.0f;         // 切り替えの進み（0～1）
    float time_ = 0.0f;             // 経過秒（星のまたたき用）
    float starX_[STAR_NUM] = {};    // 星の位置（画面に対する割合）
    float starY_[STAR_NUM] = {};
};
