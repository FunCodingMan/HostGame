#pragma once
#include <SFML/System/Vector2.hpp>

class LivingEntity;

enum class NoiseType
{
    Gunshot,
    Glass
};

struct NoiseEvent
{
    sf::Vector2f position{0.f, 0.f};
    float radius = 0.f;
    NoiseType type = NoiseType::Gunshot;
    const LivingEntity* source = nullptr;
    bool fromPlayer = false;
};
