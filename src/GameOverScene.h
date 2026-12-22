#pragma once

#include "AssetManager.h"
#include "GameState.h"
#include "Scene.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

class GameOverScene : public Scene {
public:
    GameOverScene(AssetManager& assets, SceneManager& scenes, GameState& gameState);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void update(sf::Time delta) override;
    void render(sf::RenderTarget& target) const override;

private:
    void drawBackground(sf::RenderTarget& target) const;

    AssetManager& assets_;
    SceneManager& scenes_;
    GameState& gameState_;

    float displayTimer_;
};
