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
};