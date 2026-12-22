#pragma once

#include "AssetManager.h"
#include "GameState.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

class Game {
public:
    Game();

    void run();

private:
    void processEvents();
    void update(sf::Time delta);
    void render();
    void applyLetterboxView(unsigned windowWidth, unsigned windowHeight);

    sf::RenderWindow window_;
    sf::View gameView_;
    sf::Clock frameClock_;
    AssetManager assets_;
    GameState gameState_;   // ===== 新增：全局游戏状态 =====
    SceneManager scenes_;
};
