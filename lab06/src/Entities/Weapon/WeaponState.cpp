#include "Entities/Weapon/WeaponState.hpp"

WeaponState::WeaponState(const WeaponConfig& config)
    : m_config(config),
      m_ammo(config.maxAmmo)
{
}

bool WeaponState::CanFire() const
{
    if (m_ammo <= 0 || m_fireTimer > 0.f)
    {
        return false;
    }

    if (!m_isReloading)
    {
        return true;
    }

    return m_config.reloadMode == WeaponReloadMode::Shell;
}

bool WeaponState::ConsumeShot()
{
    if (!CanFire())
    {
        return false;
    }

    if (m_isReloading)
    {
        m_isReloading = false;
        m_reloadTimer = 0.f;
    }

    --m_ammo;
    m_fireTimer = m_config.fireInterval;
    return true;
}

void WeaponState::Update(float dt)
{
    if (m_fireTimer > 0.f)
    {
        m_fireTimer -= dt;
        if (m_fireTimer < 0.f)
        {
            m_fireTimer = 0.f;
        }
    }

    if (!m_isReloading)
    {
        return;
    }

    m_reloadTimer -= dt;
    if (m_reloadTimer > 0.f)
    {
        return;
    }

    CompleteReload();
}

bool WeaponState::StartReload()
{
    if (m_isReloading || m_ammo >= m_config.maxAmmo)
    {
        return false;
    }

    m_isReloading = true;
    m_reloadTimer = m_config.reloadMode == WeaponReloadMode::Full
                        ? m_config.fullReloadTime
                        : m_config.shellReloadTime;
    return true;
}

void WeaponState::CompleteReload()
{
    if (m_config.reloadMode == WeaponReloadMode::Full)
    {
        m_ammo = m_config.maxAmmo;
        m_isReloading = false;
        return;
    }

    ++m_ammo;
    if (m_ammo >= m_config.maxAmmo)
    {
        m_ammo = m_config.maxAmmo;
        m_isReloading = false;
        return;
    }

    m_reloadTimer = m_config.shellReloadTime;
}
