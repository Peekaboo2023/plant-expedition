#include "SceneManager.h"

void SceneManager::change(std::unique_ptr<Scene> nextScene) {
    // 延迟切换：当前帧只标记，下一帧update时才实际切换
    // 避免同一帧内多个事件导致场景连跳
    pendingScene_ = std::move(nextScene);
    switching_ = true;
}

void SceneManager::setPlayerDeck(std::vector<CardData> deck) {
    playerDeck_ = std::move(deck);
}

bool SceneManager::hasPlayerDeck() const {
    return !playerDeck_.empty();
}

const std::vector<CardData>& SceneManager::playerDeck() const {
    return playerDeck_;
}

// ===== 新增：全局状态访问实现 =====
GameState& SceneManager::gameState() {
    return *gameState_;
}

void SceneManager::setGameState(GameState* state) {
    gameState_ = state;
}

void SceneManager::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    // 当前帧已触发切换，不再分发事件给旧场景
    if (switching_) return;
    if (currentScene_) {
        currentScene_->handleEvent(event, window);
    }
}

void SceneManager::update(sf::Time delta) {
    // 延迟切换：在update中实际执行场景切换
    if (pendingScene_) {
        currentScene_ = std::move(pendingScene_);
        pendingScene_.reset();
        switching_ = false;
    }
    if (currentScene_) {
        currentScene_->update(delta);
    }
}

void SceneManager::render(sf::RenderTarget& target) const {
    if (currentScene_) {
        currentScene_->render(target);
    }
}
