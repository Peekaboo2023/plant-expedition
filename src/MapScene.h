#pragma once

#include "AssetManager.h"
#include "Card.h"
#include "GameState.h"
#include "Scene.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

#include <array>
#include <vector>

class MapScene : public Scene {
public:
    // ===== 修改：构造函数增加GameState引用 =====
    MapScene(AssetManager& assets, SceneManager& scenes, GameState& gameState);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void update(sf::Time delta) override;
    void render(sf::RenderTarget& target) const override;

private:
    // ===== 节点类型枚举 =====
    enum class NodeType {
        Start,        // 起点
        NormalCombat, // 普通敌人
        HardCombat,   // 困难敌人
        BossCombat,   // Boss战
        Chest,        // 宝箱
        Event,        // 随机事件
        Rest,         // 休息处
    };

    // ===== 新增：事件面板状态 =====
    enum class EventPanelState {
        None,           // 无事件面板
        EventAB,        // 显示A/B选项（好事件/坏事件）
        CardPick,       // 三选一抽卡
        ChestPick,      // 宝箱二选一翻卡
        RestMenu,       // 休息区主菜单
        RestDeleteCard,  // 休息区-删除卡牌子面板
        RestDream,       // 休息区-做梦画面
        CardStatsBrowse, // 卡牌数量统计-浏览全部卡牌
    };

    // ===== 新增：随机事件种类 =====
    enum class RandomEventKind {
        Good, // 好事件
        Bad,  // 坏事件
    };

    struct MapNodeVisual {
        sf::Vector2f position;
        NodeType type;
        bool completed;
    };

    int nodeAt(sf::Vector2f point) const;
    bool isNodeReachable(int nodeIndex) const;
    void onNodeClicked(int nodeIndex);
    void markNodeCompleted(int nodeIndex); // 标记节点完成并同步GameState
    void onCombatNodeClicked(int nodeIndex);
    void onEventNodeClicked(int nodeIndex);
    void onChestNodeClicked(int nodeIndex);
    void onRestNodeClicked(int nodeIndex);

    // ===== 新增：事件相关方法 =====
    void triggerRandomEvent();
    void chooseEventOptionA(); // 好事件：植物补给 / 坏事件：额外僵尸
    void chooseEventOptionB(); // 好事件：技能补给 / 坏事件：生命-10
    void prepareCardChoices(CardKind kind);
    int cardPickAt(sf::Vector2f point) const;
    sf::FloatRect cardPickBounds(int index) const;
    void selectCardPick(int index);
    void confirmCardPick();
    void closeEventPanel();
    bool isConfirmButton(sf::Vector2f point) const;

    // ===== 新增：宝箱相关方法 =====
    void prepareChestCards();
    int chestCardAt(sf::Vector2f point) const;
    void selectChestCard(int index);
    void confirmChestPick();
    void drawChestPanel(sf::RenderTarget& target) const;
    bool isChestConfirmButton(sf::Vector2f point) const;

    // ===== 新增：休息区方法 =====
    void drawRestPanel(sf::RenderTarget& target) const;
    void drawRestDeletePanel(sf::RenderTarget& target) const;
    void drawDreamPanel(sf::RenderTarget& target) const;
    int restButtonAt(sf::Vector2f point) const;
    void onRestLifeClicked();
    void onRestSleepClicked();
    int deleteCardAt(sf::Vector2f point) const;
    void confirmDeleteCard();
    void clampDeleteScroll();
    std::vector<int> getNonZombieIndices() const;
    // ===== 卡牌数量统计面板 =====
    void drawCardStatsPanel(sf::RenderTarget& target) const;
    int cardStatsAt(sf::Vector2f point) const;
    void clampCardStatsScroll();

    // ===== 新增：卡牌池方法 =====
    std::vector<CardData> createPlantPool() const;
    std::vector<CardData> createSkillPool() const;
    std::vector<CardData> filterOwnedCards(const std::vector<CardData>& pool) const;
    int plantHealth(const std::string& id) const;
    const sf::Texture* plantTexture(const std::string& id) const;
    const sf::Texture* skillTexture(const std::string& id) const;  // ===== 新增 =====

    void drawMapBackground(sf::RenderTarget& target) const;
    void drawNodeCovers(sf::RenderTarget& target) const;       // 覆盖节点文字圆圈
    void drawRouteMap(sf::RenderTarget& target) const;
    void drawCompletedMarker(sf::RenderTarget& target, sf::Vector2f center) const;
    void drawCompletedNodes(sf::RenderTarget& target) const; // 绘制所有已完成节点的红圈
    void drawNodeIcons(sf::RenderTarget& target) const;
    void drawLifeDisplay(sf::RenderTarget& target) const;

    // ===== 新增：事件面板渲染 =====
    void drawEventPanel(sf::RenderTarget& target) const;
    void drawEventAB(sf::RenderTarget& target) const;
    void drawCardPick(sf::RenderTarget& target) const;
    void drawChoiceCard(sf::RenderTarget& target, const CardData& card, sf::FloatRect bounds,
                        bool hovered, bool selected) const;
    void drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
                          sf::FloatRect bounds, int health, bool hovered, bool selected) const;
    void drawLabel(sf::RenderTarget& target, const std::string& text, sf::Vector2f position,
                   unsigned size, sf::Color color) const;

    AssetManager& assets_;
    SceneManager& scenes_;
    GameState& gameState_;
    sf::RectangleShape background_;
    int hoveredNode_;
    int currentNode_;   // ===== 新增：玩家当前位置 =====

    // ===== 节点数据 =====
    std::array<MapNodeVisual, 10> nodes_;

    // ===== 地图连线（无向边） =====
    std::vector<std::pair<int,int>> edges_;
    bool areConnected(int a, int b) const;

    // ===== 新增：事件面板状态 =====
    EventPanelState panelState_;
    RandomEventKind currentEventKind_;
    int activeEventNode_; // 当前触发事件的节点索引

    // ===== 新增：抽卡相关 =====
    std::vector<CardData> cardChoices_;
    int hoveredCardPick_;
    int selectedCardPick_;
    CardKind cardPickKind_;
    bool hoverConfirm_;

    // ===== 新增：宝箱相关 =====
    int activeChestNode_;
    CardData chestPlantCard_;
    CardData chestSkillCard_;
    int chestHoveredCard_;
    int chestSelectedCard_;
    bool chestCardsRevealed_;
    bool chestHoverConfirm_;
    float chestRevealTimer_; // 翻面后自动关闭倒计时（秒）

    // ===== 休息区相关 =====
    int activeRestNode_;
    int hoveredRestButton_; // -1, 0=生命值+5, 1=删除卡牌, 2=睡个觉
    float dreamTimer_;     // 做梦画面倒计时（秒）

    // ===== 删除卡牌面板相关 =====
    int deleteCardHovered_;
    int deleteCardSelected_;
    float deleteCardScrollOffset_;
    bool deleteCardHoverConfirm_;

    // ===== 卡牌数量统计面板相关 =====
    float cardStatsScrollOffset_;
    int cardStatsHovered_;
    bool cardStatsFromRest_ = false;  // 是否从休息处进入卡牌统计面板
};
