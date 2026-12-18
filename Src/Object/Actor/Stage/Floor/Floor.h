#pragma once
#include "../../ActorBase.h"
class Floor :
    public ActorBase
{
public :
    Floor(void);
    ~Floor(void)override;

    void SubLoad(void)override;
    void SubInit(void)override;

    void SubDraw(void)override;
    void SubRelease(void)override;
    void InitCollider(void)override;
private:
    static constexpr float SCALE_XZ = 2.8f;     // â°ÇÃägëÂÅiè∞ÇÃîºåa 1400ÅBà‚ê’ÇÕ Tools/Blender/gen_ruins.py ÇÃ FLOOR_R Ç∆çáÇÌÇπÇÈÅj
protected:
    MATERIAL GetMaterialType(void) const override { return MATERIAL::STAGE; }
};

