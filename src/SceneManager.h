#pragma once

#include "Card.h"
#include "GameState.h"
#include "Scene.h"

#include <memory>
#include <vector>

class SceneManager {
public:
    void change(std::unique_ptr<Scene> nextScene);
    void setPlayerDeck(std::vector<CardData> deck);

    bool hasPlayerDeck() const;
    const std::vector<CardData>& playerDeck() const;

    // ===== 新增：全局状态访问接口 =====
    GameState& gameState();
    void setGameState(GameState* state);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);
    void update(sf::Time delta);
    void render(sf::RenderTarget& target) const;

private:
    std::unique_ptr<Scene> currentScene_;
    std::unique_ptr<Scene> pendingScene_; // 延迟切换：当前帧标记，下一帧实际切换
    bool switching_ = false;              // 当前帧是否已触发切换
    std::vector<CardData> playerDeck_;
    GameState* gameState_ = nullptr; // ===== 新增：指向全局状态的指针 =====
};
