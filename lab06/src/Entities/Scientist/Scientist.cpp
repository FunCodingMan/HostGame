#include "Entities/Scientist/Scientist.hpp"
#include "Core/AI/AiNavigation.hpp"
#include "Core/AI/NoiseEvent.hpp"
#include "Core/Config.hpp"
#include "Core/Map/Map.hpp"
#include "Core/Utils/RandomUtils/RandomUtils.hpp"
#include "Core/Utils/StringUtils/StringUtils.hpp"
#include <algorithm>
#include <cmath>

using namespace Config;
using namespace StringUtils;

namespace
{
    constexpr float kArrivalDistance = 8.f;
}

Scientist::Scientist(sf::Vector2f position)
    : Host(Config::SCIENTIST_MAX_HEALTH, position, Config::SCIENTIST_DECAY_TIME)
{
    m_accel     = Config::SCIENTIST_ACCEL;
    m_friction  = Config::SCIENTIST_FRICTION;
    m_jumpForce = Config::SCIENTIST_JUMP_FORCE;
    m_gravity   = Config::SCIENTIST_GRAVITY;
    m_maxSpeed  = Config::SCIENTIST_MAX_SPEED;
    m_stepSoundInterval = Config::HOST_STEP_SOUND_INTERVAL;

    InitSprite("../assets/animations/scientist.png",
        Config::SCIENTIST_FRAME_W,
        Config::SCIENTIST_FRAME_H,
        Config::SCIENTIST_SCALE);

    InitHitboxFromCenter(Config::SCIENTIST_HITBOX_LEFT,
                        Config::SCIENTIST_HITBOX_RIGHT,
                        Config::SCIENTIST_HITBOX_TOP,
                        Config::SCIENTIST_HITBOX_BOTTOM,
                        position);

    m_sprite.setPosition(position);

    m_anim.Setup(m_texture,
                 Config::SCIENTIST_FRAME_W,
                 Config::SCIENTIST_FRAME_H);

    m_anim.AddClip("idle", 3, Config::SCIENTIST_IDLE_FRAME_TIME);
    m_anim.AddClip("walk", 3, Config::SCIENTIST_WALK_FRAME_TIME);

    m_properties.SetSfString("name", ToSfStringFromUtf8("Учёный"));
    m_properties.SetInt("access_level", 1);

    m_idleTimer = RandomUtils::Float(Config::SCIENTIST_IDLE_TIME_MIN, Config::SCIENTIST_IDLE_TIME_MAX);

    m_stateManager.SetState(EntityState::Idle);
}

void Scientist::UpdateAI(const GameContext& ctx)
{
    UpdateVertical(ctx, false);
    UpdateThreatDetection(ctx);

    switch (m_aiState)
    {
        case ScientistState::Flee:
            UpdateFlee(ctx);
            break;
        case ScientistState::Hide:
        case ScientistState::Cower:
            UpdateHidden(ctx);
            break;
        default:
            UpdatePatrol(ctx);
            break;
    }
}

void Scientist::OnDamagedFrom(const sf::Vector2f& sourcePosition)
{
    if (IsDead() || IsPlayerControlled())
    {
        return;
    }

    PanicFrom(sourcePosition);
}

void Scientist::OnPossessed()
{
    Host::OnPossessed();
    m_aiState = ScientistState::Patrol;
    m_hasHideSpot = false;
    m_isWalking = false;
    m_walkTimer = 0.f;
    m_calmTimer = 0.f;
    m_recheckTimer = 0.f;
    m_threatPos = sf::Vector2f(0.f, 0.f);
    m_hideSpot = sf::Vector2f(0.f, 0.f);
    m_pathThreatPos = sf::Vector2f(0.f, 0.f);
    m_knownHostileHost = nullptr;
}

void Scientist::OnEjected()
{
    Host::OnEjected();

    if (IsDead() || IsPlayerControlled())
    {
        return;
    }

    PanicFrom(GetPosition());
}

void Scientist::PanicFrom(const sf::Vector2f& threatPosition, Host* hostileHost)
{
    if (IsDead() || IsPlayerControlled())
    {
        return;
    }

    if (hostileHost != nullptr && hostileHost != this)
    {
        m_knownHostileHost = hostileHost;
    }

    const bool hadPath = m_aiState == ScientistState::Flee && m_hasHideSpot;
    float moved = 0.f;
    if (hadPath)
    {
        moved = std::hypot(threatPosition.x - m_pathThreatPos.x,
                           threatPosition.y - m_pathThreatPos.y);
    }

    m_threatPos = threatPosition;
    m_calmTimer = Config::SCIENTIST_HIDE_CALM_TIME;

    if (!hadPath || moved > Config::SCIENTIST_REPATH_DISTANCE)
    {
        m_aiState = ScientistState::Flee;
        m_hasHideSpot = false;
        m_isWalking = false;
        m_walkTimer = 0.f;
        m_recheckTimer = 0.f;
    }
}

void Scientist::HearNoise(const NoiseEvent& noise)
{
    if (IsDead() || IsPlayerControlled() || noise.source == this || noise.radius <= 0.f)
    {
        return;
    }

    const float radius = std::min(noise.radius, Config::SCIENTIST_HEARING_RADIUS);
    const float dx = noise.position.x - GetPosition().x;
    const float dy = noise.position.y - GetPosition().y;

    if (dx * dx + dy * dy > radius * radius)
    {
        return;
    }

    PanicFrom(noise.position);
}

void Scientist::WitnessPossession(Host* possessedHost, const sf::Vector2f& position)
{
    if (IsDead() || IsPlayerControlled())
    {
        return;
    }

    PanicFrom(position, possessedHost);
}

void Scientist::WitnessGunshot(Host* shooter, const sf::Vector2f& position)
{
    if (IsDead() || IsPlayerControlled())
    {
        return;
    }

    PanicFrom(position, shooter);
}

void Scientist::ReceiveReport(Host* targetHost, const sf::Vector2f& position)
{
    if (IsDead() || IsPlayerControlled() || targetHost == this)
    {
        return;
    }

    PanicFrom(position, targetHost);
}

void Scientist::ForgetHost(const Host* host)
{
    if (m_knownHostileHost == host)
    {
        m_knownHostileHost = nullptr;
    }
}

bool Scientist::CanSeePoint(const Map& map, const sf::Vector2f& point) const
{
    const sf::Vector2f position = GetPosition();
    const float dx = point.x - position.x;
    const float dy = point.y - position.y;
    const float range = Config::SCIENTIST_THREAT_SIGHT_RANGE;

    if (dx * dx + dy * dy > range * range)
    {
        return false;
    }

    return AiNavigation::HasLineOfSight(map, position, point);
}

bool Scientist::TryGetVisibleThreat(const GameContext& ctx, sf::Vector2f& threatPos, Host*& threatHost) const
{
    if (ctx.playerAvatar == nullptr || ctx.playerAvatar->IsDead() || ctx.levelMap == nullptr)
    {
        return false;
    }

    threatHost = nullptr;

    if (!ctx.avatarIsParasite)
    {
        if (m_knownHostileHost == nullptr || ctx.playerAvatar != m_knownHostileHost ||
            m_knownHostileHost->IsDead())
        {
            return false;
        }
        threatHost = m_knownHostileHost;
    }

    sf::FloatRect bounds = ctx.playerAvatar->GetBounds();
    threatPos = sf::Vector2f(bounds.left + bounds.width * 0.5f,
                             bounds.top + bounds.height * 0.5f);

    return CanSeePoint(*ctx.levelMap, threatPos);
}

void Scientist::UpdateThreatDetection(const GameContext& ctx)
{
    sf::Vector2f threatPos;
    Host* threatHost = nullptr;

    if (!TryGetVisibleThreat(ctx, threatPos, threatHost))
    {
        return;
    }

    m_threatPos = threatPos;
    m_calmTimer = Config::SCIENTIST_HIDE_CALM_TIME;

    if (threatHost != nullptr)
    {
        m_knownHostileHost = threatHost;
    }

    if (m_aiState == ScientistState::Patrol || m_aiState == ScientistState::Hide)
    {
        PanicFrom(threatPos, threatHost);
        return;
    }

    if (m_aiState == ScientistState::Flee)
    {
        const float moved = std::hypot(threatPos.x - m_pathThreatPos.x,
                                       threatPos.y - m_pathThreatPos.y);
        if (moved > Config::SCIENTIST_REPATH_DISTANCE)
        {
            PanicFrom(threatPos, threatHost);
        }
    }
}

void Scientist::UpdatePatrol(const GameContext& ctx)
{
    if (m_isWalking)
    {
        if (IsBlockedAhead(ctx, m_moveDir))
        {
            m_velocity.x = 0.f;
            m_isWalking = false;
            m_idleTimer = RandomUtils::Float(Config::SCIENTIST_IDLE_TIME_MIN, Config::SCIENTIST_IDLE_TIME_MAX);
            return;
        }

        m_velocity.x = static_cast<float>(m_moveDir) * Config::SCIENTIST_PATROL_SPEED;
        SetLookDir(m_moveDir);

        m_walkTimer -= ctx.dt;
        if (m_walkTimer <= 0.f)
        {
            m_velocity.x = 0.f;
            m_isWalking = false;
            m_idleTimer = RandomUtils::Float(Config::SCIENTIST_IDLE_TIME_MIN, Config::SCIENTIST_IDLE_TIME_MAX);
        }
        return;
    }

    m_velocity.x = 0.f;
    m_idleTimer -= ctx.dt;

    if (m_idleTimer <= 0.f)
    {
        StartWalking(ctx);
    }
}

bool Scientist::TryStartFlee(const GameContext& ctx)
{
    sf::Vector2f spot;
    if (!AiNavigation::FindSafeSpot(*ctx.levelMap,
                                    Config::EntityType::Human,
                                    GetBounds(),
                                    m_threatPos,
                                    Config::SCIENTIST_FLEE_MAX_DISTANCE,
                                    spot))
    {
        return false;
    }

    m_hideSpot = spot;
    m_pathThreatPos = m_threatPos;
    m_hasHideSpot = true;
    m_recheckTimer = Config::SCIENTIST_HIDE_RECHECK;
    return true;
}

void Scientist::UpdateFlee(const GameContext& ctx)
{
    if (!m_isOnGround)
    {
        m_velocity.x = 0.f;
        return;
    }

    if (!m_hasHideSpot)
    {
        if (!TryStartFlee(ctx))
        {
            EnterCower();
            return;
        }
    }

    const float dx = m_hideSpot.x - GetPosition().x;

    if (std::abs(dx) <= kArrivalDistance)
    {
        m_velocity.x = 0.f;
        m_aiState = ScientistState::Hide;
        m_calmTimer = Config::SCIENTIST_HIDE_CALM_TIME;
        m_recheckTimer = Config::SCIENTIST_HIDE_RECHECK;
        return;
    }

    const int dir = dx > 0.f ? 1 : -1;
    SetLookDir(dir);

    if (IsBlockedAhead(ctx, dir))
    {
        const float threatDistance = std::hypot(GetPosition().x - m_threatPos.x,
                                                GetPosition().y - m_threatPos.y);
        if (threatDistance <= Config::SCIENTIST_CORNERED_DISTANCE)
        {
            EnterCower();
            return;
        }

        if (!TryStartFlee(ctx))
        {
            EnterCower();
            return;
        }

        m_velocity.x = 0.f;
        return;
    }

    m_velocity.x = static_cast<float>(dir) * Config::SCIENTIST_FLEE_SPEED;
}

void Scientist::UpdateHidden(const GameContext& ctx)
{
    m_velocity.x = 0.f;

    if (m_aiState == ScientistState::Hide)
    {
        m_recheckTimer -= ctx.dt;
        if (m_recheckTimer <= 0.f)
        {
            m_recheckTimer = Config::SCIENTIST_HIDE_RECHECK;

            sf::FloatRect bounds = GetBounds();
            const float offsetX = m_hideSpot.x - GetPosition().x;
            bounds.left += offsetX;

            const bool spotValid = AiNavigation::IsStandingAt(*ctx.levelMap,
                                                              GetEntityType(),
                                                              bounds);
            const sf::Vector2f spotEye(m_hideSpot.x, GetPosition().y - 10.f);
            const bool exposed = AiNavigation::HasLineOfSight(*ctx.levelMap,
                                                              m_threatPos,
                                                              spotEye);

            if (!spotValid || exposed)
            {
                sf::Vector2f newSpot;
                if (TryStartFlee(ctx))
                {
                    m_hasHideSpot = true;
                    m_aiState = ScientistState::Flee;
                    m_velocity.x = 0.f;
                    return;
                }
            }
        }
    }

    m_calmTimer -= ctx.dt;
    if (m_calmTimer <= 0.f)
    {
        CalmDown();
    }
}

void Scientist::EnterCower()
{
    m_aiState = ScientistState::Cower;
    m_hasHideSpot = false;
    m_velocity.x = 0.f;
    m_calmTimer = Config::SCIENTIST_HIDE_CALM_TIME;
    m_recheckTimer = Config::SCIENTIST_HIDE_RECHECK;
}

void Scientist::CalmDown()
{
    m_aiState = ScientistState::Patrol;
    m_hasHideSpot = false;
    m_isWalking = false;
    m_walkTimer = 0.f;
    m_velocity.x = 0.f;
    m_calmTimer = 0.f;
    m_recheckTimer = 0.f;
    m_idleTimer = RandomUtils::Float(Config::SCIENTIST_IDLE_TIME_MIN, Config::SCIENTIST_IDLE_TIME_MAX);
}

void Scientist::StartWalking(const GameContext& ctx)
{
    int dir = RandomUtils::Int(0, 1) == 0 ? -1 : 1;

    if (IsBlockedAhead(ctx, dir))
    {
        dir = -dir;
    }

    if (IsBlockedAhead(ctx, dir))
    {
        m_idleTimer = RandomUtils::Float(Config::SCIENTIST_IDLE_TIME_MIN, Config::SCIENTIST_IDLE_TIME_MAX);
        return;
    }

    m_moveDir = dir;
    m_isWalking = true;
    m_walkTimer = RandomUtils::Float(Config::SCIENTIST_WALK_TIME_MIN, Config::SCIENTIST_WALK_TIME_MAX);
}

bool Scientist::IsBlockedAhead(const GameContext& ctx, int dir) const
{
    return AiNavigation::IsBlockedAhead(*ctx.levelMap,
                                        Config::EntityType::Human,
                                        GetBounds(),
                                        dir);
}
