#pragma once
#include "../../ActorBase.h"

// 雲のドーム：空のドーム（SkyDome）より少し小さく、雲だけを半透明で描く（MATERIAL::CLOUD）
// 雲は向きから計算するので、ドームのモデルは回さず、回す角度を Submit で CloudPS に渡す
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
    static constexpr float ROT_SPEED = 0.01f;      // 回る速さ（度／フレーム。空のドームと同じ）
    float rot_ = 0.0f;                             // 今の角度（ラジアン）
};
