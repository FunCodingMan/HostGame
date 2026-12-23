#pragma once
#include <SFML/Graphics.hpp>
#include "Entities/ArmedHost/ArmedHost.hpp"

class Military : public ArmedHost
{
public:
    Military(sf::Vector2f position);

protected:
    Config::EntityType GetEntityType() const override { return Config::EntityType::Military; }
    const char* GetDeathSound() const override { return Config::SOUND_ID_MILITARY_DEATH; }
    const char* GetDamageSound() const override { return Config::SOUND_ID_MILITARY_DAMAGE; }

    float GetChaseSpeed() const override { return Config::MILITARY_RUN_SPEED; }
    float GetPreferredCombatRange() const override { return Config::MILITARY_PREFERRED_COMBAT_RANGE; }
    float GetBackoffRange() const override { return Config::MILITARY_BACKOFF_RANGE; }

    void UpdateIdleBehavior(const GameContext& ctx) override;
    void UpdateCombatMovement(const GameContext& ctx, const sf::Vector2f& targetPos) override;

private:
    void InitGraphics();
    void UpdatePatrol(const GameContext& ctx);

    float m_patrolDir = 1.f;
};
