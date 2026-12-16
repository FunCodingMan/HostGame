#include "Entities/Bullet/BulletManager/BulletManager.hpp"

#include <algorithm>
#include <cmath>

#include "Entities/Entity/Entity.hpp"
#include "Entities/LivingEntity/LivingEntity.hpp"

static constexpr float PI = 3.14159265358979323846f;

BulletManager::BulletManager()
{
    m_shape.setSize(sf::Vector2f(Config::BULLET_LENGTH, Config::BULLET_THICKNESS));
    m_shape.setOrigin(Config::BULLET_LENGTH / 2.f, Config::BULLET_THICKNESS / 2.f);

    m_debugBox.setSize(sf::Vector2f(Config::BULLET_HITBOX_SIZE, Config::BULLET_HITBOX_SIZE));
    m_debugBox.setOrigin(Config::BULLET_HITBOX_SIZE / 2.f, Config::BULLET_HITBOX_SIZE / 2.f);
    m_debugBox.setFillColor(sf::Color::Transparent);
    m_debugBox.setOutlineColor(Config::BULLET_DEBUG_COLOR);
    m_debugBox.setOutlineThickness(1.f);

    m_hasRocketTexture =
        m_rocketTexture.loadFromFile("../assets/animations/rocket/rocket_flight.png");

    if (m_hasRocketTexture)
    {
        m_rocketTexture.setSmooth(false);
        m_rocketSprite.setTexture(m_rocketTexture);
        m_rocketSprite.setOrigin(Config::ROCKET_SPRITE_FRAME_WIDTH / 2.f,
                                 Config::ROCKET_SPRITE_FRAME_HEIGHT / 2.f);
        m_rocketSprite.setScale(Config::ROCKET_SPRITE_SCALE,
                                Config::ROCKET_SPRITE_SCALE);
    }
}

void BulletManager::Spawn(sf::Vector2f origin, sf::Vector2f direction, float damage,
                          bool fromPlayer)
{
    float length = std::hypot(direction.x, direction.y);
    if (length == 0.f)
    {
        return;
    }

    sf::Vector2f unitDir = direction / length;

    for (Bullet &bullet : m_pool)
    {
        if (bullet.active)
        {
            continue;
        }

        bullet.active = true;
        bullet.fromPlayer = fromPlayer;
        bullet.kind = BulletKind::Regular;
        bullet.origin = origin;
        bullet.position = origin;
        bullet.velocity = unitDir * Config::BULLET_SPEED;
        bullet.homingTarget = nullptr;
        bullet.angleDeg = std::atan2(unitDir.y, unitDir.x) * Config::RAD_TO_DEG;
        bullet.damage = damage;
        bullet.speed = Config::BULLET_SPEED;
        bullet.turnRateDeg = 0.f;
        bullet.lifeTimer = Config::BULLET_MAX_LIFETIME;
        bullet.animTimer = 0.f;
        bullet.animFrame = 0;
        return;
    }
}

void BulletManager::SpawnRocket(sf::Vector2f origin,
                                sf::Vector2f direction,
                                float damage,
                                bool fromPlayer,
                                LivingEntity *target,
                                float speed,
                                float turnRateDeg,
                                float lifetime)
{
    float length = std::hypot(direction.x, direction.y);
    if (length == 0.f || speed <= 0.f || lifetime <= 0.f)
    {
        return;
    }

    sf::Vector2f unitDir = direction / length;

    for (Bullet &bullet : m_pool)
    {
        if (bullet.active)
        {
            continue;
        }

        bullet.active = true;
        bullet.fromPlayer = fromPlayer;
        bullet.kind = BulletKind::Rocket;
        bullet.origin = origin;
        bullet.position = origin;
        bullet.velocity = unitDir * speed;
        bullet.homingTarget = target;
        bullet.angleDeg = std::atan2(unitDir.y, unitDir.x) * Config::RAD_TO_DEG;
        bullet.damage = damage;
        bullet.speed = speed;
        bullet.turnRateDeg = turnRateDeg;
        bullet.lifeTimer = lifetime;
        bullet.animTimer = 0.f;
        bullet.animFrame = 0;
        return;
    }
}

void BulletManager::UpdateHoming(Bullet &bullet, float dt)
{
    if (bullet.homingTarget == nullptr)
    {
        return;
    }

    if (bullet.homingTarget->IsDead())
    {
        bullet.homingTarget = nullptr;
        return;
    }

    sf::FloatRect bounds = bullet.homingTarget->GetBounds();
    sf::Vector2f targetCenter(bounds.left + bounds.width / 2.f,
                              bounds.top + bounds.height / 2.f);
    sf::Vector2f toTarget = targetCenter - bullet.position;

    if (std::hypot(toTarget.x, toTarget.y) < 0.001f)
    {
        return;
    }

    float desiredAngle = std::atan2(toTarget.y, toTarget.x);
    float currentAngle = bullet.angleDeg / Config::RAD_TO_DEG;
    float delta = desiredAngle - currentAngle;

    while (delta > PI)
    {
        delta -= 2.f * PI;
    }
    while (delta < -PI)
    {
        delta += 2.f * PI;
    }

    float maxStep = std::max(0.f, bullet.turnRateDeg / Config::RAD_TO_DEG * dt);
    currentAngle += std::clamp(delta, -maxStep, maxStep);
    bullet.angleDeg = currentAngle * Config::RAD_TO_DEG;
    bullet.velocity = sf::Vector2f(std::cos(currentAngle), std::sin(currentAngle)) * bullet.speed;
}

bool BulletManager::IsOutOfMap(sf::Vector2f pos, const Map &map) const
{
    return pos.x < 0.f || pos.x > map.GetWidthInPixels() || pos.y < 0.f ||
           pos.y > map.GetHeightInPixels();
}

std::vector<sf::Vector2i> BulletManager::Update(float dt, Map &map)
{
    std::vector<sf::Vector2i> brokenTiles;
    float tileSize = static_cast<float>(map.GetTileSize());

    for (Bullet &bullet : m_pool)
    {
        if (!bullet.active)
        {
            continue;
        }

        if (bullet.kind == BulletKind::Rocket)
        {
            UpdateHoming(bullet, dt);

            bullet.animTimer += dt;
            while (bullet.animTimer >= Config::ROCKET_SPRITE_FRAME_TIME)
            {
                bullet.animTimer -= Config::ROCKET_SPRITE_FRAME_TIME;
                bullet.animFrame =
                    (bullet.animFrame + 1) % Config::ROCKET_SPRITE_FRAMES;
            }
        }

        bullet.position += bullet.velocity * dt;
        bullet.lifeTimer -= dt;

        if (bullet.lifeTimer <= 0.f || IsOutOfMap(bullet.position, map))
        {
            bullet.active = false;
            continue;
        }

        int tileX = static_cast<int>(std::floor(bullet.position.x / tileSize));
        int tileY = static_cast<int>(std::floor(bullet.position.y / tileSize));

        if (!map.IsSolid(tileX, tileY, Config::EntityType::Bullet))
        {
            continue;
        }

        if (map.IsBreakable(tileX, tileY))
        {
            map.BreakTile(tileX, tileY);
            brokenTiles.emplace_back(tileX, tileY);
        }

        bullet.active = false;
    }

    return brokenTiles;
}

void BulletManager::Draw(sf::RenderWindow &window)
{
    bool showHitboxes = Entity::AreHitboxesVisible();

    for (const Bullet &bullet : m_pool)
    {
        if (!bullet.active)
        {
            continue;
        }

        bool isRocket = bullet.kind == BulletKind::Rocket;
        float length = isRocket ? Config::TURRET_ROCKET_LENGTH : Config::BULLET_LENGTH;
        float thickness = isRocket ? Config::TURRET_ROCKET_THICKNESS
                                   : Config::BULLET_THICKNESS;
        float hitboxSize = isRocket ? Config::TURRET_ROCKET_HITBOX_SIZE
                                    : Config::BULLET_HITBOX_SIZE;

        m_shape.setSize(sf::Vector2f(length, thickness));
        m_shape.setOrigin(length / 2.f, thickness / 2.f);
        m_shape.setPosition(bullet.position);
        m_shape.setRotation(bullet.angleDeg);
        if (isRocket && m_hasRocketTexture)
        {
            m_rocketSprite.setTextureRect(
                sf::IntRect(bullet.animFrame * Config::ROCKET_SPRITE_FRAME_WIDTH,
                            0,
                            Config::ROCKET_SPRITE_FRAME_WIDTH,
                            Config::ROCKET_SPRITE_FRAME_HEIGHT));
            m_rocketSprite.setPosition(bullet.position);
            m_rocketSprite.setRotation(bullet.angleDeg +
                                       Config::ROCKET_SPRITE_ROTATION_OFFSET);
            window.draw(m_rocketSprite);
        }
        else
        {
            m_shape.setFillColor(isRocket
                ? Config::TURRET_ROCKET_COLOR
                : (bullet.fromPlayer ? Config::BULLET_PLAYER_COLOR
                                     : Config::BULLET_ENEMY_COLOR));
            window.draw(m_shape);
        }

        if (showHitboxes)
        {
            m_debugBox.setSize(sf::Vector2f(hitboxSize, hitboxSize));
            m_debugBox.setOrigin(hitboxSize / 2.f, hitboxSize / 2.f);
            m_debugBox.setPosition(bullet.position);
            window.draw(m_debugBox);
        }
    }
}

void BulletManager::Clear()
{
    for (Bullet &bullet : m_pool)
    {
        bullet.active = false;
    }
}

void BulletManager::ForgetTarget(const LivingEntity *target)
{
    for (Bullet &bullet : m_pool)
    {
        if (bullet.active && bullet.homingTarget == target)
        {
            bullet.homingTarget = nullptr;
        }
    }
}

std::array<Bullet, Config::BULLET_POOL_SIZE> &BulletManager::GetBullets()
{
    return m_pool;
}

sf::FloatRect BulletManager::GetBulletBounds(const Bullet &bullet)
{
    float size = bullet.kind == BulletKind::Rocket ? Config::TURRET_ROCKET_HITBOX_SIZE
                                                   : Config::BULLET_HITBOX_SIZE;
    float half = size / 2.f;
    return sf::FloatRect(bullet.position.x - half, bullet.position.y - half, size, size);
}