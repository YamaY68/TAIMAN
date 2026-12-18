#pragma once
#include "../SceneBase.h"
class SceneTitle :
    public SceneBase
{
public:
    SceneTitle(void);
    ~SceneTitle(void);

    void SubLoad(void)override;
    void SubInit(void)override;
    void SubUpdate(void)override;
    void SubDraw(void)override;
    void SubRelease(void)override;
    SCENE_ID GetSceneID(void)const override { return SCENE_ID::TITLE; }
private:
    enum class STATE
    {
        INTRO,      // モザイクから登場中
        WAIT,       // SPACE 待ち
        DISSOLVE,   // 崩れて消えている途中
    };

    // シェーダーで描く（使えないときは画像をそのまま描く）
    void DrawWithShader(void);
    void DrawPlain(void);

    int titleImage_;    // タイトル画像
    int ps_;            // TitlePS
    int cb_;            // TitlePS の定数バッファ

    STATE state_;
    float time_;        // 経過秒（脈打ち・点滅用）
    float intro_;       // 登場の進み（0～1）
    float dissolve_;    // 崩れる進み（0～1）
    float glitchWait_;  // 次のグリッチまでの秒
    float glitchLeft_;  // 今のグリッチの残り秒
    float glitchSeed_;  // グリッチの乱数の種
};
