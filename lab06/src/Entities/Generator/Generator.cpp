#include "Entities/Generator/Generator.hpp"

#include <algorithm>
#include <cmath>

Generator::Generator(sf::Vector2f position, float maxHealth)
    : LivingEntity(maxHealth)
{
    const float half = Config::GENERATOR_SIZE / 2.f;

    m_hitbox.setSize(sf::Vector2f(Config::GENERATOR_SIZE, Config::GENERATOR_SIZE));
    m_hitbox.setOrigin(half, half);
    m_hitbox.setPosition(position);
    m_hitbox.setFillColor(sf::Color::Transparent);
    m_hitbox.setOutlineColor(sf::Color::Red);
    m_hitbox.setOutlineThickness(1.f);

    m_body.setSize(sf::Vector2f(Config::GENERATOR_SIZE, Config::GENERATOR_SIZE));
    m_body.setOrigin(half, half);
    m_body.setPosition(position);
    m_body.setFillColor(Config::GENERATOR_BODY_COLOR);
    m_body.setOutlineColor(Config::GENERATOR_EDGE_COLOR);
    m_body.setOutlineThickness(2.f);

    m_core.setRadius(Config::GENERATOR_CORE_RADIUS);
    m_core.setOrigin(Config::GENERATOR_CORE_RADIUS, Config::GENERATOR_CORE_RADIUS);
    m_core.setPosition(position);
    m_core.setFillColor(Config::GENERATOR_CORE_COLOR);
    m_core.setOutlineColor(sf::Color(210, 245, 255));
    m_core.setOutlineThickness(2.f);

    m_healthBarBack.setSize(
        sf::Vector2f(Config::GENERATOR_HEALTH_BAR_WIDTH,
                     Config::GENERATOR_HEALTH_BAR_HEIGHT));
    m_healthBarBack.setOrigin(Config::GENERATOR_HEALTH_BAR_WIDTH / 2.f,
                              Config::GENERATOR_HEALTH_BAR_HEIGHT / 2.f);
    m_healthBarBack.setPosition(position.x,
                                position.y - Config::GENERATOR_HEALTH_BAR_OFFSET);
    m_healthBarBack.setFillColor(sf::Color(20, 22, 25, 210));

    m_healthBarFill.setSize(
        sf::Vector2f(Config::GENERATOR_HEALTH_BAR_WIDTH,
                     Config::GENERATOR_HEALTH_BAR_HEIGHT));
    m_healthBarFill.setOrigin(Config::GENERATOR_HEALTH_BAR_WIDTH / 2.f,
                              Config::GENERATOR_HEALTH_BAR_HEIGHT / 2.f);
    m_healthBarFill.setPosition(position.x,
                                position.y - Config::GENERATOR_HEALTH_BAR_OFFSET);
    m_healthBarFill.setFillColor(Config::GENERATOR_CORE_COLOR);
}

sf::Vector2f Generator::GetCenter() const
{
    return m_hitbox.getPosition();
}

void Generator::Update(const GameContext& ctx)
{
    m_pulse += ctx.dt;

    if (m_hitFlashTimer > 0.f)
    {
        m_hitFlashTimer -= ctx.dt;
    }

    const float scale = 1.f + std::sin(m_pulse * 5.f) * (m_isDead ? 0.f : 0.08f);
    m_core.setScale(scale, scale);

    if (m_isDead)
    {
        m_core.setFillColor(Config::GENERATOR_DEAD_CORE_COLOR);
        m_core.setOutlineColor(sf::Color(80, 80, 84));
        return;
    }

    if (m_hitFlashTimer > 0.f)
    {
        m_core.setFillColor(Config::GENERATOR_CORE_HIT_COLOR);
    }
    else
    {
        m_core.setFillColor(Config::GENERATOR_CORE_COLOR);
    }
}

void Generator::TakeDamage(float amount)
{
    if (m_isDead)
    {
        return;
    }

    LivingEntity::TakeDamage(amount);

    if (!m_isDead)
    {
        m_hitFlashTimer = Config::GENERATOR_HIT_FLASH_TIME;
    }
}

void Generator::Draw(sf::RenderWindow& window)
{
    window.draw(m_body);
    window.draw(m_core);

    if (!m_isDead)
    {
        float ratio = std::clamp(m_life / m_maxLife, 0.f, 1.f);
        m_healthBarFill.setSize(
            sf::Vector2f(Config::GENERATOR_HEALTH_BAR_WIDTH * ratio,
                         Config::GENERATOR_HEALTH_BAR_HEIGHT));
        m_healthBarFill.setOrigin(Config::GENERATOR_HEALTH_BAR_WIDTH * ratio / 2.f,
                                  Config::GENERATOR_HEALTH_BAR_HEIGHT / 2.f);
        m_healthBarFill.setPosition(m_hitbox.getPosition().x,
                                    m_hitbox.getPosition().y -
                                        Config::GENERATOR_HEALTH_BAR_OFFSET);
        window.draw(m_healthBarBack);
        window.draw(m_healthBarFill);
    }

    if (Entity::AreHitboxesVisible())
    {
        window.draw(m_hitbox);
    }
}
