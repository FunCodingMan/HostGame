#pragma once
#include <SFML/Graphics.hpp>
#include "Core/Config.hpp"
#include "Entities/LivingEntity/LivingEntity.hpp"

class Host;
class Map;

class Turret : public LivingEntity
{
public:
    Turret(sf::Vector2f position, float maxHealth = Config::TURRET_MAX_HEALTH);

    void Update(const GameContext& ctx) override;
    void Draw(sf::RenderWindow& window) override;
    void TakeDamage(float amount) override;

    bool CanSeePoint(const Map& map, const sf::Vector2f& point) const;
    void OnPossessionWitness(Host* host);
    void ReceiveReport(Host* host, const sf::Vector2f& position);
    void ReceiveParasiteReport(const sf::Vector2f& position);
    void ForgetHost(const Host* host);

    const char* GetDamageSound() const override { return Config::SOUND_ID_MILITARY_DAMAGE; }
    const char* GetDeathSound() const { return Config::SOUND_ID_MILITARY_DEATH; }

protected:
    void Die() override;

private:
    bool IsHostileAvatar(const GameContext& ctx) const;
    void SetTarget(LivingEntity* target, const sf::Vector2f& position, bool resetReaction);
    void UpdateAim(const sf::Vector2f& point);
    void TryFire(const GameContext& ctx);

    sf::Vector2f GetPivotPosition() const;
    sf::Vector2f GetMuzzlePosition() const;

    void DrawBase(sf::RenderWindow& window, bool destroyed);
    void DrawHealthBar(sf::RenderWindow& window);

    sf::Texture m_baseTexture;
    sf::Sprite m_base;
    sf::Texture m_launcherTexture;
    sf::Sprite m_launcher;

    Host* m_knownHostileHost = nullptr;
    LivingEntity* m_activeTarget = nullptr;
    sf::Vector2f m_lastKnownPos{0.f, 0.f};

    float m_aimAngle = 0.f;
    float m_fireTimer = 0.f;
    float m_memoryTimer = 0.f;
    float m_flashTimer = 0.f;
};
