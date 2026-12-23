#pragma once
#include "Entities/Host/Host.hpp"

class Map;
struct NoiseEvent;

class Scientist : public Host
{
public:
    Scientist(sf::Vector2f position);

    void OnDamagedFrom(const sf::Vector2f& sourcePosition) override;
    void OnPossessed() override;
    void OnEjected() override;

    void PanicFrom(const sf::Vector2f& threatPosition, Host* hostileHost = nullptr);
    void HearNoise(const NoiseEvent& noise);
    void WitnessPossession(Host* possessedHost, const sf::Vector2f& position);
    void WitnessGunshot(Host* shooter, const sf::Vector2f& position);
    void ReceiveReport(Host* targetHost, const sf::Vector2f& position);
    void ForgetHost(const Host* host);
    bool CanSeePoint(const Map& map, const sf::Vector2f& point) const;
    bool IsAlarmed() const { return m_aiState != ScientistState::Patrol; }

protected:
    Config::EntityType GetEntityType() const override { return Config::EntityType::Human; }
    const char* GetWalkSound() const override { return Config::SOUND_ID_HOST_WALK; }
    const char* GetDamageSound() const override { return Config::SOUND_ID_SCIENTIST_DAMAGE; }
    void UpdateAI(const GameContext& ctx) override;

private:
    enum class ScientistState
    {
        Patrol,
        Flee,
        Hide,
        Cower
    };

    void StartWalking(const GameContext& ctx);
    bool IsBlockedAhead(const GameContext& ctx, int dir) const;
    bool TryGetVisibleThreat(const GameContext& ctx, sf::Vector2f& threatPos, Host*& threatHost) const;
    void UpdateThreatDetection(const GameContext& ctx);
    void UpdatePatrol(const GameContext& ctx);
    void UpdateFlee(const GameContext& ctx);
    void UpdateHidden(const GameContext& ctx);
    void EnterCower();
    void CalmDown();
    bool TryStartFlee(const GameContext& ctx);

    int m_moveDir = 1;
    float m_walkTimer = 0.f;
    float m_idleTimer = 0.f;
    bool m_isWalking = false;

    ScientistState m_aiState = ScientistState::Patrol;
    sf::Vector2f m_threatPos{0.f, 0.f};
    sf::Vector2f m_hideSpot{0.f, 0.f};
    sf::Vector2f m_pathThreatPos{0.f, 0.f};
    float m_calmTimer = 0.f;
    float m_recheckTimer = 0.f;
    bool m_hasHideSpot = false;
    Host* m_knownHostileHost = nullptr;
};
