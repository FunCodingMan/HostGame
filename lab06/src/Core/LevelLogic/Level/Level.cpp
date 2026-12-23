#include "Core/LevelLogic/Level/Level.hpp"
#include "Core/Config.hpp"
#include "Core/LevelLoader/LevelLoader.hpp"
#include "Core/GameKeyboard/GameKeyboard.hpp"
#include "Core/Sound/SoundManager/SoundManager.hpp"
#include "Entities/ArmedHost/ArmedHost.hpp"
#include "Entities/Security/Security.hpp"
#include "Entities/Military/Military.hpp"
#include "Entities/Scientist/Scientist.hpp"
#include "Core/Utils/RandomUtils/RandomUtils.hpp"
#include <algorithm>
#include <iterator>

using namespace Config;

static bool IsWithinRadius(const sf::Vector2f& first,
                           const sf::Vector2f& second,
                           float radius)
{
    float dx = first.x - second.x;
    float dy = first.y - second.y;
    return dx * dx + dy * dy <= radius * radius;
}

Level::Level()
    : m_camera(sf::Vector2f(WINDOW_WIDTH / CAMERA_ZOOM,
                            WINDOW_HEIGHT / CAMERA_ZOOM)),
      m_parasite(sf::Vector2f(PARASITE_INITIAL_X, PARASITE_INITIAL_Y))
{
}

void Level::Load(const std::string& name, SoundManager& audio)
{
    m_audio = &audio;
    m_audio->StopSound(SOUND_ID_HEARTBEAT);
    m_stats.Reset();
    m_result = LevelResult::None;
    m_failReason = LevelFailReason::None;

    m_map.LoadTileConfig("../assets/map/tileset.txt");
    m_map.LoadFromFile("../assets/map/" + name + ".txt");

    m_hosts.clear();
    m_syringes.clear();
    m_armorPlates.clear();
    m_turrets.clear();
    m_dashHitTurrets.clear();
    m_boss.reset();
    m_generators.clear();
    m_bullets.Clear();

    sf::Vector2f spawnPosition(PARASITE_INITIAL_X, PARASITE_INITIAL_Y);
    LevelLoader::LoadParasiteSpawn("../assets/map/spawn_" + name + ".txt", m_map, spawnPosition);
    m_parasite.SetPosition(spawnPosition);
    m_parasite.ResetMovement();

    LevelLoader::LoadEnemies("../assets/map/enemies_" + name + ".txt", m_hosts, m_map);

    m_totalScientists = 0;
    for (const auto& host : m_hosts)
    {
        if (dynamic_cast<Scientist*>(host.get()) != nullptr)
        {
            ++m_totalScientists;
        }
    }

    LevelLoader::LoadSyringes("../assets/map/syringes_" + name + ".txt", m_syringes, m_map);
    LevelLoader::LoadArmorPlates("../assets/map/armor_" + name + ".txt", m_armorPlates, m_map);
    LevelLoader::LoadTurrets("../assets/map/turrets_" + name + ".txt", m_turrets, m_map);
    m_boss = LevelLoader::LoadBoss("../assets/map/bosses_" + name + ".txt", m_map);
    LevelLoader::LoadGenerators("../assets/map/generators_" + name + ".txt", m_generators, m_map);

    m_parasite.SetPlayerControlled(true);
    m_playerAvatar = &m_parasite;
    m_currentHost = nullptr;
    m_timeInCurrentHost = 0.f;
    m_armorCharges = 0;
    m_bossLaserDamageTimer = 0.f;
    m_bossGuardSpawnTimer = 4.5f;
    m_bossGuardSpawnIndex = 0;

    m_camera.SetSize(sf::Vector2f(WINDOW_WIDTH / CAMERA_ZOOM,
                                  WINDOW_HEIGHT / CAMERA_ZOOM));

    m_rushMinions.clear();
    m_finalPhase = false;
    m_bossVictory = false;
    m_bossDefeat = false;
    m_finalWave = 0;
    m_waveRemaining = 0;
    m_waveSpawnTimer = 0.f;
    m_rushSpawnSide = 0;
    m_bossVictoryTimer = 0.f;
    m_bossDefeatTimer = 0.f;
}

void Level::UpdateCamera(float dt, const LevelInput& input)
{
    sf::Vector2f targetPos = m_playerAvatar->GetPosition();
    sf::Vector2i mousePixelPos = input.mousePixelPos;
    sf::Vector2u windowSize = input.windowSize;

    float normX = (mousePixelPos.x - (windowSize.x / 2.f)) / (windowSize.x / 2.f);
    float normY = (mousePixelPos.y - (windowSize.y / 2.f)) / (windowSize.y / 2.f);

    normX = std::clamp(normX, -1.f, 1.f);
    normY = std::clamp(normY, -1.f, 1.f);

    sf::Vector2f viewSize = m_camera.GetView().getSize();
    float maxOffsetX = (viewSize.x / 2.f) * Config::CAMERA_LOOK_STRENGTH;
    float maxOffsetY = (viewSize.y / 2.f) * Config::CAMERA_LOOK_STRENGTH;

    sf::Vector2f mouseOffset(normX * maxOffsetX, normY * maxOffsetY);

    m_camera.Update(targetPos, mouseOffset, dt,
                    m_map.GetWidthInPixels(), m_map.GetHeightInPixels());
}

sf::Vector2f Level::MapMouseToWorld(const LevelInput& input) const
{
    const sf::View& view = m_camera.GetView();
    float w = static_cast<float>(input.windowSize.x);
    float h = static_cast<float>(input.windowSize.y);

    return sf::Vector2f(
        view.getCenter().x - view.getSize().x / 2.f + (input.mousePixelPos.x / w) * view.getSize().x,
        view.getCenter().y - view.getSize().y / 2.f + (input.mousePixelPos.y / h) * view.getSize().y);
}

void Level::Update(float dt, const LevelInput& input)
{
    m_stats.timeSpent += dt;
    m_map.Update(dt);
    UpdateCamera(dt, input);

    std::vector<NoiseEvent> noises;
    GameContext ctx = BuildContext(dt, input, noises);

    UpdateEntities(ctx);
    HandleOutOfBoundsScientists();

    if (m_boss != nullptr && m_boss->IsPossessed() && !m_finalPhase)
    {
        StartFinalPhase();
    }

    UpdateFinalPhase(ctx);
    UpdateBossGuardSpawns(dt);
    HandleBossLaserDamage(dt);
    UpdateBulletManager(ctx);
    HandleGunshotWitnesses(noises);
    HandleNoises(noises);

    HandleBullets();
    HandleTurretDashDamage();
    HandlePossession();
    HandleBossCorePossession();
    HandleEjection(ctx);
    HandleArmedReports();
    HandleItems(ctx);
    UpdateHeartbeat();

    CleanDeadEnemies();
    RemoveCollectedItems();
    CheckEndConditions();
}

GameContext Level::BuildContext(float dt,
                                const LevelInput& input,
                                std::vector<NoiseEvent>& noises)
{
    GameContext ctx;
    ctx.dt = dt;
    ctx.mousePos = MapMouseToWorld(input);
    ctx.levelMap = &m_map;
    ctx.audio = m_audio;
    ctx.bullets = &m_bullets;
    ctx.noises = &noises;
    ctx.playerAvatar = m_playerAvatar;
    ctx.avatarIsParasite = (m_playerAvatar == &m_parasite);
    return ctx;
}

void Level::UpdateEntities(const GameContext& ctx)
{
    m_parasite.Update(ctx);

    for (auto& enemy : m_hosts)
    {
        enemy->Update(ctx);
    }

    for (auto& syringe : m_syringes)
    {
        syringe->Update(ctx);
    }

    for (auto& armorPlate : m_armorPlates)
    {
        armorPlate->Update(ctx);
    }

    for (auto& turret : m_turrets)
    {
        turret->Update(ctx);
    }

    for (auto& generator : m_generators)
    {
        generator->Update(ctx);
    }

    if (m_boss)
    {
        m_boss->Update(ctx);
    }

    if (m_boss && (m_finalPhase || m_boss->IsPossessed()))
    {
        for (auto& minion : m_rushMinions)
        {
            minion->SetTargetX(m_boss->GetFeetPosition().x);
            minion->Update(ctx);
        }
    }
}

void Level::UpdateBulletManager(const GameContext& ctx)
{
    const std::vector<sf::Vector2i> brokenTiles = m_bullets.Update(ctx.dt, m_map);

    if (brokenTiles.empty())
    {
        return;
    }

    m_audio->PlaySound(SOUND_ID_BREAK_GLASS);

    if (ctx.noises == nullptr)
    {
        return;
    }

    float tileSize = static_cast<float>(m_map.GetTileSize());

    for (const sf::Vector2i& tile : brokenTiles)
    {
        sf::Vector2f noisePos(tile.x * tileSize + tileSize / 2.f,
                              tile.y * tileSize + tileSize / 2.f);
        ctx.noises->push_back({noisePos,
                               Config::MILITARY_GLASS_HEARING_RADIUS,
                               NoiseType::Glass,
                               nullptr,
                               false});
    }
}

void Level::HandleGunshotWitnesses(const std::vector<NoiseEvent>& noises)
{
    for (const NoiseEvent& noise : noises)
    {
        if (!noise.fromPlayer || noise.type != NoiseType::Gunshot)
        {
            continue;
        }

        Host* shooter = dynamic_cast<Host*>(noise.source);
        if (shooter == nullptr || shooter->IsDead() || !shooter->IsPlayerControlled())
        {
            continue;
        }

        for (auto& enemy : m_hosts)
        {
            if (enemy.get() == shooter || enemy->IsDead() || enemy->IsPlayerControlled())
            {
                continue;
            }

            ArmedHost* witness = dynamic_cast<ArmedHost*>(enemy.get());
            if (witness != nullptr && IsArmedWitness(*witness, shooter->GetPosition()))
            {
                witness->MarkHostileHost(shooter);
            }

            Scientist* scientist = dynamic_cast<Scientist*>(enemy.get());
            if (scientist != nullptr && scientist->CanSeePoint(m_map, shooter->GetPosition()))
            {
                scientist->WitnessGunshot(shooter, shooter->GetPosition());
            }
        }
    }
}

void Level::HandleNoises(const std::vector<NoiseEvent>& noises)
{
    for (const NoiseEvent& noise : noises)
    {
        for (auto& enemy : m_hosts)
        {
            if (enemy->IsDead() || enemy->IsPlayerControlled())
            {
                continue;
            }

            if (static_cast<const LivingEntity*>(enemy.get()) == noise.source)
            {
                continue;
            }

            ArmedHost* armedHost = dynamic_cast<ArmedHost*>(enemy.get());
            if (armedHost != nullptr)
            {
                if (armedHost->HasTarget() ||
                    !IsWithinRadius(armedHost->GetPosition(), noise.position, noise.radius))
                {
                    continue;
                }

                armedHost->HearNoise(noise);
                continue;
            }

            Scientist* scientist = dynamic_cast<Scientist*>(enemy.get());
            if (scientist != nullptr)
            {
                scientist->HearNoise(noise);
            }
        }
    }
}

void Level::HandleBullets()
{
    for (Bullet& bullet : m_bullets.GetBullets())
    {
        if (!bullet.active)
        {
            continue;
        }

        sf::FloatRect bulletBounds = BulletManager::GetBulletBounds(bullet);

        if (bullet.fromPlayer)
        {
            HandlePlayerBullet(bullet, bulletBounds);
        }
        else
        {
            HandleEnemyBullet(bullet, bulletBounds);
        }
    }
}

void Level::HandleEnemyBullet(Bullet& bullet, const sf::FloatRect& bounds)
{
    if (m_playerAvatar != nullptr && !m_playerAvatar->IsDead() &&
        bounds.intersects(m_playerAvatar->GetBounds()))
    {
        if (m_armorCharges > 0)
        {
            --m_armorCharges;
            bullet.active = false;
            return;
        }

        m_playerAvatar->TakeDamage(bullet.damage);
        bullet.active = false;

        if (!m_playerAvatar->IsDead())
        {
            PlayDamageSound(*m_playerAvatar);
        }

        return;
    }

    if (bullet.kind != BulletKind::Rocket)
    {
        return;
    }

    for (auto& enemy : m_hosts)
    {
        if (enemy->IsDead() || enemy.get() == m_currentHost)
        {
            continue;
        }

        if (!bounds.intersects(enemy->GetBounds()))
        {
            continue;
        }

        enemy->TakeDamage(bullet.damage);
        bullet.active = false;

        if (enemy->IsDead())
        {
            PlayDeathSound(*enemy);
        }
        else
        {
            enemy->OnDamagedFrom(bullet.origin);
            PlayDamageSound(*enemy);
        }

        return;
    }
}

int Level::CountLivingHosts() const
{
    int count = 0;
    for (const auto& host : m_hosts)
    {
        if (!host->IsDead())
        {
            ++count;
        }
    }

    return count;
}

void Level::UpdateBossGuardSpawns(float dt)
{
    if (m_boss == nullptr || m_boss->IsPossessed())
    {
        return;
    }

    const bool phaseOne = m_boss->IsShieldActive();
    const bool phaseTwo = m_boss->GetPhase() == Boss::Phase::Two;
    if (!phaseOne && !phaseTwo)
    {
        return;
    }

    m_bossGuardSpawnTimer -= dt;
    if (m_bossGuardSpawnTimer > 0.f)
    {
        return;
    }

    const int maxAlive = phaseOne ? 3 : 2;
    if (CountLivingHosts() >= maxAlive)
    {
        m_bossGuardSpawnTimer = 1.f;
        return;
    }

    static const sf::Vector2f spawnPoints[] = {
        sf::Vector2f(448.f, 734.f),
        sf::Vector2f(1024.f, 734.f),
        sf::Vector2f(1568.f, 734.f)
    };

    const int spawnCount = static_cast<int>(std::size(spawnPoints));
    sf::Vector2f spawnPoint = spawnPoints[m_bossGuardSpawnIndex % spawnCount];

    std::unique_ptr<Host> guard;
    if (m_bossGuardSpawnIndex % 2 == 0)
    {
        guard = std::make_unique<Security>(spawnPoint);
    }
    else
    {
        guard = std::make_unique<Military>(spawnPoint);
    }

    m_hosts.push_back(std::move(guard));
    ++m_bossGuardSpawnIndex;
    m_bossGuardSpawnTimer = phaseOne ? RandomUtils::Float(6.f, 8.f)
                                     : RandomUtils::Float(10.f, 13.f);
}

void Level::HandleBossLaserDamage(float dt)
{
    if (m_bossLaserDamageTimer > 0.f)
    {
        m_bossLaserDamageTimer -= dt;
    }

    if (m_boss == nullptr || m_playerAvatar == nullptr ||
        m_playerAvatar->IsDead() || !m_boss->IsLaserActive())
    {
        return;
    }

    if (!m_boss->LaserHits(m_playerAvatar->GetBounds()) ||
        m_bossLaserDamageTimer > 0.f)
    {
        return;
    }

    m_playerAvatar->TakeDamage(Config::BOSS_LASER_DAMAGE);
    m_bossLaserDamageTimer = Config::BOSS_LASER_DAMAGE_INTERVAL;

    if (!m_playerAvatar->IsDead())
    {
        PlayDamageSound(*m_playerAvatar);
    }
}

void Level::HandleTurretDashDamage()
{
    if (m_playerAvatar != &m_parasite || !m_parasite.IsDashing())
    {
        m_dashHitTurrets.clear();
        return;
    }

    for (auto& turret : m_turrets)
    {
        if (turret->IsDead() || !m_parasite.GetBounds().intersects(turret->GetBounds()))
        {
            continue;
        }

        if (std::find(m_dashHitTurrets.begin(), m_dashHitTurrets.end(), turret.get()) != m_dashHitTurrets.end())
        {
            continue;
        }

        turret->TakeDamage(Config::TURRET_DASH_DAMAGE);
        m_dashHitTurrets.push_back(turret.get());

        if (turret->IsDead())
        {
            const char* sound = turret->GetDeathSound();
            if (sound != nullptr && m_audio->HasSound(sound))
            {
                m_audio->PlaySound(sound);
            }
        }
        else
        {
            PlayDamageSound(*turret);
        }
    }
}

void Level::HandlePlayerBullet(Bullet& bullet, const sf::FloatRect& bounds)
{
    for (auto& minion : m_rushMinions)
    {
        if (minion->IsDead() || !bounds.intersects(minion->GetBounds()))
        {
            continue;
        }

        minion->TakeDamage(bullet.damage);
        bullet.active = false;
        return;
    }

    if (m_boss && m_boss->IsShieldActive() &&
        bounds.intersects(m_boss->GetShieldBounds()))
    {
        m_boss->OnShieldHit();
        bullet.active = false;
        return;
    }

    for (auto& generator : m_generators)
    {
        if (generator->IsDestroyed() || !bounds.intersects(generator->GetBounds()))
        {
            continue;
        }

        generator->TakeDamage(bullet.damage);
        bullet.active = false;

        if (m_boss)
        {
            m_boss->OnShieldHit();
        }

        if (generator->IsDestroyed())
        {
            if (AreAllGeneratorsDestroyed() && m_boss)
            {
                m_boss->OnGeneratorsDestroyed();
            }
        }
        else
        {
            PlayDamageSound(*generator);
        }

        return;
    }

    for (auto& turret : m_turrets)
    {
        if (turret->IsDead() || !bounds.intersects(turret->GetBounds()))
        {
            continue;
        }

        turret->TakeDamage(bullet.damage);
        bullet.active = false;

        if (turret->IsDead())
        {
            const char* sound = turret->GetDeathSound();
            if (sound != nullptr && m_audio->HasSound(sound))
            {
                m_audio->PlaySound(sound);
            }
        }
        else
        {
            PlayDamageSound(*turret);
        }

        return;
    }

    for (auto& enemy : m_hosts)
    {
        if (enemy->IsDead() || enemy.get() == m_currentHost)
        {
            continue;
        }

        if (!bounds.intersects(enemy->GetBounds()))
        {
            continue;
        }

        enemy->TakeDamage(bullet.damage);
        bullet.active = false;

        if (enemy->IsDead())
        {
            PlayDeathSound(*enemy);
        }
        else
        {
            enemy->OnDamagedFrom(bullet.origin);
            PlayDamageSound(*enemy);
        }

        break;
    }
}

bool Level::AreAllGeneratorsDestroyed() const
{
    if (m_generators.empty())
    {
        return false;
    }

    for (const auto& generator : m_generators)
    {
        if (!generator->IsDestroyed())
        {
            return false;
        }
    }

    return true;
}

void Level::PlayDamageSound(const LivingEntity& entity)
{
    const char* sound = entity.GetDamageSound();
    if (sound != nullptr && m_audio->HasSound(sound))
    {
        m_audio->PlaySound(sound);
    }
}

void Level::PlayDeathSound(const Character& entity)
{
    const char* sound = entity.GetDeathSound();
    if (sound != nullptr && m_audio->HasSound(sound))
    {
        m_audio->PlaySound(sound);
    }
}

void Level::HandlePossession()
{
    if (!CanPossessHost())
    {
        return;
    }

    for (auto& enemy : m_hosts)
    {
        if (enemy->IsDead() || !m_parasite.GetBounds().intersects(enemy->GetBounds()))
        {
            continue;
        }

        PossessHost(enemy.get());
        break;
    }
}

int Level::GetAliveRushMinions() const
{
    int count = 0;
    for (const auto& minion : m_rushMinions)
    {
        if (!minion->IsDead())
        {
            ++count;
        }
    }
    return count;
}

void Level::StartFinalPhase()
{
    m_finalPhase = true;
    m_bossVictory = false;
    m_bossDefeat = false;
    m_finalWave = 1;
    m_waveRemaining = 12;
    m_waveSpawnTimer = 1.2f;
    m_rushSpawnSide = 0;
    m_bossVictoryTimer = 0.f;
    m_bossDefeatTimer = 0.f;

    m_parasite.SetPlayerControlled(false);
    m_parasite.ResetMovement();
    m_playerAvatar = m_boss.get();
    m_currentHost = nullptr;
    m_timeInCurrentHost = 0.f;
    m_armorCharges = 0;

    m_bullets.Clear();
    m_rushMinions.clear();

    m_boss->SetAutonomous(false);
    m_boss->SetPlayerControlled(true);
}

void Level::SpawnRushMinion()
{
    if (m_boss == nullptr)
    {
        return;
    }

    const float mapWidth = m_map.GetWidthInPixels();
    const float bossX = m_boss->GetFeetPosition().x;
    const int spawnIndex = m_rushSpawnSide;
    const bool spawnLeft = (spawnIndex % 2) == 0;
    ++m_rushSpawnSide;

    float x = spawnLeft ? std::max(96.f, bossX - 520.f)
                        : std::min(mapWidth - 96.f, bossX + 520.f);

    bool military = false;
    if (m_finalWave == 1)
    {
        military = (spawnIndex % 3 == 2);
    }
    else if (m_finalWave == 2)
    {
        military = (spawnIndex % 2 == 1);
    }
    else
    {
        military = (spawnIndex % 5 >= 2);
    }

    RushMinion::Kind kind = military ? RushMinion::Kind::Military
                                     : RushMinion::Kind::Security;
    float baseSpeed = military ? Config::RUSH_MINION_MILITARY_SPEED
                               : Config::RUSH_MINION_SECURITY_SPEED;
    float speed = baseSpeed + RandomUtils::Float(-10.f, 14.f);

    m_rushMinions.push_back(
        std::make_unique<RushMinion>(sf::Vector2f(x, 734.f), speed, kind));
}

void Level::UpdateFinalPhase(const GameContext& ctx)
{
    if (!m_finalPhase || m_boss == nullptr)
    {
        return;
    }

    if (m_bossDefeat)
    {
        m_bossDefeatTimer += ctx.dt;

        if (m_bossDefeatTimer >= 1.4f && m_bossDefeatTimer - ctx.dt < 1.4f)
        {
            m_boss->PlayAnimation("explosion", true);
        }

        if (m_bossDefeatTimer >= 2.6f && m_result == LevelResult::None)
        {
            m_result = LevelResult::Failed;
        }
        return;
    }

    if (m_bossVictory)
    {
        m_bossVictoryTimer += ctx.dt;

        if (m_bossVictoryTimer >= 1.1f && m_bossVictoryTimer - ctx.dt < 1.1f)
        {
            m_boss->PlayAnimation("explosion", true);
        }
        else if (m_bossVictoryTimer >= 2.1f &&
                 m_bossVictoryTimer - ctx.dt < 2.1f)
        {
            m_boss->PlayAnimation("wreck_idle", true);
        }

        if (m_bossVictoryTimer >= 3.0f && m_result == LevelResult::None)
        {
            if (m_audio != nullptr)
            {
                m_audio->StopSound(Config::SOUND_ID_HEARTBEAT);
                m_audio->PlaySound(Config::SOUND_ID_WIN);
            }
            m_result = LevelResult::Completed;
        }
        return;
    }

    if (m_boss->IsDead())
    {
        m_bossDefeat = true;
        m_bossDefeatTimer = 0.f;
        m_rushMinions.clear();
        if (m_audio != nullptr)
        {
            m_audio->StopSound(Config::SOUND_ID_HEARTBEAT);
            m_audio->PlaySound(Config::SOUND_ID_LOSE);
        }
        return;
    }

    for (auto& minion : m_rushMinions)
    {
        if (minion->IsDead())
        {
            continue;
        }

        if (minion->DealsContactDamage() &&
            minion->CanContact() &&
            minion->GetBounds().intersects(m_boss->GetBounds()))
        {
            m_boss->TakeDamage(Config::BOSS_FINAL_CONTACT_DAMAGE);
            minion->RegisterContact();
        }
    }

    if (m_boss->IsPlayerLaserActive())
    {
        for (auto& minion : m_rushMinions)
        {
            if (!minion->IsDead() &&
                m_boss->LaserHits(minion->GetBounds()))
            {
                minion->TakeDamage(Config::BOSS_FINAL_LASER_DPS * ctx.dt);
            }
        }
    }

    m_rushMinions.erase(
        std::remove_if(m_rushMinions.begin(), m_rushMinions.end(),
            [](const std::unique_ptr<RushMinion>& minion)
            {
                return minion->IsDead();
            }),
        m_rushMinions.end());

    if (m_waveRemaining > 0)
    {
        m_waveSpawnTimer -= ctx.dt;

        if (m_waveSpawnTimer <= 0.f &&
            GetAliveRushMinions() < Config::BOSS_FINAL_MAX_ALIVE)
        {
            SpawnRushMinion();
            --m_waveRemaining;
            m_waveSpawnTimer = Config::BOSS_FINAL_SPAWN_INTERVAL;
        }
    }

    if (m_waveRemaining == 0 && m_rushMinions.empty())
    {
        if (m_finalWave < 3)
        {
            ++m_finalWave;
            m_waveRemaining = (m_finalWave == 2) ? 20 : 30;
            m_waveSpawnTimer = Config::BOSS_FINAL_WAVE_DELAY;
        }
        else
        {
            StartBossVictory();
        }
    }
}

void Level::StartBossVictory()
{
    m_bossVictory = true;
    m_bossVictoryTimer = 0.f;
    m_boss->StopPlayerAttacks();
    m_boss->SetPlayerControlled(false);
    m_boss->PlayAnimation("overheat", true);
    m_rushMinions.clear();
}

void Level::HandleBossCorePossession()
{
    if (m_boss == nullptr || !m_boss->IsCoreExposed())
    {
        return;
    }

    if (m_playerAvatar != &m_parasite || m_parasite.IsDead() ||
        !m_parasite.IsDashing())
    {
        return;
    }

    if (!m_parasite.GetBounds().intersects(m_boss->GetCoreBounds()))
    {
        return;
    }

    m_parasite.ResetMovement();
    m_boss->OnCoreHit();
}

bool Level::CanPossessHost() const
{
    return m_playerAvatar == &m_parasite && m_parasite.IsDashing();
}

void Level::PossessHost(Host* host)
{
    m_parasite.SetPlayerControlled(false);
    m_parasite.ResetMovement();

    host->SetPlayerControlled(true);
    host->ResetDecayTimer();
    host->OnPossessed();

    m_playerAvatar = host;
    m_currentHost = host;
    m_timeInCurrentHost = 0.f;

    HandlePossessionWitnesses(host);

    m_stats.hostsPossessed++;
    m_audio->PlaySound(SOUND_ID_HOST);
}

void Level::HandlePossessionWitnesses(Host* possessedHost)
{
    sf::Vector2f possessionPos = possessedHost->GetPosition();

    for (auto& enemy : m_hosts)
    {
        if (enemy.get() == possessedHost || enemy->IsDead() || enemy->IsPlayerControlled())
        {
            continue;
        }

        ArmedHost* armedHost = dynamic_cast<ArmedHost*>(enemy.get());
        if (armedHost != nullptr && IsArmedWitness(*armedHost, possessionPos))
        {
            armedHost->MarkHostileHost(possessedHost);
        }

        Scientist* scientist = dynamic_cast<Scientist*>(enemy.get());
        if (scientist != nullptr &&
            IsWithinRadius(scientist->GetPosition(),
                           possessionPos,
                           Config::SCIENTIST_THREAT_WITNESS_RADIUS) &&
            scientist->CanSeePoint(m_map, possessionPos))
        {
            scientist->WitnessPossession(possessedHost, possessionPos);
        }
    }

    for (auto& turret : m_turrets)
    {
        if (turret->IsDead() || !turret->CanSeePoint(m_map, possessionPos))
        {
            continue;
        }

        turret->OnPossessionWitness(possessedHost);
    }
}

bool Level::IsArmedWitness(const ArmedHost& armedHost, const sf::Vector2f& position) const
{
    return armedHost.HasTarget() || armedHost.CanSeePoint(m_map, position);
}

void Level::HandleArmedReports()
{
    bool reportingHost = m_currentHost != nullptr &&
                         m_playerAvatar == m_currentHost &&
                         !m_currentHost->IsDead();
    bool reportingParasite = m_currentHost == nullptr &&
                             m_playerAvatar == &m_parasite &&
                             !m_parasite.IsDead();

    if (!reportingHost && !reportingParasite)
    {
        return;
    }

    Host* targetHost = reportingHost ? m_currentHost : nullptr;
    sf::Vector2f targetPosition = reportingHost ? m_currentHost->GetPosition()
                                                : m_parasite.GetPosition();

    for (auto& enemy : m_hosts)
    {
        ArmedHost* reporter = dynamic_cast<ArmedHost*>(enemy.get());
        if (!CanArmedReport(reporter, reportingHost))
        {
            continue;
        }

        reporter->MarkReportSent();
        ReportToNearbyAllies(enemy.get(), *reporter, targetHost, targetPosition);
    }
}

bool Level::CanArmedReport(const ArmedHost* reporter, bool reportingHost) const
{
    if (reporter == nullptr || reporter->IsDead() || reporter->IsPlayerControlled())
    {
        return false;
    }

    if (!reporter->HasTarget() || !reporter->CanReport())
    {
        return false;
    }

    return !reportingHost || reporter->GetKnownHostileHost() == m_currentHost;
}

void Level::ReportToNearbyAllies(const Host* reporterOwner,
                                 const ArmedHost& reporter,
                                 Host* targetHost,
                                 const sf::Vector2f& targetPosition)
{
    sf::Vector2f reporterPos = reporter.GetPosition();
    float reportRadius = reporter.GetReportRadius();

    for (auto& other : m_hosts)
    {
        if (other.get() == reporterOwner || other->IsDead() || other->IsPlayerControlled())
        {
            continue;
        }

        if (!IsWithinRadius(other->GetPosition(), reporterPos, reportRadius))
        {
            continue;
        }

        ArmedHost* ally = dynamic_cast<ArmedHost*>(other.get());
        if (ally != nullptr)
        {
            if (targetHost != nullptr)
            {
                ally->ReceiveReport(targetHost, targetPosition);
            }
            else
            {
                ally->ReceiveParasiteReport(targetPosition);
            }
            continue;
        }

        Scientist* scientist = dynamic_cast<Scientist*>(other.get());
        if (scientist != nullptr)
        {
            scientist->ReceiveReport(targetHost, targetPosition);
        }
    }

    for (auto& turret : m_turrets)
    {
        if (turret->IsDead() ||
            !IsWithinRadius(turret->GetPosition(), reporterPos, reportRadius))
        {
            continue;
        }

        if (targetHost != nullptr)
        {
            turret->ReceiveReport(targetHost, targetPosition);
        }
        else
        {
            turret->ReceiveParasiteReport(targetPosition);
        }
    }
}

void Level::HandleEjection(const GameContext& ctx)
{
    if (m_currentHost == nullptr || m_playerAvatar != m_currentHost)
        return;

    m_timeInCurrentHost += ctx.dt;

    bool manualEject = GameKeyboard::IsEjectKeyPressed();
    bool timeOut = (m_currentHost->GetDecayTimer() <= 0.f);
    bool hostDead = m_currentHost->IsDead();

    if (manualEject && m_timeInCurrentHost < Config::COOLDOWN_IN_HOST)
        manualEject = false;

    if (manualEject || timeOut || hostDead)
    {
        sf::Vector2f ejectPosition = m_currentHost->GetPosition();
        bool hostDiedNow = !hostDead && (manualEject || timeOut);

        m_currentHost->SetPlayerControlled(false);
        m_currentHost->OnEjected();

        if (hostDiedNow)
        {
            m_currentHost->Kill();
        }

        if (hostDiedNow || hostDead)
        {
            const char* sound = m_currentHost->GetDeathSound();
            if (ctx.audio->HasSound(sound))
            {
                ctx.audio->PlaySound(sound);
            }
        }

        m_parasite.SetPosition(ejectPosition);
        m_parasite.ResetMovement();
        m_parasite.SetPlayerControlled(true);

        if (manualEject)
            m_parasite.ForceDash(ctx);

        m_playerAvatar = &m_parasite;
        m_currentHost = nullptr;
        m_timeInCurrentHost = 0.f;
    }
}

void Level::HandleItems(const GameContext& ctx)
{
    for (auto& syringe : m_syringes)
    {
        if (syringe->IsCollected())
            continue;

        if (m_playerAvatar->GetBounds().intersects(syringe->GetBounds()))
        {
            if (m_currentHost != nullptr && m_playerAvatar == m_currentHost)
            {
                syringe->Collect();
                m_stats.syringesCollected++;
                m_currentHost->AddDecayTime(Config::SYRINGE_DECAY_RESTORE);
                ctx.audio->PlaySound(SOUND_ID_COLLECT);
            }
        }
    }

    for (auto& armorPlate : m_armorPlates)
    {
        if (armorPlate->IsCollected())
            continue;

        if (m_armorCharges >= Config::ARMOR_PLATE_MAX_CHARGES)
            continue;

        if (m_playerAvatar->GetBounds().intersects(armorPlate->GetBounds()))
        {
            armorPlate->Collect();
            m_armorCharges = std::min(m_armorCharges + 1,
                                      Config::ARMOR_PLATE_MAX_CHARGES);
            ctx.audio->PlaySound(SOUND_ID_COLLECT);
        }
    }
}

bool Level::IsInDanger() const
{
    if (m_currentHost != nullptr && m_playerAvatar == m_currentHost)
    {
        return !m_currentHost->IsDead() &&
               m_currentHost->GetDecayTimer() <= Config::HOST_DANGER_THRESHOLD;
    }

    return !m_parasite.IsDead() &&
           m_parasite.GetLife() <= Config::PARASITE_DANGER_HEALTH;
}

void Level::UpdateHeartbeat()
{
    if (m_audio == nullptr)
        return;

    if (IsInDanger())
    {
        m_audio->PlaySound(SOUND_ID_HEARTBEAT, true);
    }
    else
    {
        m_audio->StopSound(SOUND_ID_HEARTBEAT);
    }
}

void Level::CleanDeadEnemies()
{
    for (auto it = m_hosts.begin(); it != m_hosts.end(); )
    {
        if (CanRemoveHost(**it))
        {
            Host* host = it->get();

            for (auto& other : m_hosts)
            {
                if (other.get() == host)
                {
                    continue;
                }

                ArmedHost* armed = dynamic_cast<ArmedHost*>(other.get());
                if (armed != nullptr)
                {
                    armed->ForgetHost(host);
                    continue;
                }

                Scientist* scientist = dynamic_cast<Scientist*>(other.get());
                if (scientist != nullptr)
                {
                    scientist->ForgetHost(host);
                }
            }

            for (auto& turret : m_turrets)
            {
                turret->ForgetHost(host);
            }

            m_bullets.ForgetTarget(host);
            it = m_hosts.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

bool Level::CanRemoveHost(const Host& host) const
{
    return host.IsDead() &&
           host.GetCorpseTime() >= Config::CORPSE_LINGER_TIME &&
           &host != m_currentHost;
}

void Level::RemoveCollectedItems()
{
    for (auto it = m_syringes.begin(); it != m_syringes.end(); )
    {
        if ((*it)->IsCollected())
        {
            it = m_syringes.erase(it);
        }
        else
        {
            ++it;
        }
    }

    for (auto it = m_armorPlates.begin(); it != m_armorPlates.end(); )
    {
        if ((*it)->IsCollected())
        {
            it = m_armorPlates.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

int Level::CountLivingScientists() const
{
    int count = 0;
    for (const auto& host : m_hosts)
    {
        if (!host->IsDead() && dynamic_cast<Scientist*>(host.get()) != nullptr)
        {
            ++count;
        }
    }
    return count;
}

int Level::GetScientistsAlive() const
{
    return CountLivingScientists();
}

void Level::HandleOutOfBoundsScientists()
{
    const float mapWidth = m_map.GetWidthInPixels();
    const float mapHeight = m_map.GetHeightInPixels();

    for (auto& host : m_hosts)
    {
        if (host->IsDead() || dynamic_cast<Scientist*>(host.get()) == nullptr)
        {
            continue;
        }

        const sf::Vector2f position = host->GetPosition();
        if (position.x < 0.f || position.x > mapWidth ||
            position.y < 0.f || position.y > mapHeight)
        {
            host->Kill();
        }
    }
}

void Level::CheckEndConditions()
{
    if (m_result != LevelResult::None)
        return;

    bool isParasiteDead = (m_parasite.GetLife() <= 0.f);
    bool fellIntoPit = (m_playerAvatar->GetPosition().y > m_map.GetHeightInPixels());

    if (isParasiteDead || fellIntoPit)
    {
        m_failReason = isParasiteDead ? LevelFailReason::ParasiteDead
                                      : LevelFailReason::FellIntoPit;
        m_audio->StopSound(SOUND_ID_HEARTBEAT);
        m_audio->PlaySound(SOUND_ID_LOSE);
        m_audio->PlaySound(SOUND_ID_DEATH);
        m_result = LevelResult::Failed;
        return;
    }

    if (m_boss == nullptr && m_totalScientists > 0 && CountLivingScientists() == 0)
    {
        m_failReason = LevelFailReason::AllScientistsDead;
        m_audio->StopSound(SOUND_ID_HEARTBEAT);
        m_audio->PlaySound(SOUND_ID_LOSE);
        m_result = LevelResult::Failed;
        return;
    }

    if (m_map.IsIntersectingWith(m_playerAvatar->GetBounds(), BlockNames::Elevator))
    {
        int access = m_playerAvatar->GetProperties().GetInt("access_level", 0);
        if (access >= 1)
        {
            m_failReason = LevelFailReason::None;
            m_audio->StopSound(SOUND_ID_HEARTBEAT);
            m_audio->PlaySound(SOUND_ID_WIN);
            m_result = LevelResult::Completed;
        }
    }
}

bool Level::IsAvatarInElevator() const
{
    return m_map.IsIntersectingWith(m_playerAvatar->GetBounds(), BlockNames::Elevator);
}

void Level::DrawHosts(sf::RenderWindow& window, bool dead)
{
    for (auto& enemy : m_hosts)
    {
        if (enemy->IsDead() == dead)
        {
            enemy->Draw(window);
        }
    }
}

void Level::Draw(sf::RenderWindow& window)
{
    m_map.Draw(window);

    for (auto& generator : m_generators)
    {
        generator->Draw(window);
    }

    DrawHosts(window, true);

    if (m_boss)
    {
        m_boss->Draw(window);
    }

    for (auto& minion : m_rushMinions)
    {
        minion->Draw(window);
    }

    for (auto& turret : m_turrets)
    {
        turret->Draw(window);
    }

    DrawHosts(window, false);

    for (auto& syringe : m_syringes)
    {
        syringe->Draw(window);
    }

    for (auto& armorPlate : m_armorPlates)
    {
        armorPlate->Draw(window);
    }

    if (m_parasite.IsPlayerControlled())
    {
        m_parasite.Draw(window);
    }

    m_bullets.Draw(window);
}