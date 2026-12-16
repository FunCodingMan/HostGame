#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <memory>

class Map;
class Host;
class Syringe;
class ArmorPlate;
class Turret;
class Boss;
class Generator;

class LevelLoader
{
public:
    static void LoadEnemies(const std::string& path,
                            std::vector<std::unique_ptr<Host>>& out,
                            const Map& map);

    static void LoadSyringes(const std::string& path,
                             std::vector<std::unique_ptr<Syringe>>& out,
                             const Map& map);

    static void LoadArmorPlates(const std::string& path,
                                std::vector<std::unique_ptr<ArmorPlate>>& out,
                                const Map& map);

    static void LoadTurrets(const std::string& path,
                            std::vector<std::unique_ptr<Turret>>& out,
                            const Map& map);

    static std::unique_ptr<Boss> LoadBoss(const std::string& path, const Map& map);

    static void LoadGenerators(const std::string& path,
                               std::vector<std::unique_ptr<Generator>>& out,
                               const Map& map);

    static bool LoadParasiteSpawn(const std::string& path,
                                  const Map& map,
                                  sf::Vector2f& outPosition);

private:
    template <typename ItemType>
    static void LoadItems(const std::string& path,
                          std::vector<std::unique_ptr<ItemType>>& out,
                          const Map& map,
                          float hitboxSize,
                          const char* itemName);

    static bool IsBoundsBlocked(const Map& map, const sf::FloatRect& bounds);
};