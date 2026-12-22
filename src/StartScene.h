#pragma once

#include "AssetManager.h"
#include "GameState.h"
#include "Scene.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

class StartScene : public Scene {
public:
    // ===== 修改：构造函数增加GameState引用 =====
    StartScene(AssetManager& assets, SceneManager& scenes, GameState& gameState);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void update(sf::Time delta) override;
    void render(sf::RenderTarget& target) const override;

private:
    bool startButtonContains(sf::Vector2f point) const;
    void enterDraftScene();
    void drawBackground(sf::RenderTarget& target) const;

    AssetManager& assets_;
    SceneManager& scenes_;
    GameState& gameState_; // ===== 新增：全局状态引用 =====
};
