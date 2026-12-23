#pragma once

#include <SFML/Graphics.hpp>

#include "Core/Animation/AnimationController.hpp"
#include "Core/Config.hpp"
#include "Entities/LivingEntity/LivingEntity.hpp"

class RushMinion : public LivingEntity
{
public:
    enum class Kind
    {
        Security,
        Military
    };

    RushMinion(sf::Vector2f position, float speed, Kind kind = Kind::Security);

    void Update(const GameContext& ctx) override;
    void Draw(sf::RenderWindow& window) override;

    void SetTargetX(float targetX) { m_targetX = targetX; }
    bool CanContact() const { return m_contactCooldown <= 0.f; }
    void RegisterContact() { m_contactCooldown = Config::RUSH_MINION_CONTACT_COOLDOWN; }
    bool DealsContactDamage() const { return m_kind == Kind::Security; }
    Kind GetKind() const { return m_kind; }

private:
    AnimationController m_anim;
    Kind m_kind = Kind::Security;
    float m_targetX = 0.f;
    float m_speed = Config::RUSH_MINION_SPEED;
    int m_facing = 1;
    float m_contactCooldown = 0.f;
    float m_fireTimer = 0.f;
    float m_aimAngle = 0.f;
    bool m_hasWeapon = false;
    sf::Sprite m_weaponSprite;
};
