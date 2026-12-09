#include "Entities/Items/ArmorPlate/ArmorPlate.hpp"
#include "Core/Config.hpp"
#include <cmath>
#include <iostream>

ArmorPlate::ArmorPlate(sf::Vector2f position) : m_startPos(position)
{
    m_hitbox.setSize(sf::Vector2f(Config::ARMOR_PLATE_HITBOX_SIZE,
                                  Config::ARMOR_PLATE_HITBOX_SIZE));
    m_hitbox.setOrigin(Config::ARMOR_PLATE_HITBOX_SIZE / 2.f,
                       Config::ARMOR_PLATE_HITBOX_SIZE / 2.f);
    m_hitbox.setPosition(position);

    m_hitbox.setFillColor(sf::Color::Transparent);
    m_hitbox.setOutlineColor(sf::Color::Cyan);
    m_hitbox.setOutlineThickness(1.f);

    if (!m_texture.loadFromFile("../assets/images/armor_plate.png"))
    {
        std::cerr << "Warning: Could not load armor_plate.png\n";
    }
    m_texture.setSmooth(false);
    m_sprite.setTexture(m_texture);

    m_sprite.setOrigin(m_texture.getSize().x / 2.f, m_texture.getSize().y / 2.f);
    m_sprite.setPosition(position);
}

void ArmorPlate::Update(const GameContext& ctx)
{
    if (m_isCollected) return;

    m_floatTimer += ctx.dt * Config::ARMOR_PLATE_FLOAT_SPEED;
    float yOffset = std::sin(m_floatTimer) * Config::ARMOR_PLATE_FLOAT_AMPLITUDE;

    m_hitbox.setPosition(m_startPos.x, m_startPos.y + yOffset);
    m_sprite.setPosition(m_hitbox.getPosition());
}
