#pragma once

#include "AssetManager.h"
#include "Card.h"
#include "GameState.h"
#include "Scene.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

#include <vector>

class DraftScene : public Scene {
public:
    // ===== 修改：构造函数增加GameState引用 =====
    DraftScene(AssetManager& assets, SceneManager& scenes, GameState& gameState);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void update(sf::Time delta) override;
    void render(sf::RenderTarget& target) const override;

private:
    enum class Step {
        PlantChoice,
        SkillChoice,
    };

    int choiceAt(sf::Vector2f point) const;
    sf::FloatRect choiceBounds(int index) const;
    bool isConfirmButton(sf::Vector2f point) const;  // ===== 新增 =====
    void chooseCard(int index);
    void prepareChoices();
    void finishDraft();
    int plantHealth(const std::string& id) const;
    const sf::Texture* plantTexture(const std::string& id) const;
    const sf::Texture* skillTexture(const std::string& id) const;  // ===== 新增 =====
    void drawChoiceCard(sf::RenderTarget& target, const CardData& card, sf::FloatRect bounds,
                        bool hovered, bool selected) const;
    void drawConfirmButton(sf::RenderTarget& target) const;  // ===== 新增 =====
    void drawHoverTip(sf::RenderTarget& target) const;        // ===== 新增：悬停描述 =====
    void drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
                          sf::FloatRect bounds, int health, bool hovered, bool selected) const;
    void drawLabel(sf::RenderTarget& target, const std::string& text, sf::Vector2f position,
                   unsigned size, sf::Color color) const;

    AssetManager& assets_;
    SceneManager& scenes_;
    GameState& gameState_; // ===== 新增：全局状态引用 =====
    Step step_;
    int hoveredChoice_;
    int selectedChoice_;  // ===== 新增：选中的卡牌索引（-1表示未选） =====
    bool hoverConfirm_;   // ===== 新增：确认按钮悬停 =====
    std::vector<CardData> choices_;
    std::vector<CardData> draftedCards_;
};
