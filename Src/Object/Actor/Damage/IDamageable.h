#pragma once
#include "DamageInfo.h"

class IDamageable
{
public:
    virtual ~IDamageable(void) = default;
    virtual DamageResult TakeDamage(const DamageInfo& info) = 0;
};