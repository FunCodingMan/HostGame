#pragma once
#include <SFML/Graphics.hpp>
#include <string>

class ScreenHUD
{
public:
    void Init(const sf::Font& font, float windowWidth);
    
    void SetHintText(const sf::String& text);
    void SetTimerText(float timeInSeconds, float windowWidth);
    void SetBossStatus(bool visible, int generatorsLeft, bool shieldActive,
                       bool coreExposed = false, bool possessed = false);
    void SetFinalHeat(float ratio, bool overheated);
    void HideFinalHeat();
    
    void Draw(sf::RenderWindow& window);

private:
    sf::Text m_hintText;
    sf::Text m_timerText;
    sf::Text m_bossText;
    sf::CircleShape m_bossPips[3];
    bool m_bossVisible = false;
    int m_bossGeneratorsLeft = 0;
    bool m_bossShieldActive = false;
    bool m_bossCoreExposed = false;
    bool m_bossPossessed = false;

    sf::RectangleShape m_heatBarBack;
    sf::RectangleShape m_heatBarFill;
    sf::Text m_heatLabel;
    sf::Clock m_heatPulseClock;
    bool m_finalHeatVisible = false;
    float m_finalHeatRatio = 0.f;
    bool m_finalHeatOverheated = false;
};