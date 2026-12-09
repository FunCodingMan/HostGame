#pragma once
#include "Entities/Weapon/WeaponConfig.hpp"

class WeaponState
{
public:
    explicit WeaponState(const WeaponConfig& config);

    const WeaponConfig& GetConfig() const { return m_config; }

    int  GetAmmo()    const { return m_ammo; }
    int  GetMaxAmmo() const { return m_config.maxAmmo; }
    bool IsReloading() const { return m_isReloading; }
    bool CanFire() const;

    bool ConsumeShot();

    void Update(float dt);
    bool StartReload();

    void  SetFireCooldown(float cooldown) { m_fireTimer = cooldown; }
    float GetFireCooldown() const { return m_fireTimer; }

private:
    void CompleteReload();

    WeaponConfig m_config;
    int   m_ammo = 0;
    float m_fireTimer = 0.f;
    float m_reloadTimer = 0.f;
    bool  m_isReloading = false;
};
