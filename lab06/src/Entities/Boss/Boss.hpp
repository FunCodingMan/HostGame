#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <unordered_map>

#include "Core/Config.hpp"
#include "Entities/LivingEntity/LivingEntity.hpp"

class Boss : public LivingEntity
{
public:
    enum class Phase
    {
        One,
        Two,
        Three
    };

    explicit Boss(sf::Vector2f feetPosition);

    void Update(const GameContext& ctx) override;
    void Draw(sf::RenderWindow& window) override;

    void SetPhase(Phase phase);
    Phase GetPhase() const { return m_phase; }

    void SetFeetPosition(sf::Vector2f feetPosition);
    sf::Vector2f GetFeetPosition() const { return m_feetPosition; }

    void SetPatrolBounds(float minX, float maxX);
    void SetAutonomous(bool autonomous) { m_autonomous = autonomous; }
    bool IsAutonomous() const { return m_autonomous; }

    void PlayAnimation(const std::string& name, bool restart = false);
    bool IsAnimationFinished() const;

    void TakeDamage(float amount) override;
    bool IsShieldActive() const { return m_shieldActive; }
    void OnShieldHit();
    void OnGeneratorsDestroyed();
    sf::FloatRect GetShieldBounds() const { return m_shield.getGlobalBounds(); }

private:
    enum class Behaviour
    {
        Idle,
        Walk
    };

    enum class Sequence
    {
        None,
        ShieldHit,
        ShieldBreak,
        Stagger,
        PhaseTransition
    };

    struct Clip
    {
        sf::Texture texture;
        int frames = 1;
        float fps = 10.f;
        bool loop = true;
        float pixelsPerCycle = 0.f;
    };

    void LoadClips();
    void UpdateBehaviour(const GameContext& ctx);
    void StartIdle();
    void StartWalking(const GameContext& ctx);
    void UpdateAnimation(float dt);
    void UpdateSequence(float dt);
    void ApplyFrame();
    void UpdateSpriteTransform();
    void UpdateShieldVisual(float dt);
    bool IsBlockedAhead(const GameContext& ctx, int direction) const;
    float GetWalkSpeed() const;
    const char* GetIdleClipName() const;
    const char* GetWalkClipName() const;
    bool IsWalkClip(const std::string& name) const;

    std::unordered_map<std::string, Clip> m_clips;
    std::string m_currentClip;
    int m_frameIndex = 0;
    float m_frameTimer = 0.f;

    sf::Vector2f m_feetPosition{0.f, 0.f};
    float m_patrolMinX = 0.f;
    float m_patrolMaxX = 0.f;

    Behaviour m_behaviour = Behaviour::Idle;
    Phase m_phase = Phase::One;
    int m_lookDir = -1;
    float m_stateTimer = 0.f;
    bool m_autonomous = true;

    Sequence m_sequence = Sequence::None;
    float m_sequenceTimer = 0.f;
    bool m_shieldActive = true;
    float m_shieldPulse = 0.f;
    sf::CircleShape m_shield;
};
