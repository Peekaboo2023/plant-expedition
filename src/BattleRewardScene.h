#pragma once

#include "AssetManager.h"
#include "Card.h"
#include "GameState.h"
#include "Scene.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

#include <vector>

class BattleRewardScene : public Scene {
public:
    // ===== 战斗类型（决定奖励阶段数和候选数）=====
    enum class BattleType {
        Normal,  // 普通敌人：2阶段（植物二选一 + 技能二选一）
        Hard,    // 困难敌人：3阶段（植物三选一 + 技能三选一 + 混合三选一）
    };

    BattleRewardScene(AssetManager& assets, SceneManager& scenes, GameState& gameState,
                      BattleType battleType);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void update(sf::Time delta) override;
    void render(sf::RenderTarget& target) const override;

private:
    // ===== 三阶段奖励 =====
    enum class RewardPhase {
        Plant,  // 阶段1：选植物卡
        Skill,  // 阶段2：选技能卡
        Mixed,  // 阶段3（仅困难）：植物+技能混合选卡
    };

    int choiceAt(sf::Vector2f point) const;
    sf::FloatRect choiceBounds(int index) const;
    bool isConfirmButton(sf::Vector2f point) const;
    void chooseCard(int index);
    void preparePlantChoices();
    void prepareSkillChoices();
    void prepareMixedChoices();
    void finishReward();
    int plantHealth(const std::string& id) const;
    const sf::Texture* plantTexture(const std::string& id) const;
    const sf::Texture* skillTexture(const std::string& id) const;
    void drawChoiceCard(sf::RenderTarget& target, const CardData& card, sf::FloatRect bounds,
                        bool hovered, bool selected) const;
    void drawConfirmButton(sf::RenderTarget& target) const;
    void drawHoverTip(sf::RenderTarget& target) const;
    void drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
                          sf::FloatRect bounds, int health, bool hovered, bool selected) const;
    void drawLabel(sf::RenderTarget& target, const std::string& text, sf::Vector2f position,
                   unsigned size, sf::Color color) const;

    AssetManager& assets_;
    SceneManager& scenes_;
    GameState& gameState_;
    BattleType battleType_;       // 战斗类型（决定阶段数）
    int choiceCount_;             // 每阶段候选卡牌数（普通=2，困难=3）
    RewardPhase phase_;           // 当前奖励阶段
    CardData chosenPlantCard_;    // 阶段1选中的植物卡
    CardData chosenSkillCard_;    // 阶段2选中的技能卡
    int hoveredChoice_;
    int selectedChoice_;
    bool hoverConfirm_;
    std::vector<CardData> choices_;
};
