#pragma once
#include "../../ActorBase.h"

// ステージの縁を囲む遺跡（崩れた石壁・柱・アーチ）。見た目だけで当たり判定は無い
// 外に出さないのは StageBoundary。モデルは Tools/Blender/gen_ruins.py で作る
class Ruins :
    public ActorBase
{
public:
    Ruins(void);
    ~Ruins() = default;

    void SubLoad(void) override;
    void SubInit(void) override;
    void SubUpdate(void) override;
    void SubDraw(void) override;
    void SubRelease(void) override;
protected:
    MATERIAL GetMaterialType(void) const override { return MATERIAL::STAGE; }
};
