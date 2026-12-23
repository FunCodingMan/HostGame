#include "Entities/Security/Security.hpp"
#include "Core/Config.hpp"
#include "Core/Utils/StringUtils/StringUtils.hpp"
#include <cmath>

using namespace Config;
using namespace StringUtils;

static WeaponConfig MakeSecurityWeaponConfig()
{
    WeaponConfig config;
    config.pellets = Config::SECURITY_PELLETS;
    config.damagePerPellet = Config::SECURITY_SHOT_DAMAGE;
    config.spreadAngleDeg = Config::SECURITY_SPREAD_ANGLE_DEG;
    config.fireInterval = Config::SECURITY_FIRE_INTERVAL;
    config.maxAmmo = Config::SECURITY_AMMO;
    config.reloadMode = WeaponReloadMode::Shell;
    config.shellReloadTime = Config::SECURITY_SHELL_RELOAD_TIME;
    config.noiseRadius = Config::SECURITY_GUNSHOT_HEARING_RADIUS;
    return config;
}

Security::Security(sf::Vector2f position)
    : ArmedHost(Config::SECURITY_MAX_HEALTH,
                position,
                Config::SECURITY_DECAY_TIME,
                MakeSecurityWeaponConfig())
{
    m_accel     = Config::SECURITY_ACCEL;
    m_friction  = Config::SECURITY_FRICTION;
    m_jumpForce = Config::SECURITY_JUMP_FORCE;
    m_gravity   = Config::SECURITY_GRAVITY;
    m_maxSpeed  = Config::SECURITY_RUN_SPEED;

    InitGraphics();

    InitHitboxFromCenter(Config::SECURITY_HITBOX_LEFT,
                         Config::SECURITY_HITBOX_RIGHT,
                         Config::SECURITY_HITBOX_TOP,
                         Config::SECURITY_HITBOX_BOTTOM,
                         position);

    m_sprite.setPosition(position);
    m_postPosition = position;

    m_properties.SetSfString("name", ToSfStringFromUtf8("Охранник"));
    m_properties.SetInt("access_level", 0);

    InitWeaponGraphics("../assets/animations/shotgun.png",
                       Config::SECURITY_WEAPON_FRAME_W,
                       Config::SECURITY_WEAPON_FRAME_H,
                       Config::SECURITY_WEAPON_SCALE,
                       Config::SECURITY_WEAPON_GRIP_X,
                       Config::SECURITY_WEAPON_SHOULDER_X,
                       Config::SECURITY_WEAPON_SHOULDER_Y,
                       2,
                       Config::SECURITY_WEAPON_SHOOT_FRAME_TIME);

    m_stateManager.SetState(EntityState::Idle);
}

void Security::InitGraphics()
{
    InitSprite("../assets/animations/security.png",
               Config::SECURITY_FRAME_W,
               Config::SECURITY_FRAME_H,
               Config::SECURITY_SCALE);

    m_anim.Setup(m_texture,
                 Config::SECURITY_FRAME_W,
                 Config::SECURITY_FRAME_H);

    m_anim.AddClip("idle", 10, Config::SECURITY_IDLE_FRAME_TIME);
    m_anim.AddClip("walk", 5, Config::SECURITY_WALK_FRAME_TIME);
    m_anim.AddClip("attack", 6, Config::SECURITY_SHOOT_FRAME_TIME, 2, 0, true);
    m_anim.AddClip("reload", 4, 0.15f, 3, 0, true);
    m_anim.AddClip("dead", 6, Config::SECURITY_DEATH_FRAME_TIME, 4, 0, false);
}

void Security::UpdateIdleBehavior(const GameContext& ctx)
{
    if (!m_isOnGround || IsReloading())
    {
        m_velocity.x = 0.f;

        sf::Vector2f forward = GetEyePosition();
        forward.x += static_cast<float>(m_lookDir) * 100.f;
        UpdateWeaponAim(forward);
        return;
    }

    float dx = m_postPosition.x - m_hitbox.getPosition().x;

    if (std::abs(dx) > Config::SECURITY_POST_STOP_DISTANCE)
    {
        int dir = dx > 0.f ? 1 : -1;

        if (!IsPathBlocked(ctx, dir))
        {
            SetLookDir(dir);
            m_velocity.x = static_cast<float>(dir) * Config::SECURITY_POST_RETURN_SPEED;
            m_idleScanTimer = Config::SECURITY_IDLE_SCAN_INTERVAL;

            sf::Vector2f forward = GetEyePosition();
            forward.x += static_cast<float>(dir) * 100.f;
            UpdateWeaponAim(forward);
            return;
        }
    }

    m_velocity.x = 0.f;

    m_idleScanTimer -= ctx.dt;
    if (m_idleScanTimer <= 0.f)
    {
        SetLookDir(-m_lookDir);
        m_idleScanTimer = Config::SECURITY_IDLE_SCAN_INTERVAL;
    }

    sf::Vector2f forward = GetEyePosition();
    forward.x += static_cast<float>(m_lookDir) * 100.f;
    UpdateWeaponAim(forward);
}

void Security::UpdateCombatMovement(const GameContext& ctx, const sf::Vector2f& targetPos)
{
    if (!m_isOnGround)
    {
        m_velocity.x = 0.f;
        return;
    }

    const sf::Vector2f position = m_hitbox.getPosition();
    const float dx = targetPos.x - position.x;
    const float distance = std::hypot(dx, targetPos.y - position.y);

    if (distance <= GetPreferredCombatRange() || std::abs(dx) <= 4.f)
    {
        m_velocity.x = 0.f;
        return;
    }

    const int dir = dx > 0.f ? 1 : -1;
    if (IsPathBlocked(ctx, dir))
    {
        m_velocity.x = 0.f;
        return;
    }

    m_velocity.x = static_cast<float>(dir) * GetChaseSpeed();
}
