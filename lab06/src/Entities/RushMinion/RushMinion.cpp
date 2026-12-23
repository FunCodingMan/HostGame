#include "Entities/RushMinion/RushMinion.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "Core/GameContext.hpp"
#include "Core/Utils/RandomUtils/RandomUtils.hpp"
#include "Entities/Bullet/BulletManager/BulletManager.hpp"

namespace
{
    const sf::Texture& GetSecurityTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;

        if (!loaded)
        {
            loaded = true;
            if (!texture.loadFromFile("../assets/animations/security.png"))
            {
                std::cerr << "Ошибка: Не удалось загрузить security.png для RushMinion"
                          << std::endl;
            }
            texture.setSmooth(false);
        }

        return texture;
    }

    const sf::Texture& GetMilitaryTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;

        if (!loaded)
        {
            loaded = true;
            if (!texture.loadFromFile("../assets/animations/military.png"))
            {
                std::cerr << "Ошибка: Не удалось загрузить military.png для RushMinion"
                          << std::endl;
            }
            texture.setSmooth(false);
        }

        return texture;
    }

    const sf::Texture& GetGunTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;

        if (!loaded)
        {
            loaded = true;
            if (!texture.loadFromFile("../assets/animations/gun.png"))
            {
                std::cerr << "Ошибка: Не удалось загрузить gun.png для RushMinion"
                          << std::endl;
            }
            texture.setSmooth(false);
        }

        return texture;
    }

    const sf::Texture& GetShotgunTexture()
    {
        static sf::Texture texture;
        static bool loaded = false;

        if (!loaded)
        {
            loaded = true;
            if (!texture.loadFromFile("../assets/animations/shotgun.png"))
            {
                std::cerr << "Ошибка: Не удалось загрузить shotgun.png для RushMinion"
                          << std::endl;
            }
            texture.setSmooth(false);
        }

        return texture;
    }
}

RushMinion::RushMinion(sf::Vector2f position, float speed, Kind kind)
    : LivingEntity(kind == Kind::Military ? Config::RUSH_MINION_MILITARY_HEALTH
                                          : Config::RUSH_MINION_SECURITY_HEALTH),
      m_kind(kind),
      m_speed(speed)
{
    const float halfW = Config::RUSH_MINION_HITBOX_WIDTH / 2.f;
    const float halfH = Config::RUSH_MINION_HITBOX_HEIGHT / 2.f;

    m_hitbox.setSize(sf::Vector2f(Config::RUSH_MINION_HITBOX_WIDTH,
                                  Config::RUSH_MINION_HITBOX_HEIGHT));
    m_hitbox.setOrigin(halfW, halfH);
    m_hitbox.setPosition(position);
    m_hitbox.setFillColor(sf::Color::Transparent);
    m_hitbox.setOutlineColor(sf::Color::Red);
    m_hitbox.setOutlineThickness(1.f);

    const bool military = (m_kind == Kind::Military);
    const sf::Texture& texture = military ? GetMilitaryTexture() : GetSecurityTexture();
    const int frameW = military ? Config::MILITARY_FRAME_W : Config::SECURITY_FRAME_W;
    const int frameH = military ? Config::MILITARY_FRAME_H : Config::SECURITY_FRAME_H;

    m_sprite.setTexture(texture);
    m_sprite.setScale(Config::RUSH_MINION_SCALE, Config::RUSH_MINION_SCALE);
    m_sprite.setOrigin(frameW / 2.f, frameH / 2.f);
    m_sprite.setPosition(position);

    m_anim.Setup(texture, frameW, frameH);

    if (military)
    {
        m_anim.AddClip("idle", 8, Config::MILITARY_IDLE_FRAME_TIME);
        m_anim.AddClip("walk", 5, Config::MILITARY_WALK_FRAME_TIME);
        m_anim.AddClip("attack", 2, Config::MILITARY_SHOOT_FRAME_TIME, 2, 0, true);

        m_weaponSprite.setTexture(GetGunTexture());
        m_weaponSprite.setOrigin(Config::MILITARY_WEAPON_GRIP_X,
                                 Config::MILITARY_WEAPON_FRAME_H / 2.f);
        m_weaponSprite.setScale(Config::MILITARY_WEAPON_SCALE,
                                Config::MILITARY_WEAPON_SCALE);
        m_fireTimer = RandomUtils::Float(0.5f, 1.2f);
    }
    else
    {
        m_anim.AddClip("idle", 10, Config::SECURITY_IDLE_FRAME_TIME);
        m_anim.AddClip("walk", 5, Config::SECURITY_WALK_FRAME_TIME);
        m_anim.AddClip("attack", 6, Config::SECURITY_SHOOT_FRAME_TIME, 2, 0, true);

        m_weaponSprite.setTexture(GetShotgunTexture());
        m_weaponSprite.setOrigin(Config::SECURITY_WEAPON_GRIP_X,
                                 Config::SECURITY_WEAPON_FRAME_H / 2.f);
        m_weaponSprite.setScale(Config::SECURITY_WEAPON_SCALE,
                                Config::SECURITY_WEAPON_SCALE);
    }

    m_hasWeapon = true;
    m_aimAngle = 0.f;

    m_anim.Play("walk");
    m_anim.Apply(m_sprite);
}

void RushMinion::Update(const GameContext& ctx)
{
    if (m_isDead)
    {
        m_anim.Update(ctx.dt);
        m_anim.Apply(m_sprite);
        return;
    }

    if (m_contactCooldown > 0.f)
    {
        m_contactCooldown -= ctx.dt;
    }

    if (m_fireTimer > 0.f)
    {
        m_fireTimer -= ctx.dt;
    }

    sf::Vector2f targetCenter(m_targetX, m_hitbox.getPosition().y);
    bool hasTarget = false;

    if (ctx.playerAvatar != nullptr && !ctx.playerAvatar->IsDead())
    {
        sf::FloatRect targetBounds = ctx.playerAvatar->GetBounds();
        targetCenter = sf::Vector2f(targetBounds.left + targetBounds.width / 2.f,
                                    targetBounds.top + targetBounds.height / 2.f);
        hasTarget = true;
    }

    float dx = targetCenter.x - m_hitbox.getPosition().x;
    if (std::abs(dx) > 1.f)
    {
        m_facing = dx >= 0.f ? 1 : -1;
    }

    if (m_kind == Kind::Security)
    {
        const float stopDistance = Config::RUSH_MINION_MELEE_STOP_DISTANCE;
        const bool moving = std::abs(dx) > stopDistance;

        if (moving)
        {
            m_hitbox.move(static_cast<float>(m_facing) * m_speed * ctx.dt, 0.f);
        }

        m_aimAngle = m_facing > 0 ? 0.f : 180.f;
        m_anim.Play(moving ? "walk" : "attack");
    }
    else
    {
        const float stopDistance = Config::RUSH_MINION_MILITARY_STOP_DISTANCE;
        const bool moving = std::abs(dx) > stopDistance;

        if (moving)
        {
            m_hitbox.move(static_cast<float>(m_facing) * m_speed * ctx.dt, 0.f);
            m_aimAngle = m_facing > 0 ? 0.f : 180.f;
            m_anim.Play("walk");
        }
        else
        {
            m_anim.Play("attack");

            const sf::Vector2f shoulder =
                m_hitbox.getPosition() +
                sf::Vector2f(static_cast<float>(m_facing) * Config::MILITARY_WEAPON_SHOULDER_X,
                             Config::MILITARY_WEAPON_SHOULDER_Y);
            sf::Vector2f toTarget = targetCenter - shoulder;
            const float length = std::hypot(toTarget.x, toTarget.y);

            if (length > 0.001f)
            {
                m_aimAngle = std::atan2(toTarget.y, toTarget.x) * Config::RAD_TO_DEG;
                sf::Vector2f direction = toTarget / length;

                if (hasTarget && m_fireTimer <= 0.f && ctx.bullets != nullptr)
                {
                    sf::Vector2f muzzle =
                        shoulder + direction * Config::RUSH_MINION_MILITARY_MUZZLE_DISTANCE;
                    ctx.bullets->Spawn(muzzle,
                                       direction,
                                       Config::RUSH_MINION_MILITARY_BULLET_DAMAGE,
                                       false,
                                       Config::RUSH_MINION_MILITARY_BULLET_SPEED);
                    m_fireTimer = Config::RUSH_MINION_MILITARY_FIRE_INTERVAL;
                }
            }
        }
    }

    m_sprite.setPosition(m_hitbox.getPosition());
    m_sprite.setScale(static_cast<float>(m_facing) * Config::RUSH_MINION_SCALE,
                      Config::RUSH_MINION_SCALE);

    m_anim.Update(ctx.dt);
    m_anim.Apply(m_sprite);
}

void RushMinion::Draw(sf::RenderWindow& window)
{
    window.draw(m_sprite);

    if (m_hasWeapon && !m_isDead)
    {
        const bool military = (m_kind == Kind::Military);
        const float scale = military ? Config::MILITARY_WEAPON_SCALE
                                     : Config::SECURITY_WEAPON_SCALE;
        const float shoulderX = military ? Config::MILITARY_WEAPON_SHOULDER_X
                                         : Config::SECURITY_WEAPON_SHOULDER_X;
        const float shoulderY = military ? Config::MILITARY_WEAPON_SHOULDER_Y
                                         : Config::SECURITY_WEAPON_SHOULDER_Y;

        const float radians = m_aimAngle / Config::RAD_TO_DEG;
        const bool aimingLeft = std::cos(radians) < 0.f;

        m_weaponSprite.setScale(scale, aimingLeft ? -scale : scale);
        m_weaponSprite.setPosition(
            m_hitbox.getPosition() +
            sf::Vector2f(static_cast<float>(m_facing) * shoulderX, shoulderY));
        m_weaponSprite.setRotation(m_aimAngle);
        window.draw(m_weaponSprite);
    }

    if (Entity::AreHitboxesVisible())
    {
        window.draw(m_hitbox);
    }
}
