#include "Core/AI/AiNavigation.hpp"
#include "Core/Map/Map.hpp"
#include "Core/Utils/Raycast/Raycast.hpp"
#include <algorithm>
#include <cmath>

namespace
{
    bool IsSolidAt(const Map& map, Config::EntityType entityType, float x, float y)
    {
        const float tileSize = static_cast<float>(map.GetTileSize());
        const int tileX = static_cast<int>(std::floor(x / tileSize));
        const int tileY = static_cast<int>(std::floor(y / tileSize));
        return map.IsSolid(tileX, tileY, entityType);
    }
}

bool AiNavigation::HasLineOfSight(const Map& map,
                                  const sf::Vector2f& from,
                                  const sf::Vector2f& to)
{
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float distance = std::hypot(dx, dy);

    if (distance <= 0.001f)
    {
        return true;
    }

    return Raycast::CanSee(map, from, to, distance + 1.f, -2.f, sf::Vector2f(0.f, 0.f));
}

bool AiNavigation::IsBlockedAhead(const Map& map,
                                  Config::EntityType entityType,
                                  const sf::FloatRect& bounds,
                                  int direction)
{
    const float aheadX = direction > 0 ? bounds.left + bounds.width + 4.f
                                       : bounds.left - 4.f;

    const bool wallAhead = IsSolidAt(map, entityType, aheadX,
                                     bounds.top + bounds.height * 0.5f);
    const bool groundAhead = IsSolidAt(map, entityType, aheadX,
                                       bounds.top + bounds.height + 4.f);

    return wallAhead || !groundAhead;
}

bool AiNavigation::IsStandingAt(const Map& map,
                                Config::EntityType entityType,
                                const sf::FloatRect& bounds)
{
    const float tileSize = static_cast<float>(map.GetTileSize());

    const int minX = static_cast<int>(std::floor(bounds.left / tileSize));
    const int maxX = static_cast<int>(std::floor((bounds.left + bounds.width) / tileSize));
    const int minY = static_cast<int>(std::floor(bounds.top / tileSize));
    const int maxY = static_cast<int>(std::floor((bounds.top + bounds.height) / tileSize));

    for (int y = minY; y <= maxY; ++y)
    {
        for (int x = minX; x <= maxX; ++x)
        {
            if (map.IsSolid(x, y, entityType))
            {
                return false;
            }
        }
    }

    const float footX = bounds.left + bounds.width * 0.5f;
    const float footY = bounds.top + bounds.height + 4.f;
    return IsSolidAt(map, entityType, footX, footY);
}

bool AiNavigation::FindSafeSpot(const Map& map,
                                Config::EntityType entityType,
                                const sf::FloatRect& currentBounds,
                                const sf::Vector2f& threatPosition,
                                float maxTravelDistance,
                                sf::Vector2f& outSpot)
{
    const float centerX = currentBounds.left + currentBounds.width * 0.5f;
    const float centerY = currentBounds.top + currentBounds.height * 0.5f;
    const float currentDistance =
        std::hypot(centerX - threatPosition.x, centerY - threatPosition.y);
    const float threatOffsetX = threatPosition.x - centerX;

    const float step = Config::AI_HIDE_SAMPLE_STEP;
    const int maxSteps = static_cast<int>(std::ceil(maxTravelDistance / step));

    float bestScore = -1e9f;
    bool found = false;
    sf::Vector2f bestSpot(centerX, centerY);

    for (int direction : {-1, 1})
    {
        for (int i = 1; i <= maxSteps; ++i)
        {
            const float travel = static_cast<float>(i) * step;
            const float candidateX = centerX + static_cast<float>(direction) * travel;

            if (threatOffsetX * static_cast<float>(direction) > 0.f &&
                (candidateX - threatPosition.x) * static_cast<float>(direction) >= 0.f)
            {
                break;
            }

            sf::FloatRect candidateBounds = currentBounds;
            candidateBounds.left += candidateX - centerX;

            if (!IsStandingAt(map, entityType, candidateBounds))
            {
                break;
            }

            const float candidateDistance =
                std::hypot(candidateX - threatPosition.x, centerY - threatPosition.y);

            if (candidateDistance <= currentDistance + 4.f)
            {
                continue;
            }

            const sf::Vector2f candidateEye(candidateX, centerY - 8.f);
            const bool exposed = HasLineOfSight(map, threatPosition, candidateEye);

            float score = (exposed ? 0.f : Config::AI_HIDE_COVER_BONUS) +
                          candidateDistance -
                          travel * Config::AI_HIDE_TRAVEL_WEIGHT;

            if (score > bestScore)
            {
                bestScore = score;
                bestSpot = sf::Vector2f(candidateX, centerY);
                found = true;
            }
        }
    }

    if (found)
    {
        outSpot = bestSpot;
    }
    return found;
}
