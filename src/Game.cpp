#include "Game.h"

#include "StartScene.h"

#include <algorithm>
#include <string>

namespace {
constexpr unsigned WindowWidth = 1280;
constexpr unsigned WindowHeight = 720;
constexpr float LogicalWidth = 1280.f;
constexpr float LogicalHeight = 720.f;
constexpr unsigned FrameLimit = 60;

sf::String makeWindowTitle() {
    const std::string title = u8"植物远征 - SFML";
    return sf::String::fromUtf8(title.begin(), title.end());
}
} // namespace

Game::Game()
    : window_(sf::VideoMode(WindowWidth, WindowHeight), makeWindowTitle()),
      gameView_({LogicalWidth * 0.5f, LogicalHeight * 0.5f}, {LogicalWidth, LogicalHeight}) {
    window_.setFramerateLimit(FrameLimit);
    applyLetterboxView(WindowWidth, WindowHeight);
    assets_.loadDefaultFont();
    // ===== 修改：构造StartScene时传入全局状态引用 =====
    scenes_.change(std::make_unique<StartScene>(assets_, scenes_, gameState_));
}

void Game::run() {
    while (window_.isOpen()) {
        processEvents();
        update(frameClock_.restart());
        render();
    }
}

void Game::processEvents() {
    sf::Event event{};
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window_.close();
        }
        if (event.type == sf::Event::Resized) {
            applyLetterboxView(event.size.width, event.size.height);
        }

        scenes_.handleEvent(event, window_);
    }
}

void Game::update(sf::Time delta) {
    scenes_.update(delta);
}

void Game::render() {
    window_.clear(sf::Color(24, 28, 34));
    window_.setView(gameView_);
    scenes_.render(window_);
    window_.display();
}

void Game::applyLetterboxView(unsigned windowWidth, unsigned windowHeight) {
    const float width = static_cast<float>(std::max(1u, windowWidth));
    const float height = static_cast<float>(std::max(1u, windowHeight));
    const float windowRatio = width / height;
    const float viewRatio = LogicalWidth / LogicalHeight;

    float viewportWidth = 1.f;
    float viewportHeight = 1.f;
    float viewportLeft = 0.f;
    float viewportTop = 0.f;

    if (windowRatio > viewRatio) {
        viewportWidth = viewRatio / windowRatio;
        viewportLeft = (1.f - viewportWidth) * 0.5f;
    } else if (windowRatio < viewRatio) {
        viewportHeight = windowRatio / viewRatio;
        viewportTop = (1.f - viewportHeight) * 0.5f;
    }

    gameView_.setSize({LogicalWidth, LogicalHeight});
    gameView_.setCenter({LogicalWidth * 0.5f, LogicalHeight * 0.5f});
    gameView_.setViewport({viewportLeft, viewportTop, viewportWidth, viewportHeight});
    window_.setView(gameView_);
}
