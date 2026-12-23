#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <unordered_map>
#include <vector>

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

    bool IsLaserActive() const;
    bool LaserHits(const sf::FloatRect& bounds) const;

    bool IsCoreExposed() const;
    bool IsPossessed() const { return m_possessed; }
    sf::FloatRect GetCoreBounds() const;
    void OnCoreHit();

    bool IsPlayerLaserActive() const { return m_playerLaserActive; }
    bool IsOverheated() const { return m_playerOverheatTimer > 0.f; }
    float GetHeatRatio() const { return m_playerHeat / 100.f; }
    void StopPlayerAttacks();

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
        PhaseTransition,
        Overheat,
        CoreStagger,
        CoreExpose,
        CoreClose,
        CoreHit
    };

    enum class Attack
    {
        None,
        Rocket,
        Fire,
        LaserCharge,
        LaserFire,
        LaserRecover
    };

    struct SpawnPoint
    {
        int frame = -1;
        sf::Vector2f position{0.f, 0.f};
    };

    struct Clip
    {
        sf::Texture texture;
        int frames = 1;
        float fps = 10.f;
        bool loop = true;
        float pixelsPerCycle = 0.f;
        std::vector<SpawnPoint> spawnPoints;
    };

protected:
    void Die() override;

private:
    void LoadClips();
    void UpdateBehaviour(const GameContext& ctx);
    void StartIdle();
    void StartWalking(const GameContext& ctx);
    void UpdateAnimation(float dt);
    void UpdateSequence(float dt);
    void UpdatePlayerControlled(const GameContext& ctx);
    void UpdatePlayerLaserAim(const GameContext& ctx);
    void FirePlayerRockets(const GameContext& ctx);
    void FirePlayerRocketFromSpawnPoint(const SpawnPoint& point,
                                        const GameContext& ctx);
    void StartPlayerLaser(const GameContext& ctx);
    void StopPlayerLaser();
    void UpdateAttack(const GameContext& ctx);
    void FinishAttack();
    void StartCoreExposure();
    void UpdateCoreMarker(float dt);
    void StartRocketAttack(const GameContext& ctx);
    void StartFireAttack(const GameContext& ctx);
    void StartLaserAttack(const GameContext& ctx);
    void FireRocketFromSpawnPoint(const SpawnPoint& point, const GameContext& ctx);
    void FireBulletFromSpawnPoint(const SpawnPoint& point, const GameContext& ctx);
    void UpdateAnimationSpawns(const GameContext& ctx);
    void UpdateLaserAim(const GameContext& ctx);
    void CancelAttack();
    void ResetAttackCooldown();
    void ApplyFrame();
    void UpdateSpriteTransform();
    void UpdateShieldVisual(float dt);
    void UpdateLaserBeam();
    float ComputeLaserLength(const GameContext& ctx) const;
    sf::Vector2f GetTargetCenter(const GameContext& ctx) const;
    sf::Vector2f GetAttackOrigin() const;
    sf::Vector2f SpawnPointToWorld(const SpawnPoint& point) const;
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
    float m_shieldFlashTimer = 0.f;
    sf::CircleShape m_shield;

    Attack m_attack = Attack::None;
    float m_attackTimer = 0.f;
    float m_attackCooldown = 3.f;
    std::vector<bool> m_spawnPointsFired;
    int m_lastSpawnFrame = -1;
    int m_nextAttackIndex = 0;
    sf::Vector2f m_laserOrigin{0.f, 0.f};
    float m_laserAngleRad = 0.f;
    float m_laserLength = Config::BOSS_LASER_LENGTH;
    sf::RectangleShape m_laserBeam;
    sf::RectangleShape m_laserGlow;

    bool m_possessed = false;
    float m_corePulse = 0.f;
    sf::CircleShape m_coreMarker;

    bool m_playerLaserActive = false;
    float m_playerHeat = 0.f;
    float m_playerOverheatTimer = 0.f;
    float m_playerRocketCooldown = 0.f;
    float m_playerRocketLock = 0.f;
    bool m_playerRocketFiring = false;
};
