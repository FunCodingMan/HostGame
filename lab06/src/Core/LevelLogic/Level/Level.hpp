#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>
#include <string>
#include "Core/AI/NoiseEvent.hpp"
#include "Core/LevelLogic/LevelStats.hpp"
#include "Core/Map/Map.hpp"
#include "Core/Camera/Camera.hpp"
#include "Entities/Parasite/Parasite.hpp"
#include "Entities/Host/Host.hpp"
#include "Entities/Items/Syringe/Syringe.hpp"
#include "Entities/Items/ArmorPlate/ArmorPlate.hpp"
#include "Entities/Turret/Turret.hpp"
#include "Entities/Boss/Boss.hpp"
#include "Entities/Generator/Generator.hpp"
#include "Entities/RushMinion/RushMinion.hpp"
#include "Entities/Bullet/BulletManager/BulletManager.hpp"

class SoundManager;
class ArmedHost;

enum class LevelResult { None, Completed, Failed };
enum class LevelFailReason { None, ParasiteDead, FellIntoPit, AllScientistsDead };

struct LevelInput {
    sf::Vector2i mousePixelPos{0, 0};
    sf::Vector2u windowSize{0, 0};
};

class Level
{
public:
    Level();

    void Load(const std::string& name, SoundManager& audio);
    void Update(float dt, const LevelInput& input);
    void Draw(sf::RenderWindow& window);

    const sf::View& GetView() const { return m_camera.GetView(); }
    LivingEntity* GetAvatar() const { return m_playerAvatar; }
    Host* GetCurrentHost() const { return m_currentHost; }
    Boss* GetBoss() const { return m_boss.get(); }
    const std::vector<std::unique_ptr<Generator>>& GetGenerators() const { return m_generators; }
    const std::vector<std::unique_ptr<Host>>& GetHosts() const { return m_hosts; }
    const Parasite& GetParasite() const { return m_parasite; }
    LevelResult GetResult() const { return m_result; }
    LevelFailReason GetFailReason() const { return m_failReason; }
    int GetScientistsAlive() const;
    int GetScientistsTotal() const { return m_totalScientists; }
    bool HasScientistObjective() const { return m_boss == nullptr && m_totalScientists > 0; }
    const LevelStats& GetStats() const { return m_stats; }
    int GetArmorCharges() const { return m_armorCharges; }
    bool IsAvatarInElevator() const;
    bool IsInDanger() const;
    bool IsFinalPhase() const { return m_finalPhase; }
    bool IsBossVictoryPlaying() const { return m_bossVictory; }
    int GetFinalWave() const { return m_finalWave; }
    int GetFinalWaveCount() const { return 3; }
    int GetAliveRushMinions() const;

private:
    void UpdateCamera(float dt, const LevelInput& input);
    sf::Vector2f MapMouseToWorld(const LevelInput& input) const;
    GameContext BuildContext(float dt,
                             const LevelInput& input,
                             std::vector<NoiseEvent>& noises);
    void UpdateEntities(const GameContext& ctx);
    void UpdateBulletManager(const GameContext& ctx);
    void HandleGunshotWitnesses(const std::vector<NoiseEvent>& noises);
    void HandleNoises(const std::vector<NoiseEvent>& noises);
    void DrawHosts(sf::RenderWindow& window, bool dead);

    void HandleBullets();
    bool AreAllGeneratorsDestroyed() const;
    void HandleEnemyBullet(Bullet& bullet, const sf::FloatRect& bounds);
    void HandlePlayerBullet(Bullet& bullet, const sf::FloatRect& bounds);
    void HandleTurretDashDamage();
    void HandleBossLaserDamage(float dt);
    void UpdateBossGuardSpawns(float dt);
    int CountLivingHosts() const;
    void PlayDamageSound(const LivingEntity& entity);
    void PlayDeathSound(const Character& entity);

    void HandlePossession();
    void HandleBossCorePossession();
    void StartFinalPhase();
    void UpdateFinalPhase(const GameContext& ctx);
    void SpawnRushMinion();
    void StartBossVictory();
    bool CanPossessHost() const;
    void PossessHost(Host* host);
    void HandlePossessionWitnesses(Host* possessedHost);
    bool IsArmedWitness(const ArmedHost& armedHost, const sf::Vector2f& position) const;

    void HandleArmedReports();
    bool CanArmedReport(const ArmedHost* reporter, bool reportingHost) const;
    void ReportToNearbyAllies(const Host* reporterOwner,
                              const ArmedHost& reporter,
                              Host* targetHost,
                              const sf::Vector2f& targetPosition);

    void HandleEjection(const GameContext& ctx);
    void HandleItems(const GameContext& ctx);
    void UpdateHeartbeat();
    void CleanDeadEnemies();
    bool CanRemoveHost(const Host& host) const;
    void RemoveCollectedItems();
    int CountLivingScientists() const;
    void HandleOutOfBoundsScientists();
    void CheckEndConditions();

    BulletManager m_bullets;

    SoundManager* m_audio = nullptr;
    Map m_map;
    Camera m_camera;
    Parasite m_parasite;
    std::vector<std::unique_ptr<Host>>        m_hosts;
    std::vector<std::unique_ptr<Syringe>>     m_syringes;
    std::vector<std::unique_ptr<ArmorPlate>>  m_armorPlates;
    std::vector<std::unique_ptr<Turret>>      m_turrets;
    std::vector<Turret*>                      m_dashHitTurrets;
    std::unique_ptr<Boss>                     m_boss;
    std::vector<std::unique_ptr<Generator>>   m_generators;
    std::vector<std::unique_ptr<RushMinion>>  m_rushMinions;

    LivingEntity* m_playerAvatar = nullptr;
    Host* m_currentHost = nullptr;
    float m_timeInCurrentHost = 0.f;
    int m_armorCharges = 0;
    float m_bossLaserDamageTimer = 0.f;
    float m_bossGuardSpawnTimer = 4.5f;
    int m_bossGuardSpawnIndex = 0;

    bool m_finalPhase = false;
    bool m_bossVictory = false;
    bool m_bossDefeat = false;
    int m_finalWave = 0;
    int m_waveRemaining = 0;
    float m_waveSpawnTimer = 0.f;
    int m_rushSpawnSide = 0;
    float m_bossVictoryTimer = 0.f;
    float m_bossDefeatTimer = 0.f;

    int m_totalScientists = 0;

    LevelStats m_stats;
    LevelResult m_result = LevelResult::None;
    LevelFailReason m_failReason = LevelFailReason::None;
};