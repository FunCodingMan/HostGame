#pragma once

enum class WeaponReloadMode
{
    Full,
    Shell
};

struct WeaponConfig
{
    int pellets = 1;
    float damagePerPellet = 1.f;
    float spreadAngleDeg = 0.f;
    float fireInterval = 0.1f;
    int maxAmmo = 6;
    WeaponReloadMode reloadMode = WeaponReloadMode::Full;
    float fullReloadTime = 2.f;
    float shellReloadTime = 0.45f;
    float noiseRadius = 0.f;
    float recoilImpulse = 0.f;
    float recoilKickDeg = 0.f;
    float recoilRecovery = 0.f;
};
