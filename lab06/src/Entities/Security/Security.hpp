#pragma once
#include "Entities/ArmedHost/ArmedHost.hpp"

class Security : public ArmedHost
{
public:
    Security(sf::Vector2f position);

protected:
    Config::EntityType GetEntityType() const override { return Config::EntityType::Military; }
    const char* GetDeathSound() const override { return Config::SOUND_ID_MILITARY_DEATH; }
    const char* GetDamageSound() const override { return Config::SOUND_ID_MILITARY_DAMAGE; }

    float GetViewRange() const override { return Config::SECURITY_VIEW_RANGE; }
    float GetFovCosine() const override { return Config::SECURITY_FOV_COSINE; }
    float GetReactionTime() const override { return Config::SECURITY_REACTION_TIME; }
    float GetSearchSpeed() const override { return Config::SECURITY_SEARCH_SPEED; }
    float GetChaseSpeed() const override { return Config::SECURITY_RUN_SPEED; }
    float GetPreferredCombatRange() const override { return Config::SECURITY_PREFERRED_COMBAT_RANGE; }
    float GetAttackStateTime() const override { return Config::SECURITY_ATTACK_STATE_TIME; }
    float GetAlertStateTime() const override { return Config::SECURITY_ALERT_STATE_TIME; }
    float GetReportInterval() const override { return Config::SECURITY_REPORT_INTERVAL; }
    float GetReportRadius() const override { return Config::SECURITY_REPORT_RADIUS; }

    void UpdateIdleBehavior(const GameContext& ctx) override;
    void UpdateCombatMovement(const GameContext& ctx, const sf::Vector2f& targetPos) override;

private:
    void InitGraphics();

    sf::Vector2f m_postPosition{0.f, 0.f};
    float m_idleScanTimer = Config::SECURITY_IDLE_SCAN_INTERVAL;
};
