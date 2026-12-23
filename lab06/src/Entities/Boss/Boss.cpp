#include "Entities/Boss/Boss.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>

#include "Core/GameKeyboard/GameKeyboard.hpp"
#include "Core/Map/Map.hpp"
#include "Core/Utils/RandomUtils/RandomUtils.hpp"
#include "Core/Utils/StringUtils/StringUtils.hpp"

namespace
{
    struct ParsedSpawnPoint
    {
        int frame = -1;
        float x = 0.f;
        float y = 0.f;
    };

    std::string ReadTextFile(const std::string& path)
    {
        std::ifstream file(path);
        if (!file.is_open())
        {
            return {};
        }

        std::ostringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    std::size_t FindMatchingBracket(const std::string& text,
                                    std::size_t openPos,
                                    char openChar,
                                    char closeChar)
    {
        int depth = 0;
        bool inString = false;
        bool escaped = false;

        for (std::size_t i = openPos; i < text.size(); ++i)
        {
            char c = text[i];

            if (inString)
            {
                if (escaped)
                {
                    escaped = false;
                }
                else if (c == '\\')
                {
                    escaped = true;
                }
                else if (c == '"')
                {
                    inString = false;
                }
                continue;
            }

            if (c == '"')
            {
                inString = true;
            }
            else if (c == openChar)
            {
                ++depth;
            }
            else if (c == closeChar)
            {
                --depth;
                if (depth == 0)
                {
                    return i;
                }
            }
        }

        return std::string::npos;
    }

    bool FindAnimationObject(const std::string& json,
                             const std::string& animationName,
                             std::string& out)
    {
        const std::string key = "\"" + animationName + "\"";
        std::size_t keyPos = json.find(key);
        if (keyPos == std::string::npos)
        {
            return false;
        }

        std::size_t colon = json.find(':', keyPos + key.size());
        if (colon == std::string::npos)
        {
            return false;
        }

        std::size_t open = json.find('{', colon);
        if (open == std::string::npos)
        {
            return false;
        }

        std::size_t close = FindMatchingBracket(json, open, '{', '}');
        if (close == std::string::npos)
        {
            return false;
        }

        out = json.substr(open, close - open + 1);
        return true;
    }

    bool ExtractNumber(const std::string& object, const std::string& key, float& out)
    {
        const std::string quotedKey = "\"" + key + "\"";
        std::size_t keyPos = object.find(quotedKey);
        if (keyPos == std::string::npos)
        {
            return false;
        }

        std::size_t colon = object.find(':', keyPos + quotedKey.size());
        if (colon == std::string::npos)
        {
            return false;
        }

        std::size_t start = colon + 1;
        while (start < object.size() &&
               std::isspace(static_cast<unsigned char>(object[start])))
        {
            ++start;
        }

        std::size_t end = start;
        while (end < object.size() &&
               object[end] != ',' && object[end] != '}' &&
               object[end] != '\n' && object[end] != '\r')
        {
            ++end;
        }

        std::istringstream stream(object.substr(start, end - start));
        return static_cast<bool>(stream >> out);
    }

    std::vector<ParsedSpawnPoint> ParseSpawnPoints(const std::string& animationObject)
    {
        std::vector<ParsedSpawnPoint> points;

        std::size_t keyPos = animationObject.find("\"spawn_points\"");
        if (keyPos == std::string::npos)
        {
            return points;
        }

        std::size_t colon = animationObject.find(':', keyPos + 14);
        if (colon == std::string::npos)
        {
            return points;
        }

        std::size_t arrayOpen = animationObject.find('[', colon);
        if (arrayOpen == std::string::npos)
        {
            return points;
        }

        std::size_t arrayClose =
            FindMatchingBracket(animationObject, arrayOpen, '[', ']');
        if (arrayClose == std::string::npos)
        {
            return points;
        }

        std::size_t cursor = arrayOpen + 1;
        while (cursor < arrayClose)
        {
            std::size_t objectOpen = animationObject.find('{', cursor);
            if (objectOpen == std::string::npos || objectOpen >= arrayClose)
            {
                break;
            }

            std::size_t objectClose =
                FindMatchingBracket(animationObject, objectOpen, '{', '}');
            if (objectClose == std::string::npos || objectClose > arrayClose)
            {
                break;
            }

            std::string object =
                animationObject.substr(objectOpen, objectClose - objectOpen + 1);

            ParsedSpawnPoint point;
            float frame = -1.f;
            if (ExtractNumber(object, "x", point.x) &&
                ExtractNumber(object, "y", point.y))
            {
                if (ExtractNumber(object, "frame", frame))
                {
                    point.frame = static_cast<int>(frame);
                }
                points.push_back(point);
            }

            cursor = objectClose + 1;
        }

        return points;
    }
}

namespace
{
    struct BossClipDefinition
    {
        const char* name;
        int frames;
        float fps;
        bool loop;
        float pixelsPerCycle;
    };

    const BossClipDefinition BOSS_CLIPS[] = {
        {"boot", 16, 10.f, false, 0.f},
        {"idle_phase1", 8, 8.f, true, 0.f},
        {"idle_phase2", 8, 10.f, true, 0.f},
        {"idle_phase3", 8, 13.f, true, 0.f},
        {"alert", 8, 10.f, false, 0.f},
        {"hit", 5, 14.f, false, 0.f},
        {"phase_transition", 14, 11.f, false, 0.f},
        {"stagger", 8, 9.f, true, 0.f},
        {"overheat", 8, 10.f, true, 0.f},
        {"death", 14, 9.f, false, 0.f},
        {"explosion", 16, 12.f, false, 0.f},
        {"wreck_idle", 8, 9.f, true, 0.f},
        {"shield_on", 7, 12.f, false, 0.f},
        {"shield_hit", 6, 14.f, false, 0.f},
        {"shield_off", 7, 12.f, false, 0.f},
        {"core_expose", 7, 10.f, false, 0.f},
        {"core_hit", 5, 14.f, false, 0.f},
        {"core_close", 7, 10.f, false, 0.f},
        {"rocket_launch", 14, 12.f, false, 0.f},
        {"fire", 6, 15.f, true, 0.f},
        {"laser_charge", 10, 10.f, false, 0.f},
        {"laser_fire", 8, 15.f, true, 0.f},
        {"laser_recover", 9, 10.f, false, 0.f},
        {"walk_phase1", 8, 9.f, true, 14.f},
        {"walk_phase2", 8, 11.f, true, 14.f},
        {"walk_phase3", 8, 14.f, true, 14.f}
    };
}

Boss::Boss(sf::Vector2f feetPosition)
    : LivingEntity(Config::BOSS_MAX_HEALTH)
{
    m_hitbox.setSize(sf::Vector2f(Config::BOSS_HITBOX_WIDTH, Config::BOSS_HITBOX_HEIGHT));
    m_hitbox.setOrigin(Config::BOSS_HITBOX_WIDTH / 2.f, Config::BOSS_HITBOX_HEIGHT / 2.f);
    m_hitbox.setFillColor(sf::Color::Transparent);
    m_hitbox.setOutlineColor(sf::Color::Red);
    m_hitbox.setOutlineThickness(1.f);

    m_sprite.setScale(Config::BOSS_SPRITE_SCALE, Config::BOSS_SPRITE_SCALE);
    m_sprite.setOrigin(Config::BOSS_SPRITE_ORIGIN_X, Config::BOSS_SPRITE_ORIGIN_Y);

    m_shield.setRadius(Config::BOSS_SHIELD_RADIUS);
    m_shield.setOrigin(Config::BOSS_SHIELD_RADIUS, Config::BOSS_SHIELD_RADIUS);
    m_shield.setScale(1.f, Config::BOSS_SHIELD_Y_SCALE);
    m_shield.setFillColor(sf::Color::Transparent);
    m_shield.setOutlineThickness(Config::BOSS_SHIELD_OUTLINE);

    m_laserBeam.setSize(sf::Vector2f(Config::BOSS_LASER_LENGTH, Config::BOSS_LASER_THICKNESS));
    m_laserBeam.setOrigin(0.f, Config::BOSS_LASER_THICKNESS / 2.f);
    m_laserBeam.setFillColor(Config::BOSS_LASER_COLOR);

    m_laserGlow.setSize(sf::Vector2f(Config::BOSS_LASER_LENGTH,
                                     Config::BOSS_LASER_GLOW_THICKNESS));
    m_laserGlow.setOrigin(0.f, Config::BOSS_LASER_GLOW_THICKNESS / 2.f);
    m_laserGlow.setFillColor(Config::BOSS_LASER_GLOW_COLOR);

    m_coreMarker.setRadius(Config::BOSS_CORE_MARKER_RADIUS);
    m_coreMarker.setOrigin(Config::BOSS_CORE_MARKER_RADIUS,
                           Config::BOSS_CORE_MARKER_RADIUS);
    m_coreMarker.setFillColor(sf::Color::Transparent);
    m_coreMarker.setOutlineColor(Config::BOSS_CORE_MARKER_COLOR);
    m_coreMarker.setOutlineThickness(2.f);

    m_properties.SetSfString("name",
                             StringUtils::ToSfStringFromUtf8("Бронированный Командир"));
    m_properties.SetInt("access_level", 1);

    SetFeetPosition(feetPosition);
    LoadClips();
    SetPhase(Phase::One);
    StartIdle();
}

void Boss::LoadClips()
{
    const std::string jsonPath = "../assets/animations/boss/animations.json";
    const std::string json = ReadTextFile(jsonPath);
    if (json.empty())
    {
        std::cerr << "Ошибка: Не удалось загрузить " << jsonPath << std::endl;
    }

    for (const BossClipDefinition& definition : BOSS_CLIPS)
    {
        Clip clip;
        clip.frames = definition.frames;
        clip.fps = definition.fps;
        clip.loop = definition.loop;
        clip.pixelsPerCycle = definition.pixelsPerCycle;

        const std::string path =
            std::string("../assets/animations/boss/") + definition.name + ".png";

        if (!clip.texture.loadFromFile(path))
        {
            std::cerr << "Ошибка: Не удалось загрузить " << path << std::endl;
        }
        clip.texture.setSmooth(false);

        std::string animationObject;
        if (!json.empty() &&
            FindAnimationObject(json, definition.name, animationObject))
        {
            for (const ParsedSpawnPoint& parsed : ParseSpawnPoints(animationObject))
            {
                SpawnPoint point;
                point.frame = parsed.frame;
                point.position = sf::Vector2f(parsed.x, parsed.y);
                clip.spawnPoints.push_back(point);
            }
        }

        m_clips.emplace(definition.name, std::move(clip));
    }
}

void Boss::SetFeetPosition(sf::Vector2f feetPosition)
{
    m_feetPosition = feetPosition;
    m_hitbox.setPosition(m_feetPosition.x,
                         m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT / 2.f);
    UpdateSpriteTransform();
}

void Boss::SetPatrolBounds(float minX, float maxX)
{
    if (maxX <= minX)
    {
        m_patrolMinX = 0.f;
        m_patrolMaxX = 0.f;
        return;
    }

    m_patrolMinX = minX;
    m_patrolMaxX = maxX;
}

void Boss::SetPhase(Phase phase)
{
    if (m_phase == phase && !m_currentClip.empty())
    {
        return;
    }

    m_phase = phase;

    if (m_behaviour == Behaviour::Walk)
    {
        PlayAnimation(GetWalkClipName());
    }
    else
    {
        PlayAnimation(GetIdleClipName());
    }
}

void Boss::Update(const GameContext& ctx)
{
    if (m_isDead)
    {
        UpdateAnimation(ctx.dt);
        UpdateSpriteTransform();
        return;
    }

    if (m_isPlayerControlled)
    {
        UpdatePlayerControlled(ctx);
        UpdateAnimation(ctx.dt);
        UpdateAnimationSpawns(ctx);
        UpdateShieldVisual(ctx.dt);
        UpdateCoreMarker(ctx.dt);
        UpdateSpriteTransform();
        return;
    }

    UpdateSequence(ctx.dt);

    if (m_sequence == Sequence::None)
    {
        UpdateAttack(ctx);

        if (m_sequence == Sequence::None && m_attack == Attack::None)
        {
            UpdateBehaviour(ctx);
        }
    }

    UpdateAnimation(ctx.dt);
    UpdateAnimationSpawns(ctx);
    UpdateShieldVisual(ctx.dt);
    UpdateCoreMarker(ctx.dt);
    UpdateSpriteTransform();
}

void Boss::UpdateSequence(float dt)
{
    if (m_sequence == Sequence::None)
    {
        return;
    }

    m_sequenceTimer -= dt;
    if (m_sequenceTimer > 0.f)
    {
        return;
    }

    switch (m_sequence)
    {
        case Sequence::ShieldHit:
            m_sequence = Sequence::None;
            StartIdle();
            break;
        case Sequence::ShieldBreak:
            m_sequence = Sequence::Stagger;
            m_sequenceTimer = Config::BOSS_STAGGER_TIME;
            PlayAnimation("stagger", true);
            break;
        case Sequence::Stagger:
            m_sequence = Sequence::PhaseTransition;
            m_sequenceTimer = Config::BOSS_PHASE_TRANSITION_TIME;
            PlayAnimation("phase_transition", true);
            break;
        case Sequence::PhaseTransition:
            m_sequence = Sequence::None;
            SetPhase(Phase::Two);
            StartIdle();
            break;
        case Sequence::Overheat:
            m_sequence = Sequence::CoreStagger;
            m_sequenceTimer = Config::BOSS_CORE_STAGGER_TIME;
            PlayAnimation("stagger", true);
            break;
        case Sequence::CoreStagger:
            m_sequence = Sequence::CoreExpose;
            m_sequenceTimer = Config::BOSS_CORE_WINDOW_TIME;
            PlayAnimation("core_expose", true);
            break;
        case Sequence::CoreExpose:
            m_sequence = Sequence::CoreClose;
            m_sequenceTimer = Config::BOSS_CORE_CLOSE_TIME;
            PlayAnimation("core_close", true);
            break;
        case Sequence::CoreClose:
            m_sequence = Sequence::None;
            ResetAttackCooldown();
            StartIdle();
            break;
        case Sequence::CoreHit:
            m_sequence = Sequence::None;
            m_possessed = true;
            m_autonomous = false;
            SetPlayerControlled(true);
            SetPhase(Phase::Three);
            PlayAnimation("idle_phase3", true);
            break;
        case Sequence::None:
        default:
            break;
    }
}

void Boss::UpdateShieldVisual(float dt)
{
    if (m_shieldFlashTimer > 0.f)
    {
        m_shieldFlashTimer -= dt;
    }

    if (!m_shieldActive)
    {
        return;
    }

    m_shieldPulse += dt;

    sf::Color color = Config::BOSS_SHIELD_COLOR;
    if (m_sequence == Sequence::ShieldHit || m_shieldFlashTimer > 0.f)
    {
        color = sf::Color(235, 250, 255);
    }

    color.a = static_cast<sf::Uint8>(140.f +
        std::sin(m_shieldPulse * 8.f) * 35.f);
    m_shield.setOutlineColor(color);
    m_shield.setPosition(m_feetPosition.x,
                         m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT / 2.f);
}

void Boss::UpdatePlayerControlled(const GameContext& ctx)
{
    const float dt = ctx.dt;

    if (m_playerRocketCooldown > 0.f)
    {
        m_playerRocketCooldown -= dt;
    }

    if (m_playerRocketLock > 0.f)
    {
        m_playerRocketLock -= dt;
        if (m_playerRocketLock <= 0.f)
        {
            m_playerRocketFiring = false;
        }
    }

    if (m_playerOverheatTimer > 0.f)
    {
        m_playerOverheatTimer -= dt;
        m_playerHeat = std::max(0.f,
            m_playerHeat - Config::BOSS_FINAL_HEAT_COOL_RATE * dt);

        if (m_playerOverheatTimer <= 0.f)
        {
            m_playerHeat = 0.f;
            PlayAnimation("idle_phase3", true);
        }
        return;
    }

    m_lookDir = ctx.mousePos.x >= m_feetPosition.x ? 1 : -1;

    bool moving = false;
    if (m_playerRocketLock <= 0.f && !m_playerLaserActive)
    {
        int moveDir = 0;
        bool left = GameKeyboard::IsLeftKeyPressed();
        bool right = GameKeyboard::IsRightKeyPressed();

        if (left != right)
        {
            moveDir = left ? -1 : 1;
        }

        if (moveDir != 0)
        {
            float mapWidth = ctx.levelMap != nullptr
                ? ctx.levelMap->GetWidthInPixels()
                : 99999.f;
            float nextX = m_feetPosition.x + static_cast<float>(moveDir) *
                          Config::BOSS_FINAL_WALK_SPEED * dt;
            m_feetPosition.x = std::clamp(nextX, 128.f, mapWidth - 128.f);
            m_hitbox.setPosition(m_feetPosition.x,
                m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT / 2.f);
            moving = true;
        }
    }

    if (GameKeyboard::IsShootKeyPressed() && m_playerRocketLock <= 0.f)
    {
        if (!m_playerLaserActive)
        {
            StartPlayerLaser(ctx);
        }

        UpdatePlayerLaserAim(ctx);
        m_playerHeat += Config::BOSS_FINAL_LASER_HEAT_RATE * dt;

        if (m_playerHeat >= 100.f)
        {
            m_playerHeat = 100.f;
            StopPlayerLaser();
            m_playerOverheatTimer = Config::BOSS_FINAL_OVERHEAT_TIME;
            PlayAnimation("overheat", true);
            return;
        }
    }
    else if (m_playerLaserActive)
    {
        StopPlayerLaser();
    }

    if (!m_playerLaserActive && m_playerRocketLock <= 0.f)
    {
        m_playerHeat = std::max(0.f,
            m_playerHeat - Config::BOSS_FINAL_HEAT_COOL_RATE * dt);

        if (GameKeyboard::IsEjectKeyPressed() &&
            m_playerRocketCooldown <= 0.f &&
            m_playerHeat + 20.f < 100.f)
        {
            FirePlayerRockets(ctx);
            m_playerRocketCooldown = Config::BOSS_FINAL_ROCKET_COOLDOWN;
            m_playerRocketLock = Config::BOSS_ROCKET_ATTACK_TIME;
            m_playerHeat = std::min(100.f, m_playerHeat + 20.f);
            PlayAnimation("rocket_launch", true);

            if (m_playerHeat >= 100.f)
            {
                m_playerOverheatTimer = Config::BOSS_FINAL_OVERHEAT_TIME;
                PlayAnimation("overheat", true);
            }
            return;
        }
    }

    if (m_playerLaserActive)
    {
        PlayAnimation("laser_fire");
    }
    else if (m_playerRocketLock > 0.f)
    {
        PlayAnimation("rocket_launch");
    }
    else if (moving)
    {
        PlayAnimation("walk_phase3");
    }
    else
    {
        PlayAnimation("idle_phase3");
    }
}

void Boss::UpdatePlayerLaserAim(const GameContext& ctx)
{
    m_lookDir = ctx.mousePos.x >= m_feetPosition.x ? 1 : -1;
    m_laserOrigin = GetAttackOrigin();

    sf::Vector2f toMouse = ctx.mousePos - m_laserOrigin;
    if (std::hypot(toMouse.x, toMouse.y) < 0.001f)
    {
        return;
    }

    m_laserAngleRad = std::atan2(toMouse.y, toMouse.x);
    m_laserLength = ComputeLaserLength(ctx);
    UpdateLaserBeam();
}

void Boss::StartPlayerLaser(const GameContext& ctx)
{
    m_playerLaserActive = true;
    PlayAnimation("laser_fire", true);
    UpdatePlayerLaserAim(ctx);
}

void Boss::StopPlayerLaser()
{
    m_playerLaserActive = false;
}

void Boss::FirePlayerRockets(const GameContext& ctx)
{
    (void)ctx;
    auto clipIt = m_clips.find("rocket_launch");
    if (clipIt == m_clips.end())
    {
        return;
    }

    m_spawnPointsFired.assign(clipIt->second.spawnPoints.size(), false);
    m_playerRocketFiring = true;
}

void Boss::FirePlayerRocketFromSpawnPoint(const SpawnPoint& point,
                                          const GameContext& ctx)
{
    if (ctx.bullets == nullptr)
    {
        return;
    }

    sf::Vector2f origin = SpawnPointToWorld(point);
    sf::Vector2f direction = ctx.mousePos - origin;
    if (std::hypot(direction.x, direction.y) < 0.001f)
    {
        return;
    }

    ctx.bullets->SpawnRocket(origin,
                             direction,
                             Config::BOSS_FINAL_ROCKET_DAMAGE,
                             true,
                             nullptr,
                             Config::BOSS_FINAL_ROCKET_SPEED,
                             0.f,
                             Config::BOSS_FINAL_ROCKET_LIFETIME);
}

void Boss::StopPlayerAttacks()
{
    m_playerLaserActive = false;
    m_playerRocketFiring = false;
    m_playerRocketLock = 0.f;
    m_playerOverheatTimer = 0.f;
    m_playerHeat = 0.f;
}

void Boss::Die()
{
    m_isDead = true;
    m_isPlayerControlled = false;
    m_autonomous = false;
    StopPlayerAttacks();
    PlayAnimation("death", true);
}

void Boss::UpdateAttack(const GameContext& ctx)
{
    if (m_attack == Attack::None)
    {
        if (!m_autonomous || ctx.playerAvatar == nullptr || ctx.playerAvatar->IsDead())
        {
            return;
        }

        m_attackCooldown -= ctx.dt;
        if (m_attackCooldown > 0.f)
        {
            return;
        }

        switch (m_nextAttackIndex % 3)
        {
            case 0:
                StartRocketAttack(ctx);
                break;
            case 1:
                StartFireAttack(ctx);
                break;
            case 2:
                StartLaserAttack(ctx);
                break;
            default:
                break;
        }

        ++m_nextAttackIndex;
        return;
    }

    m_attackTimer -= ctx.dt;

    switch (m_attack)
    {
        case Attack::Rocket:
            if (m_attackTimer <= 0.f)
            {
                FinishAttack();
            }
            break;
        case Attack::Fire:
            if (m_attackTimer <= 0.f)
            {
                FinishAttack();
            }
            break;
        case Attack::LaserCharge:
            UpdateLaserAim(ctx);

            if (m_attackTimer <= 0.f)
            {
                m_attack = Attack::LaserFire;
                m_attackTimer = Config::BOSS_LASER_FIRE_TIME;
                PlayAnimation("laser_fire", true);
                UpdateLaserBeam();
            }
            break;
        case Attack::LaserFire:
            if (m_attackTimer <= 0.f)
            {
                m_attack = Attack::LaserRecover;
                m_attackTimer = Config::BOSS_LASER_RECOVER_TIME;
                PlayAnimation("laser_recover", true);
            }
            break;
        case Attack::LaserRecover:
            if (m_attackTimer <= 0.f)
            {
                FinishAttack();
            }
            break;
        case Attack::None:
        default:
            break;
    }
}

void Boss::FinishAttack()
{
    m_attack = Attack::None;
    m_attackTimer = 0.f;
    m_spawnPointsFired.clear();
    m_lastSpawnFrame = -1;

    if (m_phase == Phase::Two && !m_possessed)
    {
        StartCoreExposure();
    }
    else
    {
        ResetAttackCooldown();
        StartIdle();
    }
}

void Boss::StartCoreExposure()
{
    if (m_phase != Phase::Two || m_possessed)
    {
        return;
    }

    CancelAttack();
    m_sequence = Sequence::Overheat;
    m_sequenceTimer = Config::BOSS_CORE_OVERHEAT_TIME;
    PlayAnimation("overheat", true);
}

void Boss::OnCoreHit()
{
    if (!IsCoreExposed())
    {
        return;
    }

    CancelAttack();
    m_sequence = Sequence::CoreHit;
    m_sequenceTimer = Config::BOSS_CORE_HIT_TIME;
    PlayAnimation("core_hit", true);
}

bool Boss::IsCoreExposed() const
{
    return m_sequence == Sequence::CoreExpose;
}

sf::FloatRect Boss::GetCoreBounds() const
{
    SpawnPoint corePoint;
    corePoint.position = sf::Vector2f(Config::BOSS_CORE_LOCAL_X,
                                       Config::BOSS_CORE_LOCAL_Y);
    sf::Vector2f center = SpawnPointToWorld(corePoint);

    return sf::FloatRect(center.x - Config::BOSS_CORE_HITBOX_SIZE / 2.f,
                         center.y - Config::BOSS_CORE_HITBOX_SIZE / 2.f,
                         Config::BOSS_CORE_HITBOX_SIZE,
                         Config::BOSS_CORE_HITBOX_SIZE);
}

void Boss::UpdateCoreMarker(float dt)
{
    if (!IsCoreExposed())
    {
        return;
    }

    m_corePulse += dt;

    sf::FloatRect bounds = GetCoreBounds();
    float pulse = 1.f + std::sin(m_corePulse * 9.f) * 0.18f;

    m_coreMarker.setPosition(bounds.left + bounds.width / 2.f,
                             bounds.top + bounds.height / 2.f);
    m_coreMarker.setScale(pulse, pulse);

    sf::Color color = Config::BOSS_CORE_MARKER_COLOR;
    color.a = static_cast<sf::Uint8>(170.f +
        std::sin(m_corePulse * 9.f) * 60.f);
    m_coreMarker.setOutlineColor(color);
}

void Boss::StartRocketAttack(const GameContext& ctx)
{
    if (ctx.playerAvatar == nullptr || ctx.playerAvatar->IsDead())
    {
        return;
    }

    sf::Vector2f target = GetTargetCenter(ctx);
    m_lookDir = target.x >= m_feetPosition.x ? 1 : -1;
    m_attack = Attack::Rocket;
    m_attackTimer = Config::BOSS_ROCKET_ATTACK_TIME;
    m_spawnPointsFired.clear();

    auto clipIt = m_clips.find("rocket_launch");
    if (clipIt != m_clips.end())
    {
        m_spawnPointsFired.assign(clipIt->second.spawnPoints.size(), false);
    }

    PlayAnimation("rocket_launch", true);
}

void Boss::StartFireAttack(const GameContext& ctx)
{
    if (ctx.playerAvatar == nullptr || ctx.playerAvatar->IsDead())
    {
        return;
    }

    sf::Vector2f target = GetTargetCenter(ctx);
    m_lookDir = target.x >= m_feetPosition.x ? 1 : -1;
    m_attack = Attack::Fire;
    m_attackTimer = Config::BOSS_FIRE_ATTACK_TIME;
    m_lastSpawnFrame = -1;
    PlayAnimation("fire", true);
}

void Boss::StartLaserAttack(const GameContext& ctx)
{
    if (ctx.playerAvatar == nullptr || ctx.playerAvatar->IsDead())
    {
        return;
    }

    sf::Vector2f target = GetTargetCenter(ctx);
    m_lookDir = target.x >= m_feetPosition.x ? 1 : -1;
    m_attack = Attack::LaserCharge;
    m_attackTimer = Config::BOSS_LASER_CHARGE_TIME;
    m_laserOrigin = GetAttackOrigin();
    PlayAnimation("laser_charge", true);
    UpdateLaserAim(ctx);
}

void Boss::FireRocketFromSpawnPoint(const SpawnPoint& point,
                                   const GameContext& ctx)
{
    if (ctx.bullets == nullptr || ctx.playerAvatar == nullptr ||
        ctx.playerAvatar->IsDead())
    {
        return;
    }

    sf::Vector2f origin = SpawnPointToWorld(point);
    sf::Vector2f direction = GetTargetCenter(ctx) - origin;
    if (std::hypot(direction.x, direction.y) < 0.001f)
    {
        return;
    }

    ctx.bullets->SpawnRocket(origin,
                             direction,
                             Config::BOSS_ROCKET_DAMAGE,
                             false,
                             ctx.playerAvatar,
                             Config::BOSS_ROCKET_SPEED,
                             Config::BOSS_ROCKET_TURN_RATE_DEG,
                             Config::BOSS_ROCKET_LIFETIME);
}

void Boss::FireBulletFromSpawnPoint(const SpawnPoint& point,
                                   const GameContext& ctx)
{
    if (ctx.bullets == nullptr || ctx.playerAvatar == nullptr ||
        ctx.playerAvatar->IsDead())
    {
        return;
    }

    sf::Vector2f origin = SpawnPointToWorld(point);
    sf::Vector2f direction = GetTargetCenter(ctx) - origin;
    if (std::hypot(direction.x, direction.y) < 0.001f)
    {
        return;
    }

    ctx.bullets->Spawn(origin, direction, Config::BOSS_FIRE_BULLET_DAMAGE, false);
}

void Boss::UpdateAnimationSpawns(const GameContext& ctx)
{
    auto clipIt = m_clips.find(m_currentClip);
    if (clipIt == m_clips.end())
    {
        return;
    }

    const std::vector<SpawnPoint>& points = clipIt->second.spawnPoints;

    if (m_playerRocketFiring && m_currentClip == "rocket_launch")
    {
        if (m_spawnPointsFired.size() != points.size())
        {
            m_spawnPointsFired.assign(points.size(), false);
        }

        for (std::size_t i = 0; i < points.size(); ++i)
        {
            if (m_spawnPointsFired[i] || points[i].frame < 0 ||
                m_frameIndex < points[i].frame)
            {
                continue;
            }

            FirePlayerRocketFromSpawnPoint(points[i], ctx);
            m_spawnPointsFired[i] = true;
        }
        return;
    }

    if (m_attack == Attack::Rocket && m_currentClip == "rocket_launch")
    {
        if (m_spawnPointsFired.size() != points.size())
        {
            m_spawnPointsFired.assign(points.size(), false);
        }

        for (std::size_t i = 0; i < points.size(); ++i)
        {
            if (m_spawnPointsFired[i] || points[i].frame < 0 ||
                m_frameIndex < points[i].frame)
            {
                continue;
            }

            FireRocketFromSpawnPoint(points[i], ctx);
            m_spawnPointsFired[i] = true;
        }
        return;
    }

    if (m_attack == Attack::Fire && m_currentClip == "fire")
    {
        if (m_frameIndex == m_lastSpawnFrame)
        {
            return;
        }

        m_lastSpawnFrame = m_frameIndex;

        for (const SpawnPoint& point : points)
        {
            if (point.frame == m_frameIndex)
            {
                FireBulletFromSpawnPoint(point, ctx);
            }
        }
    }
}

void Boss::UpdateLaserAim(const GameContext& ctx)
{
    if (ctx.playerAvatar == nullptr || ctx.playerAvatar->IsDead())
    {
        return;
    }

    m_laserOrigin = GetAttackOrigin();
    sf::Vector2f target = GetTargetCenter(ctx);
    sf::Vector2f toTarget = target - m_laserOrigin;

    m_laserAngleRad = std::atan2(toTarget.y, toTarget.x);
    m_laserLength = ComputeLaserLength(ctx);
    UpdateLaserBeam();
}

void Boss::UpdateLaserBeam()
{
    const float angleDeg = m_laserAngleRad * Config::RAD_TO_DEG;

    m_laserBeam.setSize(sf::Vector2f(m_laserLength, Config::BOSS_LASER_THICKNESS));
    m_laserBeam.setOrigin(0.f, Config::BOSS_LASER_THICKNESS / 2.f);
    m_laserBeam.setPosition(m_laserOrigin);
    m_laserBeam.setRotation(angleDeg);

    m_laserGlow.setSize(sf::Vector2f(m_laserLength,
                                     Config::BOSS_LASER_GLOW_THICKNESS));
    m_laserGlow.setOrigin(0.f, Config::BOSS_LASER_GLOW_THICKNESS / 2.f);
    m_laserGlow.setPosition(m_laserOrigin);
    m_laserGlow.setRotation(angleDeg);
}

float Boss::ComputeLaserLength(const GameContext& ctx) const
{
    if (ctx.levelMap == nullptr)
    {
        return Config::BOSS_LASER_LENGTH;
    }

    const float step = 8.f;
    const float mapWidth = ctx.levelMap->GetWidthInPixels();
    const float mapHeight = ctx.levelMap->GetHeightInPixels();
    const float tileSize = static_cast<float>(ctx.levelMap->GetTileSize());
    const float cosA = std::cos(m_laserAngleRad);
    const float sinA = std::sin(m_laserAngleRad);

    for (float distance = step; distance < Config::BOSS_LASER_LENGTH; distance += step)
    {
        float x = m_laserOrigin.x + cosA * distance;
        float y = m_laserOrigin.y + sinA * distance;

        if (x < 0.f || y < 0.f || x >= mapWidth || y >= mapHeight)
        {
            return distance;
        }

        int tx = static_cast<int>(std::floor(x / tileSize));
        int ty = static_cast<int>(std::floor(y / tileSize));

        if (ctx.levelMap->IsSolid(tx, ty, Config::EntityType::Bullet))
        {
            return distance;
        }
    }

    return Config::BOSS_LASER_LENGTH;
}

sf::Vector2f Boss::GetTargetCenter(const GameContext& ctx) const
{
    if (ctx.playerAvatar == nullptr)
    {
        return m_feetPosition;
    }

    sf::FloatRect bounds = ctx.playerAvatar->GetBounds();
    return sf::Vector2f(bounds.left + bounds.width / 2.f,
                        bounds.top + bounds.height / 2.f);
}

sf::Vector2f Boss::GetAttackOrigin() const
{
    auto clipIt = m_clips.find("laser_fire");
    if (clipIt != m_clips.end() && !clipIt->second.spawnPoints.empty())
    {
        return SpawnPointToWorld(clipIt->second.spawnPoints.front());
    }

    return sf::Vector2f(m_feetPosition.x + static_cast<float>(m_lookDir) * 36.f,
                        m_feetPosition.y - 82.f);
}

sf::Vector2f Boss::SpawnPointToWorld(const SpawnPoint& point) const
{
    const float scaleX = static_cast<float>(m_lookDir) * Config::BOSS_SPRITE_SCALE;
    const float scaleY = Config::BOSS_SPRITE_SCALE;

    return sf::Vector2f(
        m_feetPosition.x +
            (point.position.x - Config::BOSS_SPRITE_ORIGIN_X) * scaleX,
        m_feetPosition.y +
            (point.position.y - Config::BOSS_SPRITE_ORIGIN_Y) * scaleY);
}

void Boss::CancelAttack()
{
    m_attack = Attack::None;
    m_attackTimer = 0.f;
    m_spawnPointsFired.clear();
    m_lastSpawnFrame = -1;
}

void Boss::ResetAttackCooldown()
{
    m_attackCooldown = RandomUtils::Float(Config::BOSS_ATTACK_COOLDOWN_MIN,
                                         Config::BOSS_ATTACK_COOLDOWN_MAX);
}

bool Boss::IsLaserActive() const
{
    return m_attack == Attack::LaserFire;
}

bool Boss::LaserHits(const sf::FloatRect& bounds) const
{
    if (!IsLaserActive() && !IsPlayerLaserActive())
    {
        return false;
    }

    sf::Vector2f center(bounds.left + bounds.width / 2.f,
                        bounds.top + bounds.height / 2.f);
    sf::Vector2f relative = center - m_laserOrigin;

    float cosA = std::cos(m_laserAngleRad);
    float sinA = std::sin(m_laserAngleRad);
    float along = relative.x * cosA + relative.y * sinA;
    float perpendicular = std::abs(-relative.x * sinA + relative.y * cosA);

    if (along < 0.f || along > m_laserLength)
    {
        return false;
    }

    float halfWidth = Config::BOSS_LASER_THICKNESS / 2.f +
                      std::max(bounds.width, bounds.height) / 2.f;
    return perpendicular <= halfWidth;
}

void Boss::TakeDamage(float amount)
{
    if (m_isDead)
    {
        return;
    }

    if (m_shieldActive)
    {
        OnShieldHit();
        return;
    }

    LivingEntity::TakeDamage(amount);
}

void Boss::OnShieldHit()
{
    if (!m_shieldActive || m_isDead)
    {
        return;
    }

    m_shieldFlashTimer = Config::BOSS_SHIELD_HIT_TIME;

    if (m_attack != Attack::None ||
        m_sequence == Sequence::ShieldBreak ||
        m_sequence == Sequence::Stagger ||
        m_sequence == Sequence::PhaseTransition)
    {
        return;
    }

    m_sequence = Sequence::ShieldHit;
    m_sequenceTimer = Config::BOSS_SHIELD_HIT_TIME;
    PlayAnimation("shield_hit", true);
}

void Boss::OnGeneratorsDestroyed()
{
    if (!m_shieldActive)
    {
        return;
    }

    CancelAttack();
    m_shieldActive = false;
    m_sequence = Sequence::ShieldBreak;
    m_sequenceTimer = Config::BOSS_SHIELD_OFF_TIME;
    PlayAnimation("shield_off", true);
}

void Boss::UpdateBehaviour(const GameContext& ctx)
{
    if (!m_autonomous || ctx.levelMap == nullptr)
    {
        return;
    }

    if (m_patrolMaxX <= m_patrolMinX)
    {
        const float mapWidth = ctx.levelMap->GetWidthInPixels();
        SetPatrolBounds(mapWidth * 0.12f, mapWidth * 0.88f);
    }

    m_stateTimer -= ctx.dt;

    if (m_behaviour == Behaviour::Idle)
    {
        if (m_stateTimer <= 0.f)
        {
            StartWalking(ctx);
        }
        return;
    }

    float nextX = m_feetPosition.x + static_cast<float>(m_lookDir) * GetWalkSpeed() * ctx.dt;

    if (nextX <= m_patrolMinX || nextX >= m_patrolMaxX ||
        IsBlockedAhead(ctx, m_lookDir) || m_stateTimer <= 0.f)
    {
        StartIdle();
        return;
    }

    m_feetPosition.x = nextX;
    m_hitbox.setPosition(m_feetPosition.x,
                         m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT / 2.f);
}

void Boss::StartIdle()
{
    m_behaviour = Behaviour::Idle;
    m_stateTimer = RandomUtils::Float(Config::BOSS_IDLE_TIME_MIN,
                                      Config::BOSS_IDLE_TIME_MAX);
    PlayAnimation(GetIdleClipName());
}

void Boss::StartWalking(const GameContext& ctx)
{
    int direction = m_lookDir;

    if (m_feetPosition.x <= m_patrolMinX + 1.f)
    {
        direction = 1;
    }
    else if (m_feetPosition.x >= m_patrolMaxX - 1.f)
    {
        direction = -1;
    }
    else if (RandomUtils::Int(0, 2) == 0)
    {
        direction = -direction;
    }

    if (IsBlockedAhead(ctx, direction))
    {
        direction = -direction;
    }

    if (IsBlockedAhead(ctx, direction))
    {
        StartIdle();
        return;
    }

    m_lookDir = direction;
    m_behaviour = Behaviour::Walk;
    m_stateTimer = RandomUtils::Float(Config::BOSS_WALK_TIME_MIN,
                                      Config::BOSS_WALK_TIME_MAX);
    PlayAnimation(GetWalkClipName());
}

bool Boss::IsBlockedAhead(const GameContext& ctx, int direction) const
{
    if (ctx.levelMap == nullptr)
    {
        return false;
    }

    sf::FloatRect bounds = m_hitbox.getGlobalBounds();
    float aheadX = direction > 0 ? bounds.left + bounds.width + 4.f
                                 : bounds.left - 4.f;

    const float tileSize = static_cast<float>(ctx.levelMap->GetTileSize());
    const float sampleYs[] = {
        m_feetPosition.y - 12.f,
        m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT * 0.5f,
        m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT + 12.f
    };

    for (float y : sampleYs)
    {
        int tx = static_cast<int>(std::floor(aheadX / tileSize));
        int ty = static_cast<int>(std::floor(y / tileSize));

        if (ctx.levelMap->IsSolid(tx, ty, Config::EntityType::Human))
        {
            return true;
        }
    }

    return false;
}

float Boss::GetWalkSpeed() const
{
    switch (m_phase)
    {
        case Phase::Two:
            return Config::BOSS_WALK_SPEED_PHASE2;
        case Phase::Three:
            return Config::BOSS_WALK_SPEED_PHASE3;
        case Phase::One:
        default:
            return Config::BOSS_WALK_SPEED_PHASE1;
    }
}

const char* Boss::GetIdleClipName() const
{
    switch (m_phase)
    {
        case Phase::Two:
            return "idle_phase2";
        case Phase::Three:
            return "idle_phase3";
        case Phase::One:
        default:
            return "idle_phase1";
    }
}

const char* Boss::GetWalkClipName() const
{
    switch (m_phase)
    {
        case Phase::Two:
            return "walk_phase2";
        case Phase::Three:
            return "walk_phase3";
        case Phase::One:
        default:
            return "walk_phase1";
    }
}

bool Boss::IsWalkClip(const std::string& name) const
{
    return name.rfind("walk_", 0) == 0;
}

void Boss::PlayAnimation(const std::string& name, bool restart)
{
    auto it = m_clips.find(name);
    if (it == m_clips.end())
    {
        std::cerr << "Ошибка: Неизвестная анимация босса " << name << std::endl;
        return;
    }

    if (!restart && m_currentClip == name)
    {
        return;
    }

    m_currentClip = name;
    m_frameIndex = 0;
    m_frameTimer = 0.f;
    m_sprite.setTexture(it->second.texture, true);
    ApplyFrame();
}

void Boss::UpdateAnimation(float dt)
{
    auto it = m_clips.find(m_currentClip);
    if (it == m_clips.end())
    {
        return;
    }

    const Clip& clip = it->second;

    if (clip.frames <= 1)
    {
        m_frameIndex = 0;
        ApplyFrame();
        return;
    }

    float frameTime = 1.f / clip.fps;
    if (IsWalkClip(m_currentClip))
    {
        frameTime /= Config::BOSS_WALK_ANIM_TIME_SCALE;
    }

    m_frameTimer += dt;

    while (m_frameTimer >= frameTime)
    {
        m_frameTimer -= frameTime;

        if (m_frameIndex + 1 < clip.frames)
        {
            ++m_frameIndex;
            continue;
        }

        if (clip.loop)
        {
            m_frameIndex = 0;
        }
        else
        {
            m_frameIndex = clip.frames - 1;
            m_frameTimer = 0.f;
            break;
        }
    }

    ApplyFrame();
}

void Boss::ApplyFrame()
{
    auto it = m_clips.find(m_currentClip);
    if (it == m_clips.end())
    {
        return;
    }

    m_sprite.setTextureRect(sf::IntRect(m_frameIndex * Config::BOSS_FRAME_WIDTH,
                                        0,
                                        Config::BOSS_FRAME_WIDTH,
                                        Config::BOSS_FRAME_HEIGHT));
}

void Boss::UpdateSpriteTransform()
{
    m_sprite.setScale(m_lookDir < 0 ? -Config::BOSS_SPRITE_SCALE : Config::BOSS_SPRITE_SCALE,
                      Config::BOSS_SPRITE_SCALE);
    m_sprite.setPosition(m_feetPosition);
    m_shield.setPosition(m_feetPosition.x,
                         m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT / 2.f);
}

bool Boss::IsAnimationFinished() const
{
    auto it = m_clips.find(m_currentClip);
    if (it == m_clips.end())
    {
        return true;
    }

    const Clip& clip = it->second;
    return !clip.loop && m_frameIndex >= clip.frames - 1;
}

void Boss::Draw(sf::RenderWindow& window)
{
    window.draw(m_sprite);

    if (m_shieldActive)
    {
        window.draw(m_shield);
    }

    if (IsLaserActive() || IsPlayerLaserActive())
    {
        window.draw(m_laserGlow);
        window.draw(m_laserBeam);
    }

    if (IsCoreExposed())
    {
        window.draw(m_coreMarker);
    }

    if (Entity::AreHitboxesVisible())
    {
        window.draw(m_hitbox);
    }
}
