#include "Core/LevelLoader/LevelLoader.hpp"
#include "Core/Map/Map.hpp"
#include "Core/Config.hpp"
#include "Entities/Host/Host.hpp"
#include "Entities/Scientist/Scientist.hpp"
#include "Entities/Military/Military.hpp"
#include "Entities/Security/Security.hpp"
#include "Entities/Items/Syringe/Syringe.hpp"
#include "Entities/Items/ArmorPlate/ArmorPlate.hpp"
#include "Entities/Turret/Turret.hpp"
#include "Entities/Boss/Boss.hpp"
#include "Entities/Generator/Generator.hpp"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>

bool LevelLoader::IsBoundsBlocked(const Map& map, const sf::FloatRect& bounds)
{
    const float ts = static_cast<float>(Config::WORLD_TILE_SIZE);

    int minX = static_cast<int>(std::floor(bounds.left / ts));
    int maxX = static_cast<int>(std::floor((bounds.left + bounds.width)  / ts));
    int minY = static_cast<int>(std::floor(bounds.top / ts));
    int maxY = static_cast<int>(std::floor((bounds.top  + bounds.height) / ts));

    for (int ty = minY; ty <= maxY; ++ty)
    {
        for (int tx = minX; tx <= maxX; ++tx)
        {
            if (map.IsSolid(tx, ty, Config::EntityType::Parasite))
            {
                return true;
            }
        }
    }

    return false;
}

bool LevelLoader::LoadParasiteSpawn(const std::string& path,
                                    const Map& map,
                                    sf::Vector2f& outPosition)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        return false;
    }

    const float halfW = Config::PARASITE_HITBOX_WIDTH / 2.f;
    const float halfH = Config::PARASITE_HITBOX_HEIGHT / 2.f;
    const float mapW = map.GetWidthInPixels();
    const float mapH = map.GetHeightInPixels();

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        ++lineNum;
        if (line.empty() || line[0] == '#') continue;

        std::istringstream ss(line);
        float x = 0.f;
        float y = 0.f;
        if (!(ss >> x >> y))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " invalid format (expected 'x y')\n";
            continue;
        }

        sf::FloatRect bounds(x - halfW, y - halfH,
                             Config::PARASITE_HITBOX_WIDTH,
                             Config::PARASITE_HITBOX_HEIGHT);
        if (bounds.left < 0.f || bounds.top < 0.f ||
            bounds.left + bounds.width > mapW ||
            bounds.top + bounds.height > mapH)
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn parasite at (" << x << "," << y
                      << "): hitbox is outside map bounds\n";
            continue;
        }
        if (IsBoundsBlocked(map, bounds))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn parasite at (" << x << "," << y
                      << "): hitbox overlaps a solid tile\n";
            continue;
        }

        outPosition = sf::Vector2f(x, y);
        return true;
    }
    return false;
}

void LevelLoader::LoadEnemies(const std::string& path,
                              std::vector<std::unique_ptr<Host>>& out,
                              const Map& map)
{
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[LevelLoader] Cannot open enemies file '" << path << "'\n";
        return;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        ++lineNum;
        if (line.empty() || line[0] == '#') continue;

        std::istringstream ss(line);
        std::string type;
        float x, y;
        if (!(ss >> type >> x >> y))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " invalid format (expected 'Type x y [decay]')\n";
            continue;
        }

        sf::Vector2f pos(x, y);
        std::unique_ptr<Host> enemy;
        if (type == "Scientist")
        {
            enemy = std::make_unique<Scientist>(pos);
        } 
        else if (type == "Military")
        {
            enemy = std::make_unique<Military>(pos);
        }
        else if (type == "Security")
        {
            enemy = std::make_unique<Security>(pos);
        }
        else
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " unknown enemy type '" << type << "'\n";
            continue;
        }

        float customDecay = 0.f;
        if (ss >> customDecay) enemy->SetMaxDecayTime(customDecay);

        if (IsBoundsBlocked(map, enemy->GetBounds()))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn " << type << " at (" << x << "," << y
                      << "): hitbox overlaps a solid tile\n";
            continue;
        }

        out.push_back(std::move(enemy));
    }
}

template <typename ItemType>
void LevelLoader::LoadItems(const std::string& path,
                            std::vector<std::unique_ptr<ItemType>>& out,
                            const Map& map,
                            float hitboxSize,
                            const char* itemName)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "[LevelLoader] Cannot open items file '" << path << "'\n";
        return;
    }

    const float half = hitboxSize / 2.f;
    std::string line;
    int lineNum = 0;
    while (std::getline(file, line)) {
        ++lineNum;
        if (line.empty() || line[0] == '#') continue;

        std::istringstream ss(line);
        float x, y;
        if (!(ss >> x >> y))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " invalid format (expected 'x y')\n";
            continue;
        }

        sf::FloatRect bounds(x - half, y - half, hitboxSize, hitboxSize);
        if (IsBoundsBlocked(map, bounds))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn " << itemName << " at (" << x << "," << y
                      << "): hitbox overlaps a solid tile\n";
            continue;
        }

        out.push_back(std::make_unique<ItemType>(sf::Vector2f(x, y)));
    }
}

void LevelLoader::LoadSyringes(const std::string& path,
                               std::vector<std::unique_ptr<Syringe>>& out,
                               const Map& map)
{
    LoadItems(path, out, map, Config::SYRINGE_HITBOX_SIZE, "syringe");
}

void LevelLoader::LoadArmorPlates(const std::string& path,
                                  std::vector<std::unique_ptr<ArmorPlate>>& out,
                                  const Map& map)
{
    LoadItems(path, out, map, Config::ARMOR_PLATE_HITBOX_SIZE, "armor plate");
}

void LevelLoader::LoadTurrets(const std::string& path,
                              std::vector<std::unique_ptr<Turret>>& out,
                              const Map& map)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        std::cerr << "[LevelLoader] Cannot open turrets file '" << path << "'\n";
        return;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line))
    {
        ++lineNum;
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        std::istringstream ss(line);
        float x = 0.f;
        float y = 0.f;
        if (!(ss >> x >> y))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " invalid format (expected 'x y [health]')\n";
            continue;
        }

        float health = Config::TURRET_MAX_HEALTH;
        ss >> health;

        std::unique_ptr<Turret> turret = std::make_unique<Turret>(sf::Vector2f(x, y), health);
        if (IsBoundsBlocked(map, turret->GetBounds()))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn turret at (" << x << "," << y
                      << "): hitbox overlaps a solid tile\n";
            continue;
        }

        out.push_back(std::move(turret));
    }
}
std::unique_ptr<Boss> LevelLoader::LoadBoss(const std::string& path, const Map& map)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        return nullptr;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line))
    {
        ++lineNum;
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        std::istringstream ss(line);
        float x = 0.f;
        float y = 0.f;
        if (!(ss >> x >> y))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " invalid format (expected 'x y')\n";
            continue;
        }

        const sf::Vector2f feetPosition(x, y);
        sf::FloatRect bounds(x - Config::BOSS_HITBOX_WIDTH / 2.f,
                             y - Config::BOSS_HITBOX_HEIGHT,
                             Config::BOSS_HITBOX_WIDTH,
                             Config::BOSS_HITBOX_HEIGHT);

        const float mapW = map.GetWidthInPixels();
        const float mapH = map.GetHeightInPixels();
        if (bounds.left < 0.f || bounds.top < 0.f ||
            bounds.left + bounds.width > mapW || bounds.top + bounds.height > mapH)
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn boss at (" << x << "," << y
                      << "): hitbox is outside map bounds\n";
            continue;
        }

        sf::FloatRect collisionBounds = bounds;
        collisionBounds.height -= 1.f;
        if (IsBoundsBlocked(map, collisionBounds))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn boss at (" << x << "," << y
                      << "): hitbox overlaps a solid tile\n";
            continue;
        }

        return std::make_unique<Boss>(feetPosition);
    }

    return nullptr;
}

void LevelLoader::LoadGenerators(const std::string& path,
                                 std::vector<std::unique_ptr<Generator>>& out,
                                 const Map& map)
{
    std::ifstream file(path);
    if (!file.is_open())
    {
        return;
    }

    std::string line;
    int lineNum = 0;
    while (std::getline(file, line))
    {
        ++lineNum;
        if (line.empty() || line[0] == '#')
        {
            continue;
        }

        std::istringstream ss(line);
        float x = 0.f;
        float y = 0.f;
        if (!(ss >> x >> y))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " invalid format (expected 'x y [health]')\n";
            continue;
        }

        float health = Config::GENERATOR_MAX_HEALTH;
        ss >> health;

        std::unique_ptr<Generator> generator =
            std::make_unique<Generator>(sf::Vector2f(x, y), health);

        if (IsBoundsBlocked(map, generator->GetBounds()))
        {
            std::cerr << "[LevelLoader] " << path << ":" << lineNum
                      << " cannot spawn generator at (" << x << "," << y
                      << "): hitbox overlaps a solid tile\n";
            continue;
        }

        out.push_back(std::move(generator));
    }
}
