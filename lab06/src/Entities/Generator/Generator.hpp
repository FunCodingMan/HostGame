#pragma once

#include <SFML/Graphics.hpp>

#include "Core/Config.hpp"
#include "Entities/LivingEntity/LivingEntity.hpp"

class Generator : public LivingEntity
{
public:
    explicit Generator(sf::Vector2f position,
                       float maxHealth = Config::GENERATOR_MAX_HEALTH);

    void Update(const GameContext& ctx) override;
    void Draw(sf::RenderWindow& window) override;

    void TakeDamage(float amount) override;
    bool IsDestroyed() const { return m_isDead; }
    sf::Vector2f GetCenter() const;

private:
    sf::RectangleShape m_body;
    sf::CircleShape m_core;
    sf::RectangleShape m_healthBarBack;
    sf::RectangleShape m_healthBarFill;

    float m_pulse = 0.f;
    float m_hitFlashTimer = 0.f;
};
