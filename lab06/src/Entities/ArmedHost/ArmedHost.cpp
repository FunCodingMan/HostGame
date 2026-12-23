#include "Entities/ArmedHost/ArmedHost.hpp"
#include "Core/AI/AiNavigation.hpp"
#include "Core/AI/NoiseEvent.hpp"
#include "Core/Config.hpp"
#include "Core/GameKeyboard/GameKeyboard.hpp"
#include "Core/Sound/SoundManager/SoundManager.hpp"
#include "Core/Utils/RandomUtils/RandomUtils.hpp"
#include "Core/Utils/Raycast/Raycast.hpp"
#include <cmath>
#include <iostream>

using namespace Config;

ArmedHost::ArmedHost(float maxLife,
                     sf::Vector2f position,
                     float decayTime,
                     const WeaponConfig& weaponConfig)
    : Host(maxLife, position, decayTime),
      m_weaponState(weaponConfig)
{
    m_stepSoundInterval = Config::HOST_STEP_SOUND_INTERVAL;
}

void ArmedHost::InitWeaponGraphics(const std::string& texturePath,
                                   int frameWidth,
                                   int frameHeight,
                                   float scale,
                                   float gripX,
                                   float shoulderX,
                                   float shoulderY,
                                   int shootFrameCount,
                                   float shootFrameTime)
{
    if (!m_weaponTexture.loadFromFile(texturePath))
    {
        std::cerr << "Ошибка: Не удалось загрузить " << texturePath << std::endl;
    }
    m_weaponTexture.setSmooth(false);

    m_weapon.setTexture(m_weaponTexture);
    m_weapon.setScale(scale, scale);
    m_weapon.setOrigin(gripX, frameHeight / 2.f);

    m_weaponAnim.Setup(m_weaponTexture, frameWidth, frameHeight);
    m_weaponAnim.AddClip("idle", 1, 0.f);
    m_weaponAnim.AddClip("shoot", shootFrameCount, shootFrameTime, 1, 0, false);
    m_weaponAnim.Play("idle");

    m_weaponShoulderOffset = sf::Vector2f(shoulderX, shoulderY);
    m_weaponScale = scale;
    m_weaponGripX = gripX;
    m_weaponFrameWidth = frameWidth;
}

void ArmedHost::UpdateControlled(const GameContext& ctx)
{
    Character::UpdateMove(ctx);
    UpdateTimers(ctx);

    sf::Vector2f center = m_hitbox.getPosition();
    SetLookDir(ctx.mousePos.x >= center.x ? 1 : -1);
    UpdateWeaponAim(ctx.mousePos);

    if (m_weaponState.GetAmmo() <= 0 && !m_weaponState.IsReloading())
    {
        StartReload(ctx);
    }
    else if (GameKeyboard::IsShootKeyPressed())
    {
        TryFire(ctx, true);
    }
}

void ArmedHost::UpdateAI(const GameContext& ctx)
{
    UpdateTimers(ctx);
    UpdateVertical(ctx, false);

    sf::Vector2f targetPos;
    bool seesTarget = TryGetVisibleTarget(ctx, targetPos);

    UpdateCoverTriggers(ctx, seesTarget, targetPos);

    if (IsInCover())
    {
        m_hasTarget = seesTarget;

        if (seesTarget)
        {
            RememberPosition(targetPos);
            SetLookDir(targetPos.x >= m_hitbox.getPosition().x ? 1 : -1);
            UpdateWeaponAim(targetPos);

            if (!m_wasSeen)
            {
                AlertOnSight(ctx);
            }
        }
        else
        {
            m_reactionTimer = 0.f;
            if (m_hasMemory)
            {
                UpdateWeaponAim(m_memoryPos);
            }
        }

        UpdateCover(ctx, seesTarget, targetPos);
        ReloadIfEmpty(ctx);
        m_wasSeen = seesTarget;
        return;
    }

    if (seesTarget)
    {
        UpdateCombat(ctx, targetPos);
    }
    else
    {
        UpdateWithoutTarget(ctx);
    }

    m_wasSeen = seesTarget;
}

bool ArmedHost::IsHostileAvatar(const GameContext& ctx) const
{
    return ctx.avatarIsParasite ||
           (m_knownHostileHost != nullptr && ctx.playerAvatar == m_knownHostileHost);
}

bool ArmedHost::TryGetVisibleTarget(const GameContext& ctx, sf::Vector2f& targetPos) const
{
    if (ctx.playerAvatar == nullptr || ctx.playerAvatar->IsDead() || !IsHostileAvatar(ctx))
    {
        return false;
    }

    sf::FloatRect bounds = ctx.playerAvatar->GetBounds();
    targetPos = sf::Vector2f(bounds.left + bounds.width / 2.f,
                             bounds.top + bounds.height / 2.f);

    return Raycast::CanSee(*ctx.levelMap,
                           GetEyePosition(),
                           targetPos,
                           GetViewRange(),
                           GetFovCosine(),
                           GetViewDirection());
}

void ArmedHost::UpdateCombat(const GameContext& ctx, const sf::Vector2f& targetPos)
{
    m_hasTarget = true;
    UpdateCombatMovement(ctx, targetPos);

    RememberPosition(targetPos);
    SetLookDir(targetPos.x >= m_hitbox.getPosition().x ? 1 : -1);
    UpdateWeaponAim(targetPos);

    if (!m_wasSeen)
    {
        AlertOnSight(ctx);
    }

    if (m_weaponState.IsReloading() || m_reactionTimer > 0.f)
    {
        return;
    }

    if (m_weaponState.GetAmmo() <= 0)
    {
        StartReload(ctx);
    }
    else
    {
        TryFire(ctx, false);
    }
}

void ArmedHost::AlertOnSight(const GameContext& ctx)
{
    m_reactionTimer = GetReactionTime();
    m_alertTimer    = GetAlertStateTime();
    m_stateManager.SetState(EntityState::Alert);

    if (ctx.audio == nullptr)
    {
        return;
    }

    if (ctx.audio->HasSound(Config::SOUND_ID_REPORT))
    {
        ctx.audio->PlaySound(Config::SOUND_ID_REPORT);
    }

    if (ctx.audio->HasSound(Config::SOUND_ID_ALERT))
    {
        ctx.audio->PlaySound(Config::SOUND_ID_ALERT);
    }
}

void ArmedHost::UpdateWithoutTarget(const GameContext& ctx)
{
    m_hasTarget = false;
    m_reactionTimer = 0.f;

    if (m_hasMemory)
    {
        UpdateSearch(ctx, !m_weaponState.IsReloading());
    }
    else
    {
        UpdateIdleBehavior(ctx);
    }

    ReloadIfEmpty(ctx);
}

void ArmedHost::ReloadIfEmpty(const GameContext& ctx)
{
    if (m_weaponState.GetAmmo() <= 0 && !m_weaponState.IsReloading())
    {
        StartReload(ctx);
    }
}

void ArmedHost::UpdateSearch(const GameContext& ctx, bool canMove)
{
    if (m_isSearchScanning)
    {
        m_velocity.x = 0.f;
        UpdateSearchAim(ctx);
        return;
    }

    if (!m_isOnGround)
    {
        StopAndAimAtMemory();
        return;
    }

    float dx = m_memoryPos.x - m_hitbox.getPosition().x;

    if (std::abs(dx) <= Config::MILITARY_SEARCH_STOP_DISTANCE)
    {
        BeginSearchScan(ctx);
        return;
    }

    int dir = dx > 0.f ? 1 : -1;
    SetLookDir(dir);

    if (IsPathBlocked(ctx, dir))
    {
        BeginSearchScan(ctx);
        return;
    }

    if (!canMove)
    {
        StopAndAimAtMemory();
        return;
    }

    m_velocity.x = static_cast<float>(dir) * GetChaseSpeed();
    UpdateWeaponAim(m_memoryPos);
}

void ArmedHost::BeginSearchScan(const GameContext& ctx)
{
    m_velocity.x = 0.f;
    m_isSearchScanning = true;
    m_scanTimer = 0.f;
    UpdateSearchAim(ctx);
}

void ArmedHost::StopAndAimAtMemory()
{
    m_velocity.x = 0.f;
    UpdateWeaponAim(m_memoryPos);
}

void ArmedHost::UpdateSearchAim(const GameContext& ctx)
{
    m_scanTimer += ctx.dt;

    sf::Vector2f eye = GetEyePosition();
    sf::Vector2f target = GetScanTarget(eye);

    UpdateWeaponAim(target);
    SetLookDir(target.x >= eye.x ? 1 : -1);
}

sf::Vector2f ArmedHost::GetScanTarget(const sf::Vector2f& eye) const
{
    float cycleTime = Config::MILITARY_SCAN_SEGMENT_TIME * 4.f;
    float phase = std::fmod(m_scanTimer, cycleTime);
    int segment = static_cast<int>(phase / Config::MILITARY_SCAN_SEGMENT_TIME);

    sf::Vector2f target = eye;
    float horizontal = Config::MILITARY_SCAN_HORIZONTAL;
    float vertical = Config::MILITARY_SCAN_VERTICAL;

    switch (segment)
    {
        case 0:
            target.x += m_lastSeenDir * horizontal;
            break;
        case 1:
            target.x += m_lastSeenDir * horizontal * 0.5f;
            target.y -= vertical;
            break;
        case 2:
            target.x -= m_lastSeenDir * horizontal * 0.5f;
            target.y -= vertical;
            break;
        default:
            target.x -= m_lastSeenDir * horizontal;
            break;
    }

    return target;
}

bool ArmedHost::IsSolidAt(const GameContext& ctx, float x, float y) const
{
    float tileSize = static_cast<float>(ctx.levelMap->GetTileSize());
    int tileX = static_cast<int>(std::floor(x / tileSize));
    int tileY = static_cast<int>(std::floor(y / tileSize));
    return ctx.levelMap->IsSolid(tileX, tileY, GetEntityType());
}

bool ArmedHost::IsPathBlocked(const GameContext& ctx, int direction) const
{
    sf::FloatRect bounds = GetBounds();
    float aheadX = direction > 0 ? bounds.left + bounds.width + 4.f
                                 : bounds.left - 4.f;

    bool wallAhead = IsSolidAt(ctx, aheadX, bounds.top + bounds.height * 0.5f);
    bool groundAhead = IsSolidAt(ctx, aheadX, bounds.top + bounds.height + 4.f);

    return wallAhead || !groundAhead;
}

void ArmedHost::RememberPosition(const sf::Vector2f& position)
{
    m_memoryPos = position;

    float dx = position.x - m_hitbox.getPosition().x;
    if (std::abs(dx) > 2.f)
    {
        m_lastSeenDir = dx >= 0.f ? 1.f : -1.f;
    }

    m_memoryTimer = Config::MILITARY_SEARCH_TIME;
    m_hasMemory = true;
    m_isSearchScanning = false;
    m_scanTimer = 0.f;
}

void ArmedHost::ReceiveReport(Host* host, const sf::Vector2f& position)
{
    if (host == nullptr || IsDead() || IsPlayerControlled())
    {
        return;
    }

    m_knownHostileHost = host;
    RememberPosition(position);
}

void ArmedHost::ReceiveParasiteReport(const sf::Vector2f& position)
{
    if (IsDead() || IsPlayerControlled())
    {
        return;
    }

    RememberPosition(position);
}

void ArmedHost::HearNoise(const NoiseEvent& noise)
{
    if (IsDead() || IsPlayerControlled() || m_hasTarget || noise.source == this)
    {
        return;
    }

    RememberPosition(noise.position);
}

void ArmedHost::OnDamagedFrom(const sf::Vector2f& sourcePosition)
{
    if (IsDead() || IsPlayerControlled())
    {
        return;
    }

    m_damageSourcePos = sourcePosition;
    m_damageMemoryTimer = Config::GUARD_DAMAGE_MEMORY_TIME;
    RememberPosition(sourcePosition);
}

void ArmedHost::UpdateTimers(const GameContext& ctx)
{
    UpdateActionTimers(ctx);
    UpdateSearchTimers(ctx);
    UpdateCoverTimers(ctx);
    UpdateWeaponState(ctx);
}

void ArmedHost::UpdateActionTimers(const GameContext& ctx)
{
    m_weaponAnim.Update(ctx.dt);

    if (m_weaponAnim.Current() == "shoot" && m_weaponAnim.IsFinished())
    {
        m_weaponAnim.Play("idle");
    }

    if (m_reactionTimer > 0.f)
    {
        m_reactionTimer -= ctx.dt;
    }

    if (m_attackTimer > 0.f)
    {
        m_attackTimer -= ctx.dt;
        if (m_attackTimer <= 0.f && m_stateManager.GetState() == EntityState::Attack)
        {
            m_stateManager.SetState(EntityState::Idle);
        }
    }

    if (m_alertTimer > 0.f)
    {
        m_alertTimer -= ctx.dt;
        if (m_alertTimer <= 0.f && m_stateManager.GetState() == EntityState::Alert)
        {
            m_stateManager.SetState(EntityState::Idle);
        }
    }
}

void ArmedHost::UpdateSearchTimers(const GameContext& ctx)
{
    if (m_memoryTimer > 0.f)
    {
        m_memoryTimer -= ctx.dt;
        if (m_memoryTimer <= 0.f)
        {
            m_memoryTimer = 0.f;
            m_hasMemory = false;
        }
    }

    if (m_reportTimer > 0.f)
    {
        m_reportTimer -= ctx.dt;
        if (m_reportTimer <= 0.f)
        {
            m_reportTimer = 0.f;
        }
    }
}

void ArmedHost::UpdateCoverTimers(const GameContext& ctx)
{
    if (m_damageMemoryTimer > 0.f)
    {
        m_damageMemoryTimer -= ctx.dt;
        if (m_damageMemoryTimer < 0.f)
        {
            m_damageMemoryTimer = 0.f;
        }
    }

    if (m_lowHealthCoverCooldown > 0.f)
    {
        m_lowHealthCoverCooldown -= ctx.dt;
        if (m_lowHealthCoverCooldown < 0.f)
        {
            m_lowHealthCoverCooldown = 0.f;
        }
    }

    if (m_unseenHitCoverCooldown > 0.f)
    {
        m_unseenHitCoverCooldown -= ctx.dt;
        if (m_unseenHitCoverCooldown < 0.f)
        {
            m_unseenHitCoverCooldown = 0.f;
        }
    }
}

void ArmedHost::UpdateWeaponState(const GameContext& ctx)
{
    bool wasReloading = m_weaponState.IsReloading();
    m_weaponState.Update(ctx.dt);

    if (wasReloading && !m_weaponState.IsReloading())
    {
        m_reloadCoverChecked = false;
        if (m_stateManager.GetState() == EntityState::Reload)
        {
            m_stateManager.SetState(EntityState::Idle);
        }
    }
}

void ArmedHost::UpdateWeaponAim(sf::Vector2f point)
{
    sf::Vector2f shoulder = GetShoulderPosition();
    sf::Vector2f direction = point - shoulder;

    if (std::hypot(direction.x, direction.y) > 0.001f)
    {
        m_aimAngle = std::atan2(direction.y, direction.x) * Config::RAD_TO_DEG;
    }
}

bool ArmedHost::CanSeePoint(const Map& map, const sf::Vector2f& point) const
{
    return Raycast::CanSee(map,
                           GetEyePosition(),
                           point,
                           GetViewRange(),
                           GetFovCosine(),
                           GetViewDirection());
}

sf::Vector2f ArmedHost::GetViewDirection() const
{
    float radians = m_aimAngle / Config::RAD_TO_DEG;
    return sf::Vector2f(std::cos(radians), std::sin(radians));
}

void ArmedHost::TryFire(const GameContext& ctx, bool fromPlayer)
{
    if (ctx.bullets == nullptr || !m_weaponState.ConsumeShot())
    {
        return;
    }

    const WeaponConfig& weapon = m_weaponState.GetConfig();

    m_attackTimer = GetAttackStateTime();
    m_stateManager.SetState(EntityState::Attack);
    m_weaponAnim.Play("shoot", true);

    sf::Vector2f muzzlePosition = GetMuzzlePosition();

    for (int i = 0; i < weapon.pellets; ++i)
    {
        float angleOffset = 0.f;
        if (weapon.pellets > 1 && weapon.spreadAngleDeg > 0.f)
        {
            float t = static_cast<float>(i) / static_cast<float>(weapon.pellets - 1);
            angleOffset = -weapon.spreadAngleDeg * 0.5f + weapon.spreadAngleDeg * t;
        }

        float radians = (m_aimAngle + angleOffset) / Config::RAD_TO_DEG;
        sf::Vector2f direction(std::cos(radians), std::sin(radians));

        ctx.bullets->Spawn(muzzlePosition, direction,
                           weapon.damagePerPellet, fromPlayer);
    }

    if (ctx.noises != nullptr && weapon.noiseRadius > 0.f)
    {
        ctx.noises->push_back({muzzlePosition,
                               weapon.noiseRadius,
                               NoiseType::Gunshot,
                               this,
                               fromPlayer});
    }

    if (ctx.audio != nullptr)
    {
        const char* shots[Config::SOUND_SHOT_VARIANTS] = {
            Config::SOUND_ID_SHOT_1,
            Config::SOUND_ID_SHOT_2,
            Config::SOUND_ID_SHOT_3
        };

        const char* id = shots[RandomUtils::Int(0, Config::SOUND_SHOT_VARIANTS - 1)];
        if (ctx.audio->HasSound(id))
        {
            ctx.audio->PlaySound(id);
        }
    }
}

void ArmedHost::StartReload(const GameContext& ctx)
{
    if (!m_weaponState.StartReload())
    {
        return;
    }

    m_stateManager.SetState(EntityState::Reload);

    if (ctx.audio != nullptr && ctx.audio->HasSound(Config::SOUND_ID_RELOAD))
    {
        ctx.audio->PlaySound(Config::SOUND_ID_RELOAD);
    }

    m_reloadCoverChecked = false;

    if (!IsPlayerControlled() && !IsInCover() && (m_hasTarget || m_hasMemory))
    {
        TryEnterCover(ctx, GuardCoverReason::Reload, m_memoryPos);
    }
}

void ArmedHost::OnPossessed()
{
    Host::OnPossessed();
    ResetCombatState(0.15f);
}

void ArmedHost::OnEjected()
{
    Host::OnEjected();
    ResetCombatState(0.3f);
}

void ArmedHost::ResetCombatState(float fireCooldown)
{
    m_hasTarget     = false;
    m_wasSeen       = false;
    m_reactionTimer = 0.f;
    m_attackTimer   = 0.f;
    m_alertTimer    = 0.f;
    m_weaponState.SetFireCooldown(fireCooldown);

    m_coverReason = GuardCoverReason::None;
    m_coverArrived = false;
    m_reloadCoverChecked = false;
    m_coverHoldTimer = 0.f;
    m_coverRecheckTimer = 0.f;
    m_lowHealthCoverCooldown = 0.f;
    m_unseenHitCoverCooldown = 0.f;
    m_damageMemoryTimer = 0.f;
    m_coverSpot = sf::Vector2f(0.f, 0.f);
    m_coverThreatPos = sf::Vector2f(0.f, 0.f);
    m_damageSourcePos = sf::Vector2f(0.f, 0.f);
}

void ArmedHost::UpdateCoverTriggers(const GameContext& ctx,
                                    bool seesTarget,
                                    const sf::Vector2f& targetPos)
{
    if (IsInCover() || !m_isOnGround)
    {
        return;
    }

    if (!m_reloadCoverChecked &&
        m_weaponState.IsReloading() &&
        (seesTarget || m_hasMemory))
    {
        const sf::Vector2f threatPos = seesTarget ? targetPos : m_memoryPos;
        m_reloadCoverChecked =
            TryEnterCover(ctx, GuardCoverReason::Reload, threatPos);
        if (m_reloadCoverChecked)
        {
            return;
        }
    }

    if (m_unseenHitCoverCooldown <= 0.f &&
        m_damageMemoryTimer > 0.f &&
        !CanSeePoint(*ctx.levelMap, m_damageSourcePos))
    {
        if (!TryEnterCover(ctx, GuardCoverReason::UnseenHit, m_damageSourcePos))
        {
            m_unseenHitCoverCooldown = Config::GUARD_UNSEEN_HIT_COOLDOWN;
        }

        if (IsInCover())
        {
            return;
        }
    }

    if (m_lowHealthCoverCooldown <= 0.f &&
        GetLife() <= Config::GUARD_LOW_HEALTH_THRESHOLD &&
        (seesTarget || m_hasMemory))
    {
        const sf::Vector2f threatPos = seesTarget ? targetPos : m_memoryPos;
        if (!TryEnterCover(ctx, GuardCoverReason::LowHealth, threatPos))
        {
            m_lowHealthCoverCooldown = Config::GUARD_LOW_HEALTH_COOLDOWN;
        }
    }
}

bool ArmedHost::TryEnterCover(const GameContext& ctx,
                              GuardCoverReason reason,
                              const sf::Vector2f& threatPos)
{
    if (IsInCover() || ctx.levelMap == nullptr)
    {
        return false;
    }

    sf::Vector2f spot;
    if (!AiNavigation::FindSafeSpot(*ctx.levelMap,
                                    GetEntityType(),
                                    GetBounds(),
                                    threatPos,
                                    Config::GUARD_COVER_MAX_DISTANCE,
                                    spot))
    {
        return false;
    }

    m_coverReason = reason;
    m_coverSpot = spot;
    m_coverThreatPos = threatPos;
    m_coverRecheckTimer = Config::GUARD_COVER_RECHECK_TIME;
    m_coverArrived = false;

    switch (reason)
    {
        case GuardCoverReason::LowHealth:
            m_coverHoldTimer = Config::GUARD_LOW_HEALTH_COVER_TIME;
            break;
        case GuardCoverReason::UnseenHit:
            m_coverHoldTimer = Config::GUARD_UNSEEN_HIT_COVER_TIME;
            break;
        default:
            m_coverHoldTimer = 0.f;
            break;
    }

    return true;
}

void ArmedHost::UpdateCover(const GameContext& ctx,
                            bool seesTarget,
                            const sf::Vector2f& targetPos)
{
    if (!IsInCover())
    {
        return;
    }

    const sf::Vector2f selfPos = m_hitbox.getPosition();

    if (m_coverArrived && seesTarget)
    {
        const float targetDistance = std::hypot(targetPos.x - selfPos.x,
                                                targetPos.y - selfPos.y);
        if (targetDistance <= Config::GUARD_CORNERED_DISTANCE)
        {
            ExitCover();
            return;
        }
    }

    if (m_coverReason == GuardCoverReason::Reload && !m_weaponState.IsReloading())
    {
        ExitCover();
        return;
    }

    m_coverRecheckTimer -= ctx.dt;
    if (m_coverRecheckTimer <= 0.f)
    {
        m_coverRecheckTimer = Config::GUARD_COVER_RECHECK_TIME;

        const sf::Vector2f currentThreat = seesTarget
            ? targetPos
            : (m_hasMemory ? m_memoryPos : m_coverThreatPos);

        const float threatMoved = std::hypot(currentThreat.x - m_coverThreatPos.x,
                                             currentThreat.y - m_coverThreatPos.y);
        const bool spotValid = IsCoverSpotValid(ctx);

        if (threatMoved > Config::GUARD_COVER_REPATH_DISTANCE || !spotValid)
        {
            sf::Vector2f newSpot;
            if (AiNavigation::FindSafeSpot(*ctx.levelMap,
                                           GetEntityType(),
                                           GetBounds(),
                                           currentThreat,
                                           Config::GUARD_COVER_MAX_DISTANCE,
                                           newSpot))
            {
                m_coverSpot = newSpot;
                m_coverThreatPos = currentThreat;
                m_coverArrived = false;
            }
            else if (!spotValid)
            {
                ExitCover();
                return;
            }
        }
    }

    const float dx = m_coverSpot.x - selfPos.x;
    if (std::abs(dx) <= Config::GUARD_COVER_ARRIVAL_DISTANCE)
    {
        m_velocity.x = 0.f;
        m_coverArrived = true;
    }
    else
    {
        const int dir = dx > 0.f ? 1 : -1;
        if (IsPathBlocked(ctx, dir))
        {
            const sf::Vector2f currentThreat = seesTarget
                ? targetPos
                : (m_hasMemory ? m_memoryPos : m_coverThreatPos);

            sf::Vector2f newSpot;
            if (AiNavigation::FindSafeSpot(*ctx.levelMap,
                                           GetEntityType(),
                                           GetBounds(),
                                           currentThreat,
                                           Config::GUARD_COVER_MAX_DISTANCE,
                                           newSpot))
            {
                m_coverSpot = newSpot;
                m_coverThreatPos = currentThreat;
                m_coverArrived = false;
                m_velocity.x = 0.f;
            }
            else
            {
                ExitCover();
            }
            return;
        }

        m_velocity.x = static_cast<float>(dir) * GetChaseSpeed();
    }

    if ((m_coverReason == GuardCoverReason::LowHealth ||
         m_coverReason == GuardCoverReason::UnseenHit) &&
        m_coverArrived)
    {
        m_coverHoldTimer -= ctx.dt;
        if (m_coverHoldTimer <= 0.f)
        {
            ExitCover();
        }
    }
}

void ArmedHost::ExitCover()
{
    if (m_coverReason == GuardCoverReason::LowHealth)
    {
        m_lowHealthCoverCooldown = Config::GUARD_LOW_HEALTH_COOLDOWN;
    }
    else if (m_coverReason == GuardCoverReason::UnseenHit)
    {
        m_unseenHitCoverCooldown = Config::GUARD_UNSEEN_HIT_COOLDOWN;
    }

    m_coverReason = GuardCoverReason::None;
    m_coverArrived = false;
    m_reloadCoverChecked = m_weaponState.IsReloading();
    m_coverHoldTimer = 0.f;
    m_coverRecheckTimer = 0.f;
    m_velocity.x = 0.f;
}

bool ArmedHost::IsCoverSpotValid(const GameContext& ctx) const
{
    sf::FloatRect bounds = GetBounds();
    const sf::Vector2f selfPos = m_hitbox.getPosition();
    bounds.left += m_coverSpot.x - selfPos.x;
    bounds.top += m_coverSpot.y - selfPos.y;

    return AiNavigation::IsStandingAt(*ctx.levelMap, GetEntityType(), bounds);
}

sf::Vector2f ArmedHost::GetEyePosition() const
{
    return m_hitbox.getPosition() + sf::Vector2f(0.f, -10.f);
}

sf::Vector2f ArmedHost::GetShoulderPosition() const
{
    return m_hitbox.getPosition() +
           sf::Vector2f(static_cast<float>(m_lookDir) * m_weaponShoulderOffset.x,
                        m_weaponShoulderOffset.y);
}

sf::Vector2f ArmedHost::GetMuzzlePosition() const
{
    float radians = m_aimAngle / Config::RAD_TO_DEG;
    sf::Vector2f direction(std::cos(radians), std::sin(radians));

    float muzzleDistance = (m_weaponFrameWidth - m_weaponGripX) * m_weaponScale;

    return GetShoulderPosition() + direction * muzzleDistance;
}

void ArmedHost::Draw(sf::RenderWindow& window)
{
    Host::Draw(window);

    if (m_isDead)
    {
        return;
    }

    float radians = m_aimAngle / Config::RAD_TO_DEG;
    bool aimingLeft = std::cos(radians) < 0.f;

    m_weapon.setScale(m_weaponScale,
                      aimingLeft ? -m_weaponScale : m_weaponScale);
    m_weapon.setPosition(GetShoulderPosition());
    m_weapon.setRotation(m_aimAngle);
    m_weaponAnim.Apply(m_weapon);
    window.draw(m_weapon);

    if (m_hasTarget || m_alertTimer > 0.f || m_hasMemory)
    {
        DrawAlertMark(window);
    }
}

void ArmedHost::DrawAlertMark(sf::RenderWindow& window)
{
    sf::FloatRect bounds = GetBounds();
    float x = bounds.left + bounds.width / 2.f;
    float barBottom = bounds.top - Config::ALERT_MARK_BOTTOM_OFFSET;

    sf::RectangleShape bar(sf::Vector2f(Config::ALERT_MARK_WIDTH, Config::ALERT_MARK_HEIGHT));
    bar.setOrigin(Config::ALERT_MARK_WIDTH / 2.f, Config::ALERT_MARK_HEIGHT);
    bar.setPosition(x, barBottom);
    bar.setFillColor(Config::ALERT_MARK_COLOR);
    bar.setOutlineThickness(1.f);
    bar.setOutlineColor(sf::Color::Black);
    window.draw(bar);

    sf::CircleShape dot(Config::ALERT_MARK_DOT_RADIUS);
    dot.setOrigin(Config::ALERT_MARK_DOT_RADIUS, Config::ALERT_MARK_DOT_RADIUS);
    dot.setPosition(x, barBottom + Config::ALERT_MARK_DOT_OFFSET);
    dot.setFillColor(Config::ALERT_MARK_COLOR);
    dot.setOutlineThickness(1.f);
    dot.setOutlineColor(sf::Color::Black);
    window.draw(dot);
}
