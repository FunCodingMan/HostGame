#include "Entities/Military/Military.hpp"
#include "Core/Config.hpp"
#include "Core/Utils/StringUtils/StringUtils.hpp"
#include <cmath>
#include <fstream>

using namespace Config;
using namespace StringUtils;

static WeaponConfig MakeMilitaryWeaponConfig()
{
    WeaponConfig config;
    config.pellets = 1;
    config.damagePerPellet = Config::MILITARY_SHOT_DAMAGE;
    config.spreadAngleDeg = 0.f;
    config.fireInterval = Config::MILITARY_FIRE_INTERVAL;
    config.maxAmmo = Config::MILITARY_AMMO;
    config.reloadMode = WeaponReloadMode::Full;
    config.fullReloadTime = Config::MILITARY_RELOAD_TIME;
    config.noiseRadius = Config::MILITARY_GUNSHOT_HEARING_RADIUS;
    return config;
}

Military::Military(sf::Vector2f position)
    : ArmedHost(Config::MILITARY_MAX_HEALTH,
                position,
                Config::MILITARY_DECAY_TIME,
                MakeMilitaryWeaponConfig())
{
    m_accel     = Config::MILITARY_ACCEL;
    m_friction  = Config::MILITARY_FRICTION;
    m_jumpForce = Config::MILITARY_JUMP_FORCE;
    m_gravity   = Config::MILITARY_GRAVITY;
    m_maxSpeed  = Config::MILITARY_RUN_SPEED;

    InitGraphics();

    InitHitboxFromCenter(Config::MILITARY_HITBOX_LEFT,
                         Config::MILITARY_HITBOX_RIGHT,
                         Config::MILITARY_HITBOX_TOP,
                         Config::MILITARY_HITBOX_BOTTOM,
                         position);

    m_sprite.setPosition(position);

    m_properties.SetSfString("name", ToSfStringFromUtf8("Военный"));
    m_properties.SetInt("access_level", 0);

    InitWeaponGraphics("../assets/animations/gun.png",
                       Config::MILITARY_WEAPON_FRAME_W,
                       Config::MILITARY_WEAPON_FRAME_H,
                       Config::MILITARY_WEAPON_SCALE,
                       Config::MILITARY_WEAPON_GRIP_X,
                       Config::MILITARY_WEAPON_SHOULDER_X,
                       Config::MILITARY_WEAPON_SHOULDER_Y,
                       2,
                       Config::MILITARY_WEAPON_SHOOT_FRAME_TIME);

    m_stateManager.SetState(EntityState::Idle);
}

void Military::InitGraphics()
{
    bool hasTexture = std::ifstream("../assets/animations/military.png").good();

    if (hasTexture)
    {
        hasTexture = InitSprite("../assets/animations/military.png",
                                Config::MILITARY_FRAME_W,
                                Config::MILITARY_FRAME_H,
                                Config::MILITARY_SCALE);
    }

    if (!hasTexture)
    {
        InitSprite("../assets/animations/scientist.png",
                   Config::SCIENTIST_FRAME_W,
                   Config::SCIENTIST_FRAME_H,
                   Config::MILITARY_SCALE);
        m_sprite.setColor(sf::Color(170, 220, 170));
    }

    m_anim.Setup(m_texture,
                 Config::MILITARY_FRAME_W,
                 Config::MILITARY_FRAME_H);

    m_anim.AddClip("idle", 8, Config::MILITARY_IDLE_FRAME_TIME);
    m_anim.AddClip("walk", 5, Config::MILITARY_WALK_FRAME_TIME);
    m_anim.AddClip("attack", 2, Config::MILITARY_SHOOT_FRAME_TIME, 2, 0, true);
    m_anim.AddClip("reload", 2, 0.15f, 3, 0, true);
    m_anim.AddClip("dead", 6, Config::MILITARY_DEATH_FRAME_TIME, 4, 0, false);
}

void Military::UpdateIdleBehavior(const GameContext& ctx)
{
    if (IsReloading())
    {
        m_velocity.x = 0.f;
    }
    else
    {
        UpdatePatrol(ctx);
    }

    sf::Vector2f forward = GetEyePosition();
    forward.x += static_cast<float>(m_lookDir) * 100.f;
    UpdateWeaponAim(forward);
}

void Military::UpdateCombatMovement(const GameContext& ctx, const sf::Vector2f& targetPos)
{
    if (!m_isOnGround)
    {
        m_velocity.x = 0.f;
        return;
    }

    const sf::Vector2f position = m_hitbox.getPosition();
    const float dx = targetPos.x - position.x;
    const float distance = std::hypot(dx, targetPos.y - position.y);

    int dir = 0;

    if (distance < GetBackoffRange() && std::abs(dx) > 4.f)
    {
        dir = dx >= 0.f ? -1 : 1;
    }
    else if (distance > GetPreferredCombatRange() && std::abs(dx) > 4.f)
    {
        dir = dx >= 0.f ? 1 : -1;
    }

    if (dir == 0 || IsPathBlocked(ctx, dir))
    {
        m_velocity.x = 0.f;
        return;
    }

    m_velocity.x = static_cast<float>(dir) * GetChaseSpeed();
}

void Military::UpdatePatrol(const GameContext& ctx)
{
    if (!m_isOnGround)
    {
        m_velocity.x = 0.f;
        return;
    }

    int dir = m_patrolDir > 0.f ? 1 : -1;
    if (IsPathBlocked(ctx, dir))
    {
        m_patrolDir = -m_patrolDir;
    }

    m_velocity.x = m_patrolDir * Config::MILITARY_PATROL_SPEED;
    SetLookDir(m_patrolDir > 0.f ? 1 : -1);
}
