#pragma once
#include <SFML/Graphics.hpp>
#include "Entities/Host/Host.hpp"

class Map;

class Military : public Host
{
public:
    Military(sf::Vector2f position);

    void Draw(sf::RenderWindow& window) override;

    int  GetAmmo()      const { return m_ammo; }
    bool IsReloading()  const { return m_isReloading; }
    bool HasTarget()    const { return m_hasTarget; }

    bool CanSeePoint(const Map& map, const sf::Vector2f& point) const;
    void MarkHostileHost(Host* host) { m_knownHostileHost = host; }
    Host* GetKnownHostileHost() const { return m_knownHostileHost; }
    bool CanReport() const { return m_reportTimer <= 0.f; }
    void MarkReportSent() { m_reportTimer = Config::MILITARY_REPORT_INTERVAL; }
    void ReceiveReport(Host* host, const sf::Vector2f& position);
    void ReceiveParasiteReport(const sf::Vector2f& position);

protected:
    Config::EntityType GetEntityType() const override { return Config::EntityType::Military; }
    const char* GetJumpSound() const override { return Config::SOUND_ID_JUMP; }
    const char* GetLandSound() const override { return Config::SOUND_ID_SMASH; }
    const char* GetWalkSound() const override { return Config::SOUND_ID_HOST_WALK; }
    const char* GetDeathSound() const override { return Config::SOUND_ID_MILITARY_DEATH; }
    const char* GetDamageSound() const override { return Config::SOUND_ID_MILITARY_DAMAGE; }

    void UpdateControlled(const GameContext& ctx) override;
    void UpdateAI(const GameContext& ctx) override;
    void OnPossessed() override;
    void OnEjected() override;

private:
    void InitGraphics();
    void InitWeapon();

    void UpdateTimers(const GameContext& ctx);
    void UpdateActionTimers(const GameContext& ctx);
    void UpdateSearchTimers(const GameContext& ctx);
    void UpdateReloadTimer(const GameContext& ctx);

    bool IsHostileAvatar(const GameContext& ctx) const;
    bool TryGetVisibleTarget(const GameContext& ctx, sf::Vector2f& targetPos) const;
    void UpdateCombat(const GameContext& ctx, const sf::Vector2f& targetPos);
    void AlertOnSight(const GameContext& ctx);
    void UpdateWithoutTarget(const GameContext& ctx);
    void UpdatePatrolOrReload(const GameContext& ctx);
    void ReloadIfEmpty(const GameContext& ctx);
    void ResetCombatState(float fireCooldown);

    void UpdatePatrol(const GameContext& ctx);
    void UpdateSearch(const GameContext& ctx, bool canMove);
    void UpdateSearchAim(const GameContext& ctx);
    void BeginSearchScan(const GameContext& ctx);
    void StopAndAimAtMemory();
    sf::Vector2f GetScanTarget(const sf::Vector2f& eye) const;

    bool IsSolidAt(const GameContext& ctx, float x, float y) const;
    bool IsPathBlocked(const GameContext& ctx, int direction) const;

    void RememberPosition(const sf::Vector2f& position);
    void UpdateWeaponAim(sf::Vector2f point);

    sf::Vector2f GetViewDirection() const;
    void TryFire(const GameContext& ctx, bool fromPlayer);
    void StartReload(const GameContext& ctx);
    void DrawAlertMark(sf::RenderWindow& window);

    sf::Vector2f GetEyePosition() const;
    sf::Vector2f GetShoulderPosition() const;
    sf::Vector2f GetMuzzlePosition() const;

    sf::Texture m_weaponTexture;
    sf::Sprite m_weapon;
    AnimationController m_weaponAnim;

    float m_aimAngle    = 0.f;
    float m_reactionTimer = 0.f;
    float m_fireTimer     = 0.f;
    float m_reloadTimer   = 0.f;
    float m_attackTimer   = 0.f;
    float m_alertTimer    = 0.f;
    float m_patrolDir     = 1.f;
    float m_memoryTimer   = 0.f;
    float m_lastSeenDir   = 1.f;
    float m_scanTimer     = 0.f;
    float m_reportTimer   = 0.f;

    bool m_isReloading      = false;
    bool m_hasTarget        = false;
    bool m_wasSeen          = false;
    bool m_hasMemory        = false;
    bool m_isSearchScanning = false;

    sf::Vector2f m_memoryPos{0.f, 0.f};

    Host* m_knownHostileHost = nullptr;

    int m_ammo = Config::MILITARY_AMMO;
};
