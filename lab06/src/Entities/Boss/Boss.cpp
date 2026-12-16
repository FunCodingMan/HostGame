#include "Entities/Boss/Boss.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "Core/Map/Map.hpp"
#include "Core/Utils/RandomUtils/RandomUtils.hpp"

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
    : LivingEntity(2000.f)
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

    SetFeetPosition(feetPosition);
    LoadClips();
    SetPhase(Phase::One);
    StartIdle();
}

void Boss::LoadClips()
{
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

    UpdateSequence(ctx.dt);

    if (m_sequence == Sequence::None)
    {
        UpdateBehaviour(ctx);
    }

    UpdateAnimation(ctx.dt);
    UpdateShieldVisual(ctx.dt);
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
        case Sequence::None:
        default:
            break;
    }
}

void Boss::UpdateShieldVisual(float dt)
{
    if (!m_shieldActive)
    {
        return;
    }

    m_shieldPulse += dt;

    sf::Color color = Config::BOSS_SHIELD_COLOR;
    if (m_sequence == Sequence::ShieldHit)
    {
        color = sf::Color(235, 250, 255);
    }

    color.a = static_cast<sf::Uint8>(140.f +
        std::sin(m_shieldPulse * 8.f) * 35.f);
    m_shield.setOutlineColor(color);
    m_shield.setPosition(m_feetPosition.x,
                         m_feetPosition.y - Config::BOSS_HITBOX_HEIGHT / 2.f);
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

    if (m_sequence == Sequence::ShieldBreak ||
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

    if (Entity::AreHitboxesVisible())
    {
        window.draw(m_hitbox);
    }
}
