#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Core/Config.hpp"
#include "Entities/Host/Host.hpp"
#include "Entities/Weapon/WeaponState.hpp"

class Map;
struct NoiseEvent;

class ArmedHost : public Host
{
public:
    ArmedHost(float maxLife,
              sf::Vector2f position,
              float decayTime,
              const WeaponConfig& weaponConfig);

    void Draw(sf::RenderWindow& window) override;

    int  GetAmmo()      const { return m_weaponState.GetAmmo(); }
    int  GetMaxAmmo()   const { return m_weaponState.GetMaxAmmo(); }
    bool IsReloading()  const { return m_weaponState.IsReloading(); }
    bool HasTarget()    const { return m_hasTarget; }

    bool CanSeePoint(const Map& map, const sf::Vector2f& point) const;
    void MarkHostileHost(Host* host) { m_knownHostileHost = host; }
    Host* GetKnownHostileHost() const { return m_knownHostileHost; }
    bool CanReport() const { return m_reportTimer <= 0.f; }
    void MarkReportSent() { m_reportTimer = GetReportInterval(); }
    virtual float GetReportRadius() const { return Config::MILITARY_REPORT_RADIUS; }
    void ReceiveReport(Host* host, const sf::Vector2f& position);
    void ReceiveParasiteReport(const sf::Vector2f& position);
    void HearNoise(const NoiseEvent& noise);
    void OnDamagedFrom(const sf::Vector2f& sourcePosition) override;

protected:
    const char* GetJumpSound() const override { return Config::SOUND_ID_JUMP; }
    const char* GetLandSound() const override { return Config::SOUND_ID_SMASH; }
    const char* GetWalkSound() const override { return Config::SOUND_ID_HOST_WALK; }

    void UpdateControlled(const GameContext& ctx) override;
    void UpdateAI(const GameContext& ctx) override;
    void OnPossessed() override;
    void OnEjected() override;

    void InitWeaponGraphics(const std::string& texturePath,
                            int frameWidth,
                            int frameHeight,
                            float scale,
                            float gripX,
                            float shoulderX,
                            float shoulderY,
                            int shootFrameCount,
                            float shootFrameTime);

    virtual float GetViewRange() const { return Config::MILITARY_VIEW_RANGE; }
    virtual float GetFovCosine() const { return Config::MILITARY_FOV_COSINE; }
    virtual float GetReactionTime() const { return Config::MILITARY_REACTION_TIME; }
    virtual float GetSearchSpeed() const { return Config::MILITARY_PATROL_SPEED; }
    virtual float GetAttackStateTime() const { return Config::MILITARY_ATTACK_STATE_TIME; }
    virtual float GetAlertStateTime() const { return Config::MILITARY_ALERT_STATE_TIME; }
    virtual float GetReportInterval() const { return Config::MILITARY_REPORT_INTERVAL; }

    const WeaponConfig& GetWeaponConfig() const { return m_weaponState.GetConfig(); }

    virtual void UpdateIdleBehavior(const GameContext& ctx) = 0;
    virtual void UpdateCombatMovement(const GameContext& ctx,
                                      const sf::Vector2f& targetPos) = 0;

    bool IsPathBlocked(const GameContext& ctx, int direction) const;
    void UpdateWeaponAim(sf::Vector2f point);
    sf::Vector2f GetEyePosition() const;

private:
    void UpdateTimers(const GameContext& ctx);
    void UpdateActionTimers(const GameContext& ctx);
    void UpdateSearchTimers(const GameContext& ctx);
    void UpdateWeaponState(const GameContext& ctx);

    bool IsHostileAvatar(const GameContext& ctx) const;
    bool TryGetVisibleTarget(const GameContext& ctx, sf::Vector2f& targetPos) const;
    void UpdateCombat(const GameContext& ctx, const sf::Vector2f& targetPos);
    void AlertOnSight(const GameContext& ctx);
    void UpdateWithoutTarget(const GameContext& ctx);
    void ReloadIfEmpty(const GameContext& ctx);
    void ResetCombatState(float fireCooldown);

    void UpdateSearch(const GameContext& ctx, bool canMove);
    void UpdateSearchAim(const GameContext& ctx);
    void BeginSearchScan(const GameContext& ctx);
    void StopAndAimAtMemory();
    sf::Vector2f GetScanTarget(const sf::Vector2f& eye) const;

    bool IsSolidAt(const GameContext& ctx, float x, float y) const;

    void RememberPosition(const sf::Vector2f& position);

    sf::Vector2f GetViewDirection() const;
    sf::Vector2f GetShoulderPosition() const;
    sf::Vector2f GetMuzzlePosition() const;

    void TryFire(const GameContext& ctx, bool fromPlayer);
    void StartReload(const GameContext& ctx);
    void DrawAlertMark(sf::RenderWindow& window);

    sf::Texture m_weaponTexture;
    sf::Sprite m_weapon;
    AnimationController m_weaponAnim;

    sf::Vector2f m_weaponShoulderOffset{0.f, 0.f};
    float m_weaponScale = 1.f;
    float m_weaponGripX = 0.f;
    int m_weaponFrameWidth = 0;

    WeaponState m_weaponState;

    float m_aimAngle    = 0.f;
    float m_reactionTimer = 0.f;
    float m_attackTimer   = 0.f;
    float m_alertTimer    = 0.f;
    float m_memoryTimer   = 0.f;
    float m_lastSeenDir   = 1.f;
    float m_scanTimer     = 0.f;
    float m_reportTimer   = 0.f;

    bool m_hasTarget        = false;
    bool m_wasSeen          = false;
    bool m_hasMemory        = false;
    bool m_isSearchScanning = false;

    sf::Vector2f m_memoryPos{0.f, 0.f};

    Host* m_knownHostileHost = nullptr;
};
