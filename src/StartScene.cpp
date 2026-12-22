#include "StartScene.h"

#include "CardIntroScene.h"

#include <memory>

namespace {
constexpr float LogicalWidth = 1280.f;
constexpr float LogicalHeight = 720.f;
const sf::FloatRect StartButtonBounds(594.f, 388.f, 454.f, 138.f);
} // namespace

// ===== 修改：构造函数增加GameState引用 =====
StartScene::StartScene(AssetManager& assets, SceneManager& scenes, GameState& gameState)
    : assets_(assets), scenes_(scenes), gameState_(gameState) {
    assets_.loadTexture("start_background", "assets/start/start_background.png");
}

void StartScene::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseButtonReleased &&
        event.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mouse =
            window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        if (startButtonContains(mouse)) {
            enterDraftScene();
        }
        return;
    }

    if (event.type == sf::Event::KeyPressed &&
        (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space)) {
        enterDraftScene();
    }
}

void StartScene::update(sf::Time) {
}

void StartScene::render(sf::RenderTarget& target) const {
    drawBackground(target);
}

bool StartScene::startButtonContains(sf::Vector2f point) const {
    return StartButtonBounds.contains(point);
}

void StartScene::enterDraftScene() {
    scenes_.change(std::make_unique<CardIntroScene>(assets_, scenes_, gameState_));
}

void StartScene::drawBackground(sf::RenderTarget& target) const {
    const sf::Texture* texture = assets_.getTexture("start_background");
    if (texture) {
        sf::Sprite background(*texture);
        const sf::Vector2u textureSize = texture->getSize();
        background.setScale(LogicalWidth / static_cast<float>(textureSize.x),
                            LogicalHeight / static_cast<float>(textureSize.y));
        target.draw(background);
        return;
    }

    sf::RectangleShape fallback({LogicalWidth, LogicalHeight});
    fallback.setFillColor(sf::Color(80, 150, 72));
    target.draw(fallback);

    sf::RectangleShape button({StartButtonBounds.width, StartButtonBounds.height});
    button.setPosition({StartButtonBounds.left, StartButtonBounds.top});
    button.setFillColor(sf::Color(98, 158, 36));
    button.setOutlineColor(sf::Color(240, 218, 116));
    button.setOutlineThickness(6.f);
    target.draw(button);
}
