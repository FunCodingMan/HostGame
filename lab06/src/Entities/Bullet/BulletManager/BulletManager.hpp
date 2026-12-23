#pragma once
#include <array>
#include <vector>

#include <SFML/Graphics.hpp>

#include "Core/Config.hpp"
#include "Core/Map/Map.hpp"

class LivingEntity;

enum class BulletKind
{
    Regular,
    Rocket
};

struct Bullet
{
    bool active = false;
    bool fromPlayer = false;
    BulletKind kind = BulletKind::Regular;
    sf::Vector2f origin{0.f, 0.f};
    sf::Vector2f position{0.f, 0.f};
    sf::Vector2f velocity{0.f, 0.f};
    LivingEntity *homingTarget = nullptr;
    float angleDeg = 0.f;
    float damage = 0.f;
    float speed = Config::BULLET_SPEED;
    float turnRateDeg = 0.f;
    float lifeTimer = 0.f;
    float animTimer = 0.f;
    int animFrame = 0;
};

class BulletManager
{
  public:
    BulletManager();

    void Spawn(sf::Vector2f origin, sf::Vector2f direction, float damage, bool fromPlayer,
               float speed = Config::BULLET_SPEED);
    void SpawnRocket(sf::Vector2f origin,
                     sf::Vector2f direction,
                     float damage,
                     bool fromPlayer,
                     LivingEntity *target,
                     float speed,
                     float turnRateDeg,
                     float lifetime);
    std::vector<sf::Vector2i> Update(float dt, Map &map);
    void Draw(sf::RenderWindow &window);
    void Clear();
    void ForgetTarget(const LivingEntity *target);

    std::array<Bullet, Config::BULLET_POOL_SIZE> &GetBullets();
    static sf::FloatRect GetBulletBounds(const Bullet &bullet);

  private:
    bool IsOutOfMap(sf::Vector2f pos, const Map &map) const;
    static void UpdateHoming(Bullet &bullet, float dt);

    std::array<Bullet, Config::BULLET_POOL_SIZE> m_pool;
    sf::RectangleShape m_shape;
    sf::RectangleShape m_debugBox;
    sf::Texture m_rocketTexture;
    sf::Sprite m_rocketSprite;
    bool m_hasRocketTexture = false;
};