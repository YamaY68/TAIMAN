#pragma once
#include <DxLib.h>
#include <cstdint>
using EntityID = uint32_t;

struct DamageInfo
{
    int      damage = 0;
    EntityID attackerId = 0xffffffff;      // 攻撃した人
    VECTOR   hitDir = { 0.0f, 0.0f, 0.0f }; // 攻撃の向き（吹き飛ばし用）
};

enum class DamageResult { HIT, PARRIED, IGNORED };