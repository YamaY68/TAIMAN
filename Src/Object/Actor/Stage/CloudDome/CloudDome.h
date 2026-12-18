#pragma once
#include "../../ActorBase.h"

// 雲のドーム：空のドーム（SkyDome）より少し小さく、雲だけを半透明で描く（MATERIAL::CLOUD）
// 雲は向きから計算するので、ドームは回さず、風でずらす量を Submit で CloudPS に渡す
class CloudDome :
    public ActorBase
{
public:
    CloudDome(void);
    ~CloudDome() = default;

    void SubLoad(void) override;
    void SubInit(void) override;
    void SubUpdate(void) override;
    void SubDraw(void) override;
    void SubRelease(void) override;
    void Draw3D(void) override;
protected:
    MATERIAL GetMaterialType(void) const override { return MATERIAL::CLOUD; }
private:
    static constexpr float SCALE = 28.0f;          // 大きさ（空のドームは 30）
    static constexpr float WIND_X = 0.0006f;       // 雲が流れる速さ（1フレームあたり。雲の模様の単位）
    static constexpr float WIND_Z = 0.0002f;
    float windX_ = 0.0f;
    float windZ_ = 0.0f;
};
