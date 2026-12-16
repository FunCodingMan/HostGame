#include "ScreenHUD.hpp"
#include <sstream>
#include <iomanip>
#include "Core/Config.hpp"

void ScreenHUD::Init(const sf::Font& font, float windowWidth)
{
    m_hintText.setFont(font);
    m_hintText.setCharacterSize(24);
    m_hintText.setFillColor(sf::Color::White);
    m_hintText.setOutlineColor(sf::Color::Black);
    m_hintText.setOutlineThickness(2.f);
    m_hintText.setPosition(20.f, 20.f); 

    m_timerText.setFont(font);
    m_timerText.setCharacterSize(24);
    m_timerText.setFillColor(sf::Color::White);
    m_timerText.setOutlineColor(sf::Color::Black);
    m_timerText.setOutlineThickness(2.f);

    m_bossText.setFont(font);
    m_bossText.setCharacterSize(26);
    m_bossText.setFillColor(sf::Color(255, 220, 180));
    m_bossText.setOutlineColor(sf::Color::Black);
    m_bossText.setOutlineThickness(2.f);

    for (sf::CircleShape& pip : m_bossPips)
    {
        pip.setRadius(7.f);
        pip.setOrigin(7.f, 7.f);
        pip.setOutlineColor(sf::Color(15, 18, 22));
        pip.setOutlineThickness(2.f);
    }
}

void ScreenHUD::SetHintText(const sf::String& text)
{
    m_hintText.setString(text);
}

void ScreenHUD::SetTimerText(float timeInSeconds, float windowWidth)
{
    int minutes = static_cast<int>(timeInSeconds) / 60;
    float seconds = timeInSeconds - (minutes * 60);

    std::stringstream ss;
    ss << std::setfill('0') << std::setw(2) << minutes << ":" 
       << std::setfill('0') << std::setw(4) << std::fixed << std::setprecision(1) << seconds;

    m_timerText.setString(ss.str());

    sf::FloatRect bounds = m_timerText.getLocalBounds();
    m_timerText.setPosition(windowWidth - bounds.width - 20.f, 20.f);
}

void ScreenHUD::SetBossStatus(bool visible, int generatorsLeft, bool shieldActive,
                              bool coreExposed, bool possessed)
{
    m_bossVisible = visible;
    m_bossGeneratorsLeft = generatorsLeft;
    m_bossShieldActive = shieldActive;
    m_bossCoreExposed = coreExposed;
    m_bossPossessed = possessed;
}

void ScreenHUD::Draw(sf::RenderWindow& window)
{
    window.draw(m_hintText);
    window.draw(m_timerText);

    if (!m_bossVisible)
    {
        return;
    }

    sf::String label(L"БРОНИРОВАННЫЙ КОМАНДИР");
    if (m_bossPossessed)
    {
        label += sf::String(L"  ВСЕЛЁН");
    }
    else if (m_bossShieldActive)
    {
        label += sf::String(L"  ЩИТ: ") +
                 sf::String(std::to_wstring(m_bossGeneratorsLeft)) +
                 sf::String(L"/3");
    }
    else if (m_bossCoreExposed)
    {
        label += sf::String(L"  ЯДРО ОТКРЫТО");
    }
    else
    {
        label += sf::String(L"  ФАЗА 2");
    }

    m_bossText.setString(label);
    sf::FloatRect textBounds = m_bossText.getLocalBounds();
    float windowWidth = static_cast<float>(window.getSize().x);
    m_bossText.setPosition((windowWidth - textBounds.width) / 2.f - textBounds.left,
                           18.f);
    window.draw(m_bossText);

    if (m_bossShieldActive)
    {
        const float spacing = 24.f;
        const float startX = windowWidth / 2.f - spacing;
        for (int i = 0; i < 3; ++i)
        {
            bool alive = i < m_bossGeneratorsLeft;
            m_bossPips[i].setFillColor(alive ? Config::GENERATOR_CORE_COLOR
                                             : sf::Color(55, 60, 66));
            m_bossPips[i].setPosition(startX + i * spacing, 66.f);
            window.draw(m_bossPips[i]);
        }
    }
}