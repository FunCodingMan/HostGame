#include "States/GameOver/StateGameOver.hpp"

#include "States/MainMenu/StateMainMenu.hpp"
#include "States/Playing/StatePlaying.hpp"
#include "Core/Utils/StringUtils/StringUtils.hpp"

using namespace StringUtils;

StateGameOver::StateGameOver(GameDataRef data, LevelFailReason reason)
    : m_data(data), m_reason(reason) {}

void StateGameOver::Init()
{
    auto windowSize = m_data->window.getSize();

    m_darkOverlay.setSize(sf::Vector2f(windowSize.x, windowSize.y));
    m_darkOverlay.setFillColor(sf::Color(150, 0, 0, 150));
    m_data->sound.StopMusic(Config::MUSIC_ID_BGM);

    if (m_reason == LevelFailReason::AllScientistsDead)
    {
        m_title.Init(ToSfStringFromUtf8("ДОСТУП УТРАЧЕН"), m_data->headerFont, 70, 160.f,
                     windowSize.x);

        m_reasonText.setFont(m_data->headerFont);
        m_reasonText.setCharacterSize(22);
        m_reasonText.setFillColor(sf::Color(255, 230, 220));
        m_reasonText.setOutlineColor(sf::Color::Black);
        m_reasonText.setOutlineThickness(2.f);
        m_reasonText.setString(
            ToSfStringFromUtf8("Все носители допуска погибли.\nЛифт заблокирован."));
        sf::FloatRect reasonBounds = m_reasonText.getLocalBounds();
        m_reasonText.setOrigin(reasonBounds.left + reasonBounds.width / 2.f, 0.f);
        m_reasonText.setPosition(windowSize.x / 2.f, 290.f);
    }
    else
    {
        m_title.Init(ToSfStringFromUtf8("ТЫ УМЕР"), m_data->headerFont, 100, 200.f,
                     windowSize.x);
    }

    m_menu.AddButton(ToSfStringFromUtf8("Рестарт"), m_data->headerFont, 400.f, windowSize.x,
                     [this]()
                     {
                         m_data->manager.RemoveState();
                         m_data->manager.AddState(StateRef(new StatePlaying(m_data)), true);
                     });

    m_menu.AddButton(ToSfStringFromUtf8("Главное меню"), m_data->headerFont, 500.f, windowSize.x,
                     [this]()
                     {
                         m_data->manager.RemoveState();
                         m_data->manager.AddState(StateRef(new StateMainMenu(m_data)), true);
                     });
}

void StateGameOver::HandleInput(const sf::Event &event)
{
    if (event.type == sf::Event::KeyPressed)
    {
        m_menu.HandleInput(event, m_data->sound);
    }
}

void StateGameOver::Update(float dt)
{
    m_menu.Update();
}

void StateGameOver::Draw()
{
    m_data->window.setView(m_data->window.getDefaultView());

    m_data->window.draw(m_darkOverlay);
    m_title.Draw(m_data->window);
    if (m_reason == LevelFailReason::AllScientistsDead)
    {
        m_data->window.draw(m_reasonText);
    }
    m_menu.Draw(m_data->window);
}