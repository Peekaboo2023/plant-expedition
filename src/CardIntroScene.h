#pragma once

#include "AssetManager.h"
#include "Card.h"
#include "GameState.h"
#include "Scene.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

#include <vector>

class CardIntroScene : public Scene {
public:
    CardIntroScene(AssetManager& assets, SceneManager& scenes, GameState& gameState);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void update(sf::Time delta) override;
    void render(sf::RenderTarget& target) const override;

private:
    int cardAt(sf::Vector2f point) const;
    sf::FloatRect cardBounds(int index) const;
    void goToNextPage();

    const sf::Texture* plantTexture(const std::string& id) const;
    const sf::Texture* skillTexture(const std::string& id) const;
    int plantHealth(const std::string& id) const;
    void drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
                          sf::FloatRect bounds, bool hovered) const;
    void drawChoiceCard(sf::RenderTarget& target, const CardData& card,
                        sf::FloatRect bounds, bool hovered) const;
    void drawHoverTip(sf::RenderTarget& target) const;
    void drawLabel(sf::RenderTarget& target, const std::string& text,
                   sf::Vector2f position, unsigned size, sf::Color color) const;

    AssetManager& assets_;
    SceneManager& scenes_;
    GameState& gameState_;
    int currentPage_;
    int hoveredCard_;
    std::vector<CardData> allCards_;
};
