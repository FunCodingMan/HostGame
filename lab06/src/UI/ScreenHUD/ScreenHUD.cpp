#include "ScreenHUD.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>
#include "Core/Config.hpp"

namespace
{
    sf::Color MixColor(const sf::Color& from, const sf::Color& to, float t)
    {
        t = std::clamp(t, 0.f, 1.f);
        auto mix = [t](sf::Uint8 a, sf::Uint8 b)
        {
            return static_cast<sf::Uint8>(a + (b - a) * t);
        };
        return sf::Color(mix(from.r, to.r), mix(from.g, to.g), mix(from.b, to.b));
    }
}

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

    m_scientistsText.setFont(font);
    m_scientistsText.setCharacterSize(22);
    m_scientistsText.setFillColor(sf::Color::White);
    m_scientistsText.setOutlineColor(sf::Color::Black);
    m_scientistsText.setOutlineThickness(2.f);
    m_scientistsText.setPosition(20.f, 112.f);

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

    m_heatBarBack.setFillColor(sf::Color(25, 28, 32, 220));
    m_heatBarBack.setOutlineColor(sf::Color(15, 18, 22));
    m_heatBarBack.setOutlineThickness(2.f);

    m_heatBarFill.setFillColor(sf::Color(70, 200, 80));

    m_heatLabel.setFont(font);
    m_heatLabel.setCharacterSize(16);
    m_heatLabel.setFillColor(sf::Color(255, 220, 180));
    m_heatLabel.setOutlineColor(sf::Color::Black);
    m_heatLabel.setOutlineThickness(2.f);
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

void ScreenHUD::SetFinalHeat(float ratio, bool overheated)
{
    m_finalHeatVisible = true;
    m_finalHeatRatio = ratio;
    m_finalHeatOverheated = overheated;
}

void ScreenHUD::HideFinalHeat()
{
    m_finalHeatVisible = false;
}

void ScreenHUD::SetScientistsStatus(bool visible, int alive, int total)
{
    m_scientistsVisible = visible;
    m_scientistsAlive = alive;
    m_scientistsTotal = total;
}

void ScreenHUD::Draw(sf::RenderWindow& window)
{
    window.draw(m_hintText);
    window.draw(m_timerText);

    if (m_scientistsVisible)
    {
        m_scientistsText.setString(
            sf::String(L"УЧЁНЫЕ: ") +
            sf::String(std::to_wstring(m_scientistsAlive)) +
            sf::String(L"/") +
            sf::String(std::to_wstring(m_scientistsTotal)));

        if (m_scientistsAlive <= 1)
        {
            float pulse = 0.5f + 0.5f *
                std::sin(m_scientistPulseClock.getElapsedTime().asSeconds() * 8.f);
            m_scientistsText.setFillColor(MixColor(sf::Color(235, 40, 30),
                                                   sf::Color(255, 170, 140), pulse));
        }
        else
        {
            m_scientistsText.setFillColor(sf::Color(255, 240, 200));
        }

        window.draw(m_scientistsText);
    }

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

    if (!m_finalHeatVisible)
    {
        return;
    }

    const float barWidth = 260.f;
    const float barHeight = 14.f;
    const float barX = (windowWidth - barWidth) / 2.f;
    const float barY = 68.f;
    const float heatRatio = std::clamp(m_finalHeatRatio, 0.f, 1.f);

    sf::Color heatColor;
    if (m_finalHeatOverheated)
    {
        const float pulse = 0.5f + 0.5f *
            std::sin(m_heatPulseClock.getElapsedTime().asSeconds() * 9.f);
        heatColor = MixColor(sf::Color(235, 40, 30), sf::Color(255, 150, 120), pulse);
        m_heatLabel.setString(sf::String(L"ПЕРЕГРЕВ"));
    }
    else if (heatRatio < 0.5f)
    {
        heatColor = MixColor(sf::Color(70, 200, 80), sf::Color(240, 210, 50),
                             heatRatio * 2.f);
        m_heatLabel.setString(sf::String(L"ТЕПЛО"));
    }
    else
    {
        heatColor = MixColor(sf::Color(240, 210, 50), sf::Color(225, 55, 45),
                             (heatRatio - 0.5f) * 2.f);
        m_heatLabel.setString(sf::String(L"ТЕПЛО"));
    }

    m_heatBarBack.setSize({barWidth, barHeight});
    m_heatBarBack.setPosition(barX, barY);
    window.draw(m_heatBarBack);

    m_heatBarFill.setSize({(barWidth - 4.f) * heatRatio, barHeight - 4.f});
    m_heatBarFill.setPosition(barX + 2.f, barY + 2.f);
    m_heatBarFill.setFillColor(heatColor);
    window.draw(m_heatBarFill);

    m_heatLabel.setFillColor(m_finalHeatOverheated ? heatColor
                                                   : sf::Color(255, 220, 180));
    const sf::FloatRect labelBounds = m_heatLabel.getLocalBounds();
    m_heatLabel.setPosition(barX - labelBounds.width - 10.f, barY - 3.f);
    window.draw(m_heatLabel);
}