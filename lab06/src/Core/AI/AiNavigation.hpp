#pragma once
#include <SFML/Graphics.hpp>
#include "Core/Config.hpp"

class Map;

namespace AiNavigation
{
    bool HasLineOfSight(const Map& map, const sf::Vector2f& from, const sf::Vector2f& to);

    bool IsBlockedAhead(const Map& map, Config::EntityType entityType,
                        const sf::FloatRect& bounds, int direction);

    bool IsStandingAt(const Map& map, Config::EntityType entityType,
                      const sf::FloatRect& bounds);

    bool FindSafeSpot(const Map& map, Config::EntityType entityType,
                      const sf::FloatRect& currentBounds,
                      const sf::Vector2f& threatPosition,
                      float maxTravelDistance,
                      sf::Vector2f& outSpot);
}
