#include "GameOverScene.h"
#include "StartScene.h"

#include <memory>

namespace {
constexpr float LogicalWidth = 1280.f;
constexpr float LogicalHeight = 720.f;
constexpr float DisplayDuration = 2.5f; // 显示2.5秒后自动返回主菜单
} // namespace

GameOverScene::GameOverScene(AssetManager& assets, SceneManager& scenes, GameState& gameState)
    : assets_(assets),
      scenes_(scenes),
      gameState_(gameState),
      displayTimer_(0.f) {
    // 加载失败背景图片
    assets_.loadTexture("gameover_background", "assets/gameover/gameover_background.png");
}

void GameOverScene::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    // 不处理任何交互，纯展示页面
    (void)event;
    (void)window;
}

void GameOverScene::update(sf::Time delta) {
    displayTimer_ += delta.asSeconds();
    if (displayTimer_ >= DisplayDuration) {
        // 重置全局状态
        gameState_ = GameState{};
        // 返回主菜单
        scenes_.change(std::make_unique<StartScene>(assets_, scenes_, gameState_));
    }
}

void GameOverScene::render(sf::RenderTarget& target) const {
    drawBackground(target);
}

void GameOverScene::drawBackground(sf::RenderTarget& target) const {
    const sf::Texture* bgTex = assets_.getTexture("gameover_background");
    if (bgTex) {
        sf::Sprite bg(*bgTex);
        const sf::Vector2u texSize = bgTex->getSize();
        bg.setScale(LogicalWidth / static_cast<float>(texSize.x),
                    LogicalHeight / static_cast<float>(texSize.y));
        target.draw(bg);
    } else {
        sf::RectangleShape fallback({LogicalWidth, LogicalHeight});
        fallback.setFillColor(sf::Color(40, 30, 50));
        target.draw(fallback);
    }
}
