#pragma once
#include <DxLib.h>
#include <cstdint>
using EntityID = uint32_t;

struct DamageInfo
{
    int      damage = 0;
    EntityID attackerId = 0xffffffff;      // 攻撃した人
    VECTOR   hitDir = { 0.0f, 0.0f, 0.0f }; // 攻撃の向き（吹き飛ばし用）
    float    postureDamage = 0.0f;          // 体幹を削る量（0なら受け手の既定値）
    bool     opensPostureWindow = false;    // 体幹が削れる窓を開く契機か
    bool     isBreakAttack = false;         // ブレイク攻撃か
};

enum class DamageResult { HIT, PARRIED, GUARDED, IGNORED };