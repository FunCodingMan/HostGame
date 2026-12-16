#include "Entities/Turret/Turret.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "Core/AI/NoiseEvent.hpp"
#include "Core/Sound/SoundManager/SoundManager.hpp"
#include "Core/Utils/Raycast/Raycast.hpp"
#include "Entities/Host/Host.hpp"

Turret::Turret(sf::Vector2f position, float maxHealth) : LivingEntity(maxHealth)
{
    m_hitbox.setSize(sf::Vector2f(Config::TURRET_HITBOX_SIZE, Config::TURRET_HITBOX_SIZE));
    m_hitbox.setOrigin(Config::TURRET_HITBOX_SIZE / 2.f, Config::TURRET_HITBOX_SIZE / 2.f);
    m_hitbox.setPosition(position);
    m_hitbox.setFillColor(sf::Color::Transparent);
    m_hitbox.setOutlineColor(sf::Color::Red);
    m_hitbox.setOutlineThickness(1.f);

    if (!m_baseTexture.loadFromFile("../assets/images/turret_base.png"))
    {
        std::cerr << "Ошибка: Не удалось загрузить ../assets/images/turret_base.png" << std::endl;
    }
    m_baseTexture.setSmooth(false);
    m_base.setTexture(m_baseTexture);
    m_base.setScale(Config::TURRET_SPRITE_SCALE, Config::TURRET_SPRITE_SCALE);
    m_base.setOrigin(m_baseTexture.getSize().x / 2.f, m_baseTexture.getSize().y / 2.f);

    if (!m_launcherTexture.loadFromFile("../assets/images/turret_launcher.png"))
    {
        std::cerr << "Ошибка: Не удалось загрузить ../assets/images/turret_launcher.png" << std::endl;
    }
    m_launcherTexture.setSmooth(false);
    m_launcher.setTexture(m_launcherTexture);
    m_launcher.setScale(Config::TURRET_SPRITE_SCALE, Config::TURRET_SPRITE_SCALE);
    m_launcher.setOrigin(m_launcherTexture.getSize().x / 2.f, m_launcherTexture.getSize().y / 2.f);

    m_lastKnownPos = position;
}

void Turret::Update(const GameContext &ctx)
{
    if (m_isDead)
    {
        return;
    }

    if (m_flashTimer > 0.f)
    {
        m_flashTimer = std::max(0.f, m_flashTimer - ctx.dt);
    }

    if (m_fireTimer > 0.f)
    {
        m_fireTimer = std::max(0.f, m_fireTimer - ctx.dt);
    }

    if (m_memoryTimer > 0.f)
    {
        m_memoryTimer = std::max(0.f, m_memoryTimer - ctx.dt);
    }

    if (m_knownHostileHost != nullptr && m_knownHostileHost->IsDead())
    {
        m_knownHostileHost = nullptr;
    }

    if (m_activeTarget != nullptr && m_activeTarget->IsDead())
    {
        m_activeTarget = nullptr;
    }

    if (!ctx.avatarIsParasite && m_activeTarget != nullptr && m_activeTarget != m_knownHostileHost)
    {
        m_activeTarget = nullptr;
    }

    if (ctx.levelMap == nullptr || ctx.playerAvatar == nullptr)
    {
        return;
    }

    LivingEntity *visibleTarget = nullptr;

    if (m_knownHostileHost != nullptr)
    {
        sf::FloatRect bounds = m_knownHostileHost->GetBounds();
        sf::Vector2f center(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        if (CanSeePoint(*ctx.levelMap, center))
        {
            visibleTarget = m_knownHostileHost;
        }
    }

    if (visibleTarget == nullptr && !ctx.playerAvatar->IsDead() && IsHostileAvatar(ctx))
    {
        sf::FloatRect bounds = ctx.playerAvatar->GetBounds();
        sf::Vector2f center(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        if (CanSeePoint(*ctx.levelMap, center))
        {
            visibleTarget = ctx.playerAvatar;
        }
    }

    if (visibleTarget != nullptr)
    {
        sf::FloatRect bounds = visibleTarget->GetBounds();
        sf::Vector2f center(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
        SetTarget(visibleTarget, center, true);
    }
    else if (m_memoryTimer <= 0.f)
    {
        m_activeTarget = nullptr;
    }

    if (m_activeTarget == nullptr)
    {
        return;
    }

    sf::Vector2f aimPosition = m_lastKnownPos;
    if (!m_activeTarget->IsDead())
    {
        sf::FloatRect bounds = m_activeTarget->GetBounds();
        aimPosition =
            sf::Vector2f(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
    }

    UpdateAim(aimPosition);

    if (m_fireTimer <= 0.f && (visibleTarget != nullptr || m_memoryTimer > 0.f))
    {
        TryFire(ctx);
    }
}

bool Turret::IsHostileAvatar(const GameContext &ctx) const
{
    return ctx.avatarIsParasite ||
           (m_knownHostileHost != nullptr && ctx.playerAvatar == m_knownHostileHost);
}

void Turret::SetTarget(LivingEntity *target, const sf::Vector2f &position, bool resetReaction)
{
    if (target == nullptr)
    {
        return;
    }

    if (m_activeTarget != target)
    {
        m_activeTarget = target;
        if (resetReaction)
        {
            m_fireTimer = std::max(m_fireTimer, Config::TURRET_REACTION_TIME);
        }
    }

    m_lastKnownPos = position;
    m_memoryTimer = Config::TURRET_MEMORY_TIME;
}

void Turret::UpdateAim(const sf::Vector2f &point)
{
    sf::Vector2f direction = point - GetPivotPosition();
    if (std::hypot(direction.x, direction.y) > 0.001f)
    {
        m_aimAngle = std::atan2(direction.y, direction.x) * Config::RAD_TO_DEG;
    }
}

void Turret::TryFire(const GameContext &ctx)
{
    if (ctx.bullets == nullptr || m_activeTarget == nullptr || m_activeTarget->IsDead())
    {
        return;
    }

    sf::Vector2f muzzlePosition = GetMuzzlePosition();
    float radians = m_aimAngle / Config::RAD_TO_DEG;
    sf::Vector2f direction(std::cos(radians), std::sin(radians));

    ctx.bullets->SpawnRocket(muzzlePosition, direction, Config::TURRET_ROCKET_DAMAGE, false,
                             m_activeTarget, Config::TURRET_ROCKET_SPEED,
                             Config::TURRET_ROCKET_TURN_RATE_DEG, Config::TURRET_ROCKET_LIFETIME);

    m_fireTimer = Config::TURRET_FIRE_INTERVAL;

    if (ctx.noises != nullptr)
    {
        ctx.noises->push_back({muzzlePosition, Config::TURRET_GUNSHOT_HEARING_RADIUS,
                               NoiseType::Gunshot, this, false});
    }

    if (ctx.audio != nullptr && ctx.audio->HasSound(Config::SOUND_ID_SHOT_3))
    {
        ctx.audio->PlaySound(Config::SOUND_ID_SHOT_3);
    }
}

bool Turret::CanSeePoint(const Map &map, const sf::Vector2f &point) const
{
    return Raycast::CanSee(map, GetPivotPosition(), point, Config::TURRET_VIEW_RANGE, -1.f,
                           sf::Vector2f(0.f, 0.f));
}

void Turret::OnPossessionWitness(Host *host)
{
    if (m_isDead || host == nullptr || host->IsDead())
    {
        return;
    }

    m_knownHostileHost = host;
    SetTarget(host, host->GetPosition(), true);
}

void Turret::ReceiveReport(Host *host, const sf::Vector2f &position)
{
    if (m_isDead || host == nullptr || host->IsDead())
    {
        return;
    }

    m_knownHostileHost = host;
    SetTarget(host, position, true);
}

void Turret::ReceiveParasiteReport(const sf::Vector2f &position)
{
    if (m_isDead)
    {
        return;
    }

    m_lastKnownPos = position;
    m_memoryTimer = Config::TURRET_MEMORY_TIME;
}

void Turret::ForgetHost(const Host *host)
{
    if (m_knownHostileHost == host)
    {
        m_knownHostileHost = nullptr;
    }

    if (m_activeTarget == host)
    {
        m_activeTarget = nullptr;
        m_memoryTimer = 0.f;
    }
}

void Turret::TakeDamage(float amount)
{
    if (m_isDead)
    {
        return;
    }

    m_flashTimer = Config::TURRET_DAMAGE_FLASH_TIME;
    LivingEntity::TakeDamage(amount);
}

void Turret::Die()
{
    LivingEntity::Die();
    m_activeTarget = nullptr;
    m_knownHostileHost = nullptr;
    m_fireTimer = 0.f;
    m_memoryTimer = 0.f;
}

sf::Vector2f Turret::GetPivotPosition() const
{
    return GetPosition() + sf::Vector2f(0.f, -6.f);
}

sf::Vector2f Turret::GetMuzzlePosition() const
{
    float radians = m_aimAngle / Config::RAD_TO_DEG;
    sf::Vector2f direction(std::cos(radians), std::sin(radians));

    return GetPivotPosition() + direction * Config::TURRET_MUZZLE_DISTANCE;
}

void Turret::DrawBase(sf::RenderWindow &window, bool destroyed)
{
    sf::Color baseColor =
        destroyed ? Config::TURRET_WRECK_COLOR
                  : (m_flashTimer > 0.f ? Config::TURRET_FLASH_COLOR : sf::Color::White);

    m_base.setPosition(GetPosition());
    m_base.setColor(baseColor);
    window.draw(m_base);
}

void Turret::DrawHealthBar(sf::RenderWindow &window)
{
    sf::FloatRect bounds = GetBounds();
    float x = bounds.left + bounds.width / 2.f;
    float y = bounds.top - Config::TURRET_HEALTH_BAR_OFFSET;

    sf::RectangleShape background(
        sf::Vector2f(Config::TURRET_HEALTH_BAR_WIDTH, Config::TURRET_HEALTH_BAR_HEIGHT));
    background.setOrigin(Config::TURRET_HEALTH_BAR_WIDTH / 2.f,
                         Config::TURRET_HEALTH_BAR_HEIGHT / 2.f);
    background.setPosition(x, y);
    background.setFillColor(sf::Color(35, 35, 35, 220));
    background.setOutlineThickness(1.f);
    background.setOutlineColor(sf::Color::Black);
    window.draw(background);

    float ratio = m_maxLife > 0.f ? m_life / m_maxLife : 0.f;
    float fillWidth = Config::TURRET_HEALTH_BAR_WIDTH * std::clamp(ratio, 0.f, 1.f);

    sf::RectangleShape fill(sf::Vector2f(fillWidth, Config::TURRET_HEALTH_BAR_HEIGHT));
    fill.setOrigin(fillWidth / 2.f, Config::TURRET_HEALTH_BAR_HEIGHT / 2.f);
    fill.setPosition(x, y);
    fill.setFillColor(sf::Color(220, 70, 50));
    window.draw(fill);
}

void Turret::Draw(sf::RenderWindow &window)
{
    DrawBase(window, m_isDead);

    float radians = m_aimAngle / Config::RAD_TO_DEG;
    bool aimingLeft = std::cos(radians) < 0.f;

    if (m_isDead)
    {
        m_launcher.setColor(Config::TURRET_WRECK_COLOR);
    }
    else
    {
        m_launcher.setColor(m_flashTimer > 0.f ? Config::TURRET_FLASH_COLOR : sf::Color::White);
    }

    m_launcher.setScale(Config::TURRET_SPRITE_SCALE,
                        aimingLeft ? -Config::TURRET_SPRITE_SCALE : Config::TURRET_SPRITE_SCALE);
    m_launcher.setPosition(GetPivotPosition());
    m_launcher.setRotation(m_aimAngle);
    window.draw(m_launcher);

    if (!m_isDead && m_life < m_maxLife)
    {
        DrawHealthBar(window);
    }

    if (Entity::AreHitboxesVisible())
    {
        window.draw(m_hitbox);
    }
}
