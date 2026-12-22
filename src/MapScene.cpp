#include "MapScene.h"
#include "CardTooltip.h"

#include "BattleScene.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <random>
#include <string>

namespace
{
    constexpr float NodeHitRadius = 56.f;
    constexpr float HoverRadius = 58.f;
    constexpr float CompletedMarkerDiameter = 108.f;

    // ===== 新增：事件面板常量 =====
    constexpr float LogicalWidth = 1280.f;
    constexpr float LogicalHeight = 720.f;
    constexpr float EventImageW = 860.f;
    constexpr float EventImageH = 442.f;
    constexpr float EventImageX = (LogicalWidth - EventImageW) * 0.5f;
    constexpr float EventImageY = 80.f;
    constexpr float ButtonH = 60.f;
    constexpr float ButtonGap = 60.f;
    constexpr float ButtonY = EventImageY + EventImageH + 30.f;
    // A/B按钮按原图比例 2048:768 ≈ 2.667:1
    constexpr float ButtonW = ButtonH * (2048.f / 768.f);
    constexpr float ButtonAX = (LogicalWidth - ButtonGap) * 0.5f - ButtonW;
    constexpr float ButtonBX = (LogicalWidth + ButtonGap) * 0.5f;

    // ===== 抽卡界面常量（与DraftScene一致：260x144横版） =====
    constexpr int CardPickCount = 3;
    constexpr float PickCardW = 260.f;
    constexpr float PickCardH = 144.f;
    constexpr float PickCardGap = 28.f;
    constexpr float PickCardX = (LogicalWidth - (PickCardW * 3.f + PickCardGap * 2.f)) * 0.5f;
    constexpr float PickCardY = 220.f;
    // 确认按钮按原图比例 504:195 ≈ 2.585:1
    constexpr float ConfirmButtonH = 56.f;
    constexpr float ConfirmButtonW = ConfirmButtonH * (504.f / 195.f);
    constexpr float ConfirmButtonX = (LogicalWidth - ConfirmButtonW) * 0.5f;
    constexpr float ConfirmButtonY = 420.f;

    // ===== 休息区按钮常量 =====
    // 所有按钮统一高度70，宽度按各自纹理比例
    constexpr float RestBtnH = 70.f;
    constexpr float RestBtnGap = 24.f;
    constexpr float RestBtnLifeW = RestBtnH * (797.f / 288.f);   // ~194
    constexpr float RestBtnDeleteW = RestBtnH * (777.f / 283.f);  // ~192
    // 睡个觉纹理更方（745×414），单独提高高度让宽度接近其他按钮
    constexpr float RestBtnSleepH = 107.f;
    constexpr float RestBtnSleepW = RestBtnSleepH * (745.f / 414.f); // ~193
    // 3个按钮：生命值、删除、睡觉
    constexpr float RestBtnTotalW = RestBtnLifeW + RestBtnGap + RestBtnDeleteW +
        RestBtnGap + RestBtnSleepW;
    constexpr float RestBtnStartX = (LogicalWidth - RestBtnTotalW) * 0.5f;
    constexpr float RestBtnY = LogicalHeight - 110.f; // 距底边约3cm
    constexpr float RestBtnSleepY = RestBtnY - (RestBtnSleepH - RestBtnH); // 底部对齐
    constexpr float RestBtnLifeX = RestBtnStartX;
    constexpr float RestBtnDeleteX = RestBtnStartX + RestBtnLifeW + RestBtnGap;
    constexpr float RestBtnSleepX = RestBtnStartX + RestBtnLifeW + RestBtnGap + RestBtnDeleteW + RestBtnGap;

    // ===== 删除卡牌面板常量 =====
    // 背景框横向略扩大，提示语和确认按钮移到背景框外部
    constexpr float DeleteBgW = 1120.f;
    constexpr float DeleteBgScale = DeleteBgW / 3594.f;
    constexpr float DeleteBgH = 1838.f * DeleteBgScale;            // ~573
    constexpr float DeleteBgX = (LogicalWidth - DeleteBgW) * 0.5f; // 80
    // 提示语（背景框上方）
    constexpr float DeleteTextW = 490.f;
    constexpr float DeleteTextH = DeleteTextW * (145.f / 1304.f);      // ~54.5
    constexpr float DeleteTextX = (LogicalWidth - DeleteTextW) * 0.5f; // ~395
    constexpr float DeleteTextY = 10.f;
    // 背景框Y = 提示语底部 + 间距
    constexpr float DeleteBgY = DeleteTextY + DeleteTextH + 4.f; // ~80.5
    // 卡牌网格（4列，背景框内居中，四周留白）
    constexpr int DeleteCardCols = 4;
    constexpr float DeleteCardGapX = 15.f;
    constexpr float DeleteCardRowGap = 15.f;
    constexpr float DeleteCardAreaW = DeleteCardCols * PickCardW + (DeleteCardCols - 1) * DeleteCardGapX; // 1100
    constexpr float DeleteCardStartX = (LogicalWidth - DeleteCardAreaW) * 0.5f;                           // 90（背景框内左右各留10px）
    constexpr float DeleteCardPadTop = 20.f;
    constexpr float DeleteCardPadBottom = 20.f;
    constexpr float DeleteCardStartY = DeleteBgY + DeleteCardPadTop;                       // ~100.5
    constexpr float DeleteCardVisibleBottom = DeleteBgY + DeleteBgH - DeleteCardPadBottom; // ~633.5
    // 确认按钮（背景框下方）
    constexpr float DeleteConfirmY = DeleteBgY + DeleteBgH + 7.f; // ~661.5

    // ===== 全局生命值统计面板 =====
    constexpr float BrainW = 180.f;
    constexpr float BrainH = BrainW * (138.f / 529.f);         // ~47px 保持比例
    constexpr float BrainX = 20.f;
    constexpr float BrainY = 20.f;
    constexpr float BrainTextX = 84.f;
    constexpr float BrainTextY = 19.f;

    // ===== 卡牌数量统计面板 =====
    // 与生命值栏等高，等比例缩放，左对齐
    constexpr float CardCountH = BrainH;                            // ~47px 同高
    constexpr float CardCountW = CardCountH * (1771.f / 565.f);    // ~147px 等比例
    constexpr float CardCountX = 20.f;                              // 左对齐
    constexpr float CardCountY = BrainY + BrainH + 8.f;             // 生命值下方8px
    constexpr float CardCountTextX = 84.f;                          // 数字左对齐
    constexpr float CardCountTextY = CardCountY - 1.f;
    constexpr float CardCountClickAreaW = 200.f;
    constexpr float CardCountClickAreaH = 70.f;

} // namespace

MapScene::MapScene(AssetManager &assets, SceneManager &scenes, GameState &gameState)
    : assets_(assets),
      scenes_(scenes),
      gameState_(gameState),
      hoveredNode_(-1),
      currentNode_(gameState.currentNode),  // ===== 从GameState读取当前位置 =====
      // ===== 节点定义 =====
      nodes_({{
          {{161.f, 383.f}, NodeType::Start, gameState.nodeCompleted[0]},          // 0 起点
          {{387.f, 237.f}, NodeType::NormalCombat, gameState.nodeCompleted[1]},  // 1 普通敌人
          {{387.f, 383.f}, NodeType::NormalCombat, gameState.nodeCompleted[2]},  // 2 普通敌人
          {{391.f, 526.f}, NodeType::HardCombat, gameState.nodeCompleted[3]},    // 3 困难敌人
          {{637.f, 238.f}, NodeType::Chest, gameState.nodeCompleted[4]},         // 4 宝箱
          {{637.f, 383.f}, NodeType::Event, gameState.nodeCompleted[5]},         // 5 随机事件
          {{631.f, 523.f}, NodeType::NormalCombat, gameState.nodeCompleted[6]},  // 6 普通敌人
          {{886.f, 253.f}, NodeType::HardCombat, gameState.nodeCompleted[7]},    // 7 困难敌人
          {{874.f, 497.f}, NodeType::Rest, gameState.nodeCompleted[8]},          // 8 休息处
          {{1156.f, 383.f}, NodeType::BossCombat, gameState.nodeCompleted[9]},   // 9 Boss（终点）
      }}),
      // ===== 地图连线 =====
      edges_({
          {0, 1},
          {0, 2},
          {0, 3}, // 起点 -> 第2行
          {1, 4},
          {2, 4},
          {2, 5},
          {3, 5},
          {3, 6}, // 第2行 -> 第3行
          {4, 7},
          {5, 7},
          {5, 8},
          {6, 8}, // 第3行 -> 第4行
          {7, 9},
          {8, 9}, // 第4行 -> 终点
      }),
      panelState_(EventPanelState::None),
      currentEventKind_(RandomEventKind::Good),
      activeEventNode_(-1),
      hoveredCardPick_(-1),
      selectedCardPick_(-1),
      cardPickKind_(CardKind::Plant),
      hoverConfirm_(false),
      activeChestNode_(-1),
      chestHoveredCard_(-1),
      chestSelectedCard_(-1),
      chestCardsRevealed_(false),
      chestHoverConfirm_(false),
      chestRevealTimer_(0.f),
      activeRestNode_(-1),
      hoveredRestButton_(-1),
      deleteCardHovered_(-1),
      deleteCardSelected_(-1),
      deleteCardScrollOffset_(0.f),
      deleteCardHoverConfirm_(false),
      dreamTimer_(0.f),
      cardStatsScrollOffset_(0.f),
      cardStatsHovered_(-1)
{
    background_.setSize({1280.f, 720.f});
    background_.setFillColor(sf::Color(28, 38, 43));
    assets_.loadTexture("map_background", "assets/map/map_background.png");
    assets_.loadTexture("map_cleared_ring", "assets/map/cleared_ring.png");
    assets_.loadTexture("brain_hp", "assets/ui/brain_hp.png");
    assets_.loadTexture("card_count", "assets/ui/card_count.png");

    // ===== 新增：加载事件和抽卡素材 =====
    assets_.loadTexture("event_good", "assets/events/event_good.png");
    assets_.loadTexture("event_bad", "assets/events/event_bad.png");
    assets_.loadTexture("card_pick_bg", "assets/events/card_pick_bg.png");
    assets_.loadTexture("card_pick_title", "assets/events/card_pick_title.png");
    assets_.loadTexture("confirm_button", "assets/events/confirm.png");
    assets_.loadTexture("option_a", "assets/events/option_a.png");
    assets_.loadTexture("option_b", "assets/events/option_b.png");
    assets_.loadTexture("chest_panel", "assets/events/chest_panel.png");
    assets_.loadTexture("card_back_plant", "assets/cards/card_back_plant.png");
    assets_.loadTexture("card_back_skill", "assets/cards/card_back_skill.png");

    // ===== 新增：加载休息区素材 =====
    assets_.loadTexture("rest_background", "assets/rest/rest_background.png");
    assets_.loadTexture("rest_life", "assets/rest/rest_life.png");
    assets_.loadTexture("rest_delete_btn", "assets/rest/rest_delete_btn.png");
    assets_.loadTexture("rest_sleep", "assets/rest/rest_sleep.png");
    assets_.loadTexture("delete_bg", "assets/rest/delete_bg.png");
    assets_.loadTexture("delete_text", "assets/rest/delete_text.png");
    assets_.loadTexture("delete_confirm", "assets/rest/delete_confirm.png");
    assets_.loadTexture("dream", "assets/rest/dream.png");

    // 加载植物卡牌纹理（用于抽卡界面）
    assets_.loadTexture("plant_card_pea_shooter", "assets/cards/plants/pea_shooter.png");
    assets_.loadTexture("plant_card_sunflower", "assets/cards/plants/sunflower.png");
    assets_.loadTexture("plant_card_wall_nut", "assets/cards/plants/wall_nut.png");
    assets_.loadTexture("plant_card_potato_mine", "assets/cards/plants/potato_mine.png");
    assets_.loadTexture("plant_card_cherry_bomb", "assets/cards/plants/cherry_bomb.png");
    assets_.loadTexture("plant_card_melon_pult", "assets/cards/plants/melon_pult.png");
    assets_.loadTexture("plant_card_gold_bloom", "assets/cards/plants/gold_bloom.png");
    assets_.loadTexture("plant_card_ice_shroom", "assets/cards/plants/ice_shroom.png");
    assets_.loadTexture("plant_card_heavenly_peach", "assets/cards/plants/heavenly_peach.png");
    assets_.loadTexture("plant_card_revenge", "assets/cards/plants/revenger.png");

    // 加载技能卡牌纹理（用于抽卡界面）
    assets_.loadTexture("skill_card_attack", "assets/cards/skills/attack.png");
    assets_.loadTexture("skill_card_defend", "assets/cards/skills/defend.png");
    assets_.loadTexture("skill_card_sun_shovel", "assets/cards/skills/sun_shovel.png");
    assets_.loadTexture("skill_card_group_up", "assets/cards/skills/group_up.png");
    assets_.loadTexture("skill_card_sonic_boom", "assets/cards/skills/sonic_boom.png");
    assets_.loadTexture("skill_card_overload", "assets/cards/skills/overload.png");
    assets_.loadTexture("skill_card_blood_debt", "assets/cards/skills/blood_debt.png");
    assets_.loadTexture("skill_card_mobile_roots", "assets/cards/skills/mobile_roots.png");
    assets_.loadTexture("skill_card_magic_change", "assets/cards/skills/magic_change.png");
    assets_.loadTexture("skill_card_sunshine_producer", "assets/cards/skills/sunshine_producer.png");
    assets_.loadTexture("skill_card_forward", "assets/cards/skills/forward.png");
}

void MapScene::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    // ===== 修改：Enter键只在无事件面板时生效，且进入当前可达的战斗节点 =====
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Enter)
    {
        if (panelState_ == EventPanelState::None)
        {
            // 找到第一个未完成的可达战斗节点（包括 Boss）
            for (std::size_t i = 0; i < nodes_.size(); ++i)
            {
                auto t = nodes_[i].type;
                if ((t == NodeType::NormalCombat || t == NodeType::HardCombat || t == NodeType::BossCombat) &&
                    !nodes_[i].completed && isNodeReachable(static_cast<int>(i)))
                {
                    onCombatNodeClicked(static_cast<int>(i));
                    return;
                }
            }
        }
        else if (panelState_ == EventPanelState::CardPick && selectedCardPick_ >= 0)
        {
            confirmCardPick();
            return;
        }
        else if (panelState_ == EventPanelState::ChestPick && chestSelectedCard_ >= 0 && !chestCardsRevealed_)
        {
            confirmChestPick();
            return;
        }
    }

    // ===== Esc关闭事件面板 =====
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape)
    {
        if (panelState_ == EventPanelState::CardStatsBrowse)
        {
            if (cardStatsFromRest_)
            {
                // 从休息处进入的 → 返回休息处主菜单
                panelState_ = EventPanelState::RestMenu;
                cardStatsFromRest_ = false;
            }
            else
            {
                panelState_ = EventPanelState::None;
            }
            cardStatsScrollOffset_ = 0.f;
            cardStatsHovered_ = -1;
            return;
        }
        if (panelState_ == EventPanelState::RestDeleteCard)
        {
            // 从删除卡牌面板返回休息区主菜单
            panelState_ = EventPanelState::RestMenu;
            deleteCardHovered_ = -1;
            deleteCardSelected_ = -1;
            deleteCardScrollOffset_ = 0.f;
            deleteCardHoverConfirm_ = false;
            return;
        }
        if (panelState_ != EventPanelState::None)
        {
            // 如果从休息区主菜单Esc，不标记节点完成（可重新进入）
            if (panelState_ == EventPanelState::RestMenu)
            {
                activeRestNode_ = -1;
            }
            closeEventPanel();
            return;
        }
    }

    const sf::Vector2f mousePos = (event.type == sf::Event::MouseMoved)
                                      ? window.mapPixelToCoords({event.mouseMove.x, event.mouseMove.y})
                                      : window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});

    // ===== 新增：事件面板内的鼠标交互 =====
    if (panelState_ == EventPanelState::EventAB)
    {
        if (event.type == sf::Event::MouseMoved)
        {
            // 不需要特殊悬停处理，按钮区域在渲染中判断
            return;
        }
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            // 检查A按钮
            sf::FloatRect btnA(ButtonAX, ButtonY, ButtonW, ButtonH);
            sf::FloatRect btnB(ButtonBX, ButtonY, ButtonW, ButtonH);
            if (btnA.contains(mousePos))
            {
                chooseEventOptionA();
                return;
            }
            if (btnB.contains(mousePos))
            {
                chooseEventOptionB();
                return;
            }
        }
        return; // 事件面板打开时，不处理地图点击
    }

    if (panelState_ == EventPanelState::CardPick)
    {
        if (event.type == sf::Event::MouseMoved)
        {
            hoveredCardPick_ = cardPickAt(mousePos);
            hoverConfirm_ = isConfirmButton(mousePos);
            return;
        }
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            const int cardIdx = cardPickAt(mousePos);
            if (cardIdx >= 0)
            {
                selectCardPick(cardIdx);
                return;
            }
            if (isConfirmButton(mousePos) && selectedCardPick_ >= 0)
            {
                confirmCardPick();
                return;
            }
        }
        return; // 抽卡面板打开时，不处理地图点击
    }

    // ===== 新增：宝箱面板内的鼠标交互 =====
    if (panelState_ == EventPanelState::ChestPick)
    {
        if (event.type == sf::Event::MouseMoved)
        {
            if (!chestCardsRevealed_)
            {
                chestHoveredCard_ = chestCardAt(mousePos);
                chestHoverConfirm_ = isChestConfirmButton(mousePos);
            }
            else
            {
                chestHoveredCard_ = -1;
                chestHoverConfirm_ = false;
            }
            return;
        }
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            const int cardIdx = chestCardAt(mousePos);
            if (cardIdx >= 0 && !chestCardsRevealed_)
            {
                selectChestCard(cardIdx);
                return;
            }
            if (!chestCardsRevealed_ && isChestConfirmButton(mousePos) && chestSelectedCard_ >= 0)
            {
                confirmChestPick();
                return;
            }
        }
        return; // 宝箱面板打开时，不处理地图点击
    }

    // ===== 卡牌数量统计面板交互（支持从休息处或地图进入） =====
    if (panelState_ == EventPanelState::CardStatsBrowse)
    {
        if (event.type == sf::Event::MouseMoved)
        {
            cardStatsHovered_ = cardStatsAt(mousePos);
            return;
        }
        if (event.type == sf::Event::MouseWheelScrolled)
        {
            cardStatsScrollOffset_ -= event.mouseWheelScroll.delta * 40.f;
            clampCardStatsScroll();
            return;
        }
        return;
    }

    // ===== 休息区主菜单交互 =====
    if (panelState_ == EventPanelState::RestMenu)
    {
        if (event.type == sf::Event::MouseMoved)
        {
            hoveredRestButton_ = restButtonAt(mousePos);
            return;
        }
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            const int btn = restButtonAt(mousePos);
            if (btn == 0)
            {
                onRestLifeClicked();
                return;
            }
            if (btn == 1)
            {
                panelState_ = EventPanelState::RestDeleteCard;
                deleteCardHovered_ = -1;
                deleteCardSelected_ = -1;
                deleteCardScrollOffset_ = 0.f;
                deleteCardHoverConfirm_ = false;
                return;
            }
            if (btn == 2)
            {
                onRestSleepClicked();
                return;
            }
        }
        return;
    }

    // ===== 删除卡牌面板交互 =====
    if (panelState_ == EventPanelState::RestDeleteCard)
    {
        if (event.type == sf::Event::MouseMoved)
        {
            deleteCardHovered_ = deleteCardAt(mousePos);
            // 确认按钮检测
            sf::FloatRect confirmRect(ConfirmButtonX, DeleteConfirmY, ConfirmButtonW, ConfirmButtonH);
            deleteCardHoverConfirm_ = confirmRect.contains(mousePos);
            return;
        }
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
        {
            const int cardIdx = deleteCardAt(mousePos);
            if (cardIdx >= 0)
            {
                deleteCardSelected_ = cardIdx;
                return;
            }
            sf::FloatRect confirmRect(ConfirmButtonX, DeleteConfirmY, ConfirmButtonW, ConfirmButtonH);
            if (confirmRect.contains(mousePos) && deleteCardSelected_ >= 0)
            {
                confirmDeleteCard();
                return;
            }
        }
        // 鼠标滚轮滚动卡牌列表
        if (event.type == sf::Event::MouseWheelScrolled)
        {
            deleteCardScrollOffset_ -= event.mouseWheelScroll.delta * 40.f;
            clampDeleteScroll();
            return;
        }
        return;
    }

    // 做梦画面期间不响应任何交互
    if (panelState_ == EventPanelState::RestDream)
    {
        return;
    }

    // 地图交互（无面板时）
    if (event.type == sf::Event::MouseMoved)
    {
        hoveredNode_ = nodeAt(mousePos);
        return;
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left)
    {
        // 检查是否点击了卡牌数量统计图标
        sf::FloatRect cardCountArea(CardCountX, CardCountY, CardCountClickAreaW, CardCountClickAreaH);
        if (cardCountArea.contains(mousePos))
        {
            panelState_ = EventPanelState::CardStatsBrowse;
            cardStatsScrollOffset_ = 0.f;
            cardStatsHovered_ = -1;
            return;
        }

        const int node = nodeAt(mousePos);
        if (node >= 0 && isNodeReachable(node))
        {
            onNodeClicked(node);
        }
    }
}

void MapScene::update(sf::Time delta)
{
    // ===== 宝箱翻面后自动关闭倒计时 =====
    if (chestCardsRevealed_ && panelState_ == EventPanelState::ChestPick)
    {
        chestRevealTimer_ -= delta.asSeconds();
        if (chestRevealTimer_ <= 0.f)
        {
            closeEventPanel();
        }
    }

    // ===== 做梦画面倒计时，结束后回到地图 =====
    if (panelState_ == EventPanelState::RestDream)
    {
        dreamTimer_ -= delta.asSeconds();
        if (dreamTimer_ <= 0.f)
        {
            if (activeRestNode_ >= 0)
            {
                markNodeCompleted(activeRestNode_);
            }
            closeEventPanel();
        }
    }
}

void MapScene::render(sf::RenderTarget &target) const
{
    if (panelState_ == EventPanelState::RestDream)
    {
        drawDreamPanel(target);
    }
    else if (panelState_ == EventPanelState::RestMenu ||
             panelState_ == EventPanelState::RestDeleteCard ||
             (panelState_ == EventPanelState::CardStatsBrowse && cardStatsFromRest_))
    {
        drawRestPanel(target);
        if (panelState_ == EventPanelState::RestDeleteCard)
        {
            drawRestDeletePanel(target);
        }
        if (panelState_ == EventPanelState::CardStatsBrowse)
        {
            drawCardStatsPanel(target);
        }
    }
    else
    {
        drawMapBackground(target);
        drawNodeCovers(target);    // 覆盖节点文字圆圈（隐藏"战""?"等文字）
        drawRouteMap(target);      // 绘制连线+金色悬停圆圈
        drawNodeIcons(target);     // 绘制节点圆圈
        drawCompletedNodes(target); // 绘制已完成节点的红圈
        drawLifeDisplay(target);

        if (panelState_ == EventPanelState::CardStatsBrowse)
        {
            drawCardStatsPanel(target);
        }
        else if (panelState_ != EventPanelState::None)
        {
            drawEventPanel(target);
        }
    }
}

int MapScene::nodeAt(sf::Vector2f point) const
{
    for (std::size_t i = 0; i < nodes_.size(); ++i)
    {
        const sf::Vector2f delta = point - nodes_[i].position;
        if (std::sqrt(delta.x * delta.x + delta.y * delta.y) <= NodeHitRadius)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ===== 杀戮尖塔式：只能从当前位置移动到相连的下一层节点 =====
bool MapScene::isNodeReachable(int nodeIndex) const
{
    if (nodeIndex < 0 || nodeIndex >= static_cast<int>(nodes_.size()))
    {
        return false;
    }
    const auto &node = nodes_[static_cast<std::size_t>(nodeIndex)];

    // 已完成的节点不可再次进入
    if (node.completed)
    {
        return false;
    }

    // 起点不可点击（游戏从这里开始）
    if (node.type == NodeType::Start)
    {
        return false;
    }

    // 检查是否与当前位置直接相连
    if (!areConnected(currentNode_, nodeIndex))
    {
        return false;
    }

    // 确保只能向前移动（目标节点的X坐标必须大于当前节点）
    if (nodes_[static_cast<std::size_t>(nodeIndex)].position.x <=
        nodes_[static_cast<std::size_t>(currentNode_)].position.x)
    {
        return false;
    }

    return true;
}

bool MapScene::areConnected(int a, int b) const
{
    for (const auto &[x, y] : edges_)
    {
        if ((x == a && y == b) || (x == b && y == a))
            return true;
    }
    return false;
}

void MapScene::onNodeClicked(int nodeIndex)
{
    const auto &node = nodes_[static_cast<std::size_t>(nodeIndex)];
    switch (node.type)
    {
    case NodeType::NormalCombat:
    case NodeType::HardCombat:
    case NodeType::BossCombat:  // 添加 Boss 战斗处理
        onCombatNodeClicked(nodeIndex);
        break;
    case NodeType::Event:
        onEventNodeClicked(nodeIndex);
        break;
    case NodeType::Chest:
        onChestNodeClicked(nodeIndex);
        break;
    case NodeType::Rest:
        onRestNodeClicked(nodeIndex);
        break;
    default:
        break;
    }
}

// ===== 标记节点为已完成并同步GameState =====
void MapScene::markNodeCompleted(int nodeIndex)
{
    if (nodeIndex >= 0 && nodeIndex < static_cast<int>(nodes_.size()))
    {
        nodes_[static_cast<std::size_t>(nodeIndex)].completed = true;
        gameState_.nodeCompleted[static_cast<std::size_t>(nodeIndex)] = true;
        currentNode_ = nodeIndex;
        gameState_.currentNode = nodeIndex;
    }
}

void MapScene::onCombatNodeClicked(int nodeIndex)
{
    // ===== 进入战斗时不推进currentNode，只在combatNode记录目标（打赢后才推进） =====
    gameState_.combatNode = nodeIndex;

    // ===== 新增：根据节点类型确定战斗类型 =====
    BattleScene::BattleType battleType = BattleScene::BattleType::Normal;
    const auto& node = nodes_[static_cast<std::size_t>(nodeIndex)];
    if (node.type == NodeType::HardCombat) {
        battleType = BattleScene::BattleType::Hard;
    } else if (node.type == NodeType::BossCombat) {
        // Boss关卡
        battleType = BattleScene::BattleType::Boss;
    }

    // ===== 调试：输出节点索引和战斗类型 =====
    std::cout << "[MapScene] 节点" << nodeIndex << " 战斗类型: ";
    if (battleType == BattleScene::BattleType::Normal) std::cout << "普通";
    else if (battleType == BattleScene::BattleType::Hard) std::cout << "困难";
    else if (battleType == BattleScene::BattleType::Boss) std::cout << "Boss";
    std::cout << " 节点类型: ";
    if (node.type == NodeType::NormalCombat) std::cout << "NormalCombat";
    else if (node.type == NodeType::HardCombat) std::cout << "HardCombat";
    else if (node.type == NodeType::BossCombat) std::cout << "BossCombat";
    std::cout << std::endl;

    // ===== 修改：每场战斗开始前阳光重置为4 =====
    gameState_.sun = 4;

    // ===== 坏事件A：待生成精英僵尸在Hard/Boss战斗中生效 =====
    if (gameState_.pendingExtraEliteZombies > 0 &&
        (battleType == BattleScene::BattleType::Hard || battleType == BattleScene::BattleType::Boss)) {
        gameState_.extraZombiesNextBattle = gameState_.pendingExtraEliteZombies;
        gameState_.pendingExtraEliteZombies = 0;
    }

    // ===== 修改：传递GameState引用和战斗类型给BattleScene =====
    scenes_.change(std::make_unique<BattleScene>(assets_, scenes_, gameState_, battleType));
}

void MapScene::onEventNodeClicked(int nodeIndex)
{
    activeEventNode_ = nodeIndex;
    triggerRandomEvent();
}

void MapScene::onChestNodeClicked(int nodeIndex)
{
    activeChestNode_ = nodeIndex;
    prepareChestCards();
    panelState_ = EventPanelState::ChestPick;
}

void MapScene::onRestNodeClicked(int nodeIndex)
{
    activeRestNode_ = nodeIndex;
    hoveredRestButton_ = -1;
    panelState_ = EventPanelState::RestMenu;
}

// ===== 新增：触发随机事件 =====
void MapScene::triggerRandomEvent()
{
    // 50%概率好事件/坏事件
    std::mt19937 rng(std::random_device{}());
    std::uniform_int_distribution<int> dist(0, 1);
    currentEventKind_ = (dist(rng) == 0) ? RandomEventKind::Good : RandomEventKind::Bad;
    panelState_ = EventPanelState::EventAB;
}

// ===== 新增：选择事件选项A =====
void MapScene::chooseEventOptionA()
{
    if (currentEventKind_ == RandomEventKind::Good)
    {
        // 好事件A：植物补给 → 进入三选一植物卡
        prepareCardChoices(CardKind::Plant);
        panelState_ = EventPanelState::CardPick;
    }
    else
    {
        // 坏事件A：强行突破，下一场战斗额外生成3个困难僵尸（铁桶/撑杆）
        gameState_.pendingExtraEliteZombies += 3;
        // 标记节点完成并更新当前位置
        if (activeEventNode_ >= 0)
        {
            markNodeCompleted(activeEventNode_);
        }
        closeEventPanel();
    }
}

// ===== 新增：选择事件选项B =====
void MapScene::chooseEventOptionB()
{
    if (currentEventKind_ == RandomEventKind::Good)
    {
        // 好事件B：技能补给 → 进入三选一技能卡
        prepareCardChoices(CardKind::Skill);
        panelState_ = EventPanelState::CardPick;
    }
    else
    {
        // 坏事件B：全局生命-10
        gameState_.life = std::max(0, gameState_.life - 10);
        // 标记节点完成并更新当前位置
        if (activeEventNode_ >= 0)
        {
            markNodeCompleted(activeEventNode_);
        }
        closeEventPanel();
    }
}

// ===== 新增：准备卡牌选择 =====
void MapScene::prepareCardChoices(CardKind kind)
{
    cardPickKind_ = kind;
    selectedCardPick_ = -1;
    hoveredCardPick_ = -1;
    hoverConfirm_ = false;

    std::vector<CardData> pool = (kind == CardKind::Plant) ? createPlantPool() : createSkillPool();
    pool = filterOwnedCards(pool);

    // 随机打乱并取前3张
    std::shuffle(pool.begin(), pool.end(), std::mt19937(std::random_device{}()));
    if (pool.size() > CardPickCount)
    {
        pool.resize(CardPickCount);
    }
    cardChoices_ = std::move(pool);
}

// ===== 新增：过滤已拥有的卡牌 =====
std::vector<CardData> MapScene::filterOwnedCards(const std::vector<CardData> &pool) const
{
    if (!scenes_.hasPlayerDeck())
    {
        return pool;
    }
    const auto &deck = scenes_.playerDeck();
    std::vector<CardData> result;
    for (const auto &card : pool)
    {
        bool owned = false;
        for (const auto &ownedCard : deck)
        {
            if (ownedCard.id == card.id)
            {
                owned = true;
                break;
            }
        }
        if (!owned)
        {
            result.push_back(card);
        }
    }
    // 如果过滤后不足3张，则放宽条件（允许已有卡牌）
    if (result.size() < static_cast<std::size_t>(CardPickCount))
    {
        for (const auto &card : pool)
        {
            bool alreadyInResult = false;
            for (const auto &r : result)
            {
                if (r.id == card.id)
                {
                    alreadyInResult = true;
                    break;
                }
            }
            if (!alreadyInResult)
            {
                result.push_back(card);
            }
            if (result.size() >= static_cast<std::size_t>(CardPickCount))
            {
                break;
            }
        }
    }
    return result;
}

// ===== 新增：卡牌选择位置检测 =====
int MapScene::cardPickAt(sf::Vector2f point) const
{
    for (int i = static_cast<int>(cardChoices_.size()) - 1; i >= 0; --i)
    {
        if (cardPickBounds(i).contains(point))
        {
            return i;
        }
    }
    return -1;
}

sf::FloatRect MapScene::cardPickBounds(int index) const
{
    return {PickCardX + static_cast<float>(index) * (PickCardW + PickCardGap),
            PickCardY, PickCardW, PickCardH};
}

void MapScene::selectCardPick(int index)
{
    if (index >= 0 && index < static_cast<int>(cardChoices_.size()))
    {
        selectedCardPick_ = index;
    }
}

// ===== 新增：确认卡牌选择 =====
void MapScene::confirmCardPick()
{
    if (selectedCardPick_ < 0 || selectedCardPick_ >= static_cast<int>(cardChoices_.size()))
    {
        return;
    }

    // 将选中的卡牌加入玩家牌组
    std::vector<CardData> deck;
    if (scenes_.hasPlayerDeck())
    {
        deck = scenes_.playerDeck();
    }
    deck.push_back(cardChoices_[static_cast<std::size_t>(selectedCardPick_)]);
    scenes_.setPlayerDeck(std::move(deck));

    // 标记节点完成并更新当前位置
    if (activeEventNode_ >= 0)
    {
        markNodeCompleted(activeEventNode_);
    }

    closeEventPanel();
}

// ===== 新增：关闭事件面板 =====
void MapScene::closeEventPanel()
{
    panelState_ = EventPanelState::None;
    activeEventNode_ = -1;
    cardChoices_.clear();
    selectedCardPick_ = -1;
    hoveredCardPick_ = -1;
    hoverConfirm_ = false;
    activeChestNode_ = -1;
    chestHoveredCard_ = -1;
    chestSelectedCard_ = -1;
    chestCardsRevealed_ = false;
    chestHoverConfirm_ = false;
    chestRevealTimer_ = 0.f;
    activeRestNode_ = -1;
    hoveredRestButton_ = -1;
    deleteCardHovered_ = -1;
    deleteCardSelected_ = -1;
    deleteCardScrollOffset_ = 0.f;
    deleteCardHoverConfirm_ = false;
}

bool MapScene::isConfirmButton(sf::Vector2f point) const
{
    return sf::FloatRect(ConfirmButtonX, ConfirmButtonY, ConfirmButtonW, ConfirmButtonH)
        .contains(point);
}

void MapScene::drawMapBackground(sf::RenderTarget &target) const
{
    const sf::Texture *texture = assets_.getTexture("map_background");
    if (!texture)
    {
        target.draw(background_);
        return;
    }

    sf::Sprite sprite(*texture);
    const sf::View view = target.getView();
    const sf::Vector2f targetSize = view.getSize();
    const sf::Vector2f topLeft = view.getCenter() - targetSize * 0.5f;
    const sf::Vector2u textureSize = texture->getSize();
    sprite.setPosition(topLeft);
    sprite.setScale(targetSize.x / static_cast<float>(textureSize.x),
                    targetSize.y / static_cast<float>(textureSize.y));
    target.draw(sprite);
}

// ===== 覆盖节点上的文字圆圈（隐藏"战""?""箱"等文字，保留金色悬停效果） =====
void MapScene::drawNodeCovers(sf::RenderTarget &target) const {
    constexpr float CoverRadius = 50.f;  // 略小于NodeHitRadius(56)，确保覆盖文字但不至于过大
    for (const auto &node : nodes_) {
        // 跳过已完成节点（它们有红圈标记，不需要覆盖）
        if (node.completed) {
            continue;
        }
        sf::CircleShape cover(CoverRadius);
        cover.setOrigin({CoverRadius, CoverRadius});
        cover.setPosition(node.position);
        // 透明覆盖（隐藏节点文字圆圈，不变更渲染管线）
        cover.setFillColor(sf::Color::Transparent);
        target.draw(cover);
    }
}

void MapScene::drawRouteMap(sf::RenderTarget &target) const
{
    // 绘制悬停高亮效果
    for (std::size_t i = 0; i < nodes_.size(); ++i)
    {
        if (hoveredNode_ == static_cast<int>(i) && isNodeReachable(static_cast<int>(i)))
        {
            sf::CircleShape hover(HoverRadius);
            hover.setOrigin({HoverRadius, HoverRadius});
            hover.setPosition(nodes_[i].position);
            hover.setFillColor(sf::Color(255, 242, 129, 42));
            hover.setOutlineColor(sf::Color(255, 236, 120, 210));
            hover.setOutlineThickness(4.f);
            target.draw(hover);
        }
    }
}

void MapScene::drawCompletedMarker(sf::RenderTarget &target, sf::Vector2f center) const
{
    center.y -= 5.f;  // 红圈上移5px
    const sf::Texture *texture = assets_.getTexture("map_cleared_ring");
    if (!texture)
    {
        sf::CircleShape fallback(CompletedMarkerDiameter * 0.5f);
        fallback.setOrigin({CompletedMarkerDiameter * 0.5f, CompletedMarkerDiameter * 0.5f});
        fallback.setPosition(center);
        fallback.setFillColor(sf::Color::Transparent);
        fallback.setOutlineColor(sf::Color(224, 48, 36, 230));
        fallback.setOutlineThickness(8.f);
        target.draw(fallback);
        return;
    }

    sf::Sprite marker(*texture);
    const sf::Vector2u size = texture->getSize();
    marker.setOrigin({static_cast<float>(size.x) * 0.5f, static_cast<float>(size.y) * 0.5f});
    marker.setPosition(center);
    const float scale = CompletedMarkerDiameter / static_cast<float>(size.x);
    marker.setScale({scale, scale});
    target.draw(marker);
}

// ===== 绘制所有已完成节点的红圈标记 =====
void MapScene::drawCompletedNodes(sf::RenderTarget &target) const
{
    for (const auto &node : nodes_)
    {
        if (node.completed)
        {
            // 红圈居中于节点位置
            drawCompletedMarker(target, node.position);
        }
    }
}

// ===== 新增：绘制节点图标（已隐藏） =====
void MapScene::drawNodeIcons(sf::RenderTarget &target) const
{
    (void)target;
}

// ===== 新增：绘制全局生命值 =====
void MapScene::drawLifeDisplay(sf::RenderTarget &target) const
{
    const sf::Texture *brainTex = assets_.getTexture("brain_hp");
    if (brainTex)
    {
        sf::Sprite brain(*brainTex);
        brain.setPosition({BrainX, BrainY});
        brain.setScale(BrainW / static_cast<float>(brainTex->getSize().x),
                       BrainH / static_cast<float>(brainTex->getSize().y));
        target.draw(brain);

        drawLabel(target, std::to_string(gameState_.life),
                  {BrainTextX, BrainTextY}, 40,
                  sf::Color::White);
    }
    else
    {
        // 降级：无纹理时保留原来的文字显示
        sf::RectangleShape panel({180.f, 42.f});
        panel.setPosition({20.f, 20.f});
        panel.setFillColor(sf::Color(24, 28, 26, 180));
        panel.setOutlineColor(sf::Color(240, 136, 132, 150));
        panel.setOutlineThickness(2.f);
        target.draw(panel);
        drawLabel(target, "全局生命: " + std::to_string(gameState_.life),
                  {BrainTextX, BrainTextY}, 40, sf::Color(240, 136, 132));
    }

    // ===== 绘制卡牌数量统计 =====
    const sf::Texture *cardCountTex = assets_.getTexture("card_count");
    if (cardCountTex)
    {
        sf::Sprite cardCount(*cardCountTex);
        cardCount.setPosition({CardCountX, CardCountY});
        cardCount.setScale(CardCountW / static_cast<float>(cardCountTex->getSize().x),
                           CardCountH / static_cast<float>(cardCountTex->getSize().y));
        target.draw(cardCount);

        const int totalCards = scenes_.hasPlayerDeck()
                                   ? static_cast<int>(scenes_.playerDeck().size())
                                   : 0;
        drawLabel(target, std::to_string(totalCards),
                  {CardCountTextX, CardCountTextY}, 40,
                  sf::Color::White);
    }
    else
    {
        const int totalCards = scenes_.hasPlayerDeck()
                                   ? static_cast<int>(scenes_.playerDeck().size())
                                   : 0;
        drawLabel(target, "卡牌: " + std::to_string(totalCards),
                  {CardCountTextX, CardCountTextY}, 40, sf::Color(240, 136, 132));
    }
}

// ===== 新增：绘制事件面板 =====
void MapScene::drawEventPanel(sf::RenderTarget &target) const
{
    // 半透明黑色遮罩
    sf::RectangleShape shade({LogicalWidth, LogicalHeight});
    shade.setFillColor(sf::Color(0, 0, 0, 140));
    target.draw(shade);

    if (panelState_ == EventPanelState::EventAB)
    {
        drawEventAB(target);
    }
    else if (panelState_ == EventPanelState::CardPick)
    {
        drawCardPick(target);
    }
    else if (panelState_ == EventPanelState::ChestPick)
    {
        drawChestPanel(target);
    }
}

void MapScene::drawEventAB(sf::RenderTarget &target) const
{
    // 事件图片
    const std::string textureId = (currentEventKind_ == RandomEventKind::Good)
                                      ? "event_good"
                                      : "event_bad";
    const sf::Texture *texture = assets_.getTexture(textureId);
    if (texture)
    {
        sf::Sprite sprite(*texture);
        sprite.setPosition({EventImageX, EventImageY});
        sprite.setScale(EventImageW / static_cast<float>(texture->getSize().x),
                        EventImageH / static_cast<float>(texture->getSize().y));
        target.draw(sprite);
    }

    // A按钮（使用素材图片，按比例缩放）
    const sf::Texture *btnATexture = assets_.getTexture("option_a");
    if (btnATexture)
    {
        sf::Sprite btnA(*btnATexture);
        btnA.setPosition({ButtonAX, ButtonY});
        btnA.setScale(ButtonW / static_cast<float>(btnATexture->getSize().x),
                      ButtonH / static_cast<float>(btnATexture->getSize().y));
        target.draw(btnA);
    }

    // B按钮（使用素材图片，按比例缩放）
    const sf::Texture *btnBTexture = assets_.getTexture("option_b");
    if (btnBTexture)
    {
        sf::Sprite btnB(*btnBTexture);
        btnB.setPosition({ButtonBX, ButtonY});
        btnB.setScale(ButtonW / static_cast<float>(btnBTexture->getSize().x),
                      ButtonH / static_cast<float>(btnBTexture->getSize().y));
        target.draw(btnB);
    }
}

void MapScene::drawCardPick(sf::RenderTarget &target) const
{
    // 抽卡背景
    const sf::Texture *bgTexture = assets_.getTexture("card_pick_bg");
    if (bgTexture)
    {
        sf::Sprite bg(*bgTexture);
        const sf::Vector2u bgSize = bgTexture->getSize();
        bg.setScale(LogicalWidth / static_cast<float>(bgSize.x),
                    LogicalHeight / static_cast<float>(bgSize.y));
        target.draw(bg);
    }

    // 绘制三张卡牌（无标题文字，与DraftScene风格统一）
    for (int i = 0; i < static_cast<int>(cardChoices_.size()); ++i)
    {
        const bool hovered = (hoveredCardPick_ == i);
        const bool selected = (selectedCardPick_ == i);
        drawChoiceCard(target, cardChoices_[static_cast<std::size_t>(i)], cardPickBounds(i),
                       hovered, selected);
    }

    // 确认按钮
    const sf::Texture *confirmTexture = assets_.getTexture("confirm_button");
    if (confirmTexture)
    {
        sf::Sprite confirm(*confirmTexture);
        confirm.setPosition({ConfirmButtonX, ConfirmButtonY});
        const float scaleX = ConfirmButtonW / static_cast<float>(confirmTexture->getSize().x);
        const float scaleY = ConfirmButtonH / static_cast<float>(confirmTexture->getSize().y);
        confirm.setScale(scaleX, scaleY);
        // 未选中卡牌时半透明
        if (selectedCardPick_ < 0)
        {
            confirm.setColor(sf::Color(255, 255, 255, 120));
        }
        else if (hoverConfirm_)
        {
            confirm.setColor(sf::Color(255, 255, 220, 255));
        }
        target.draw(confirm);
    }
    else
    {
        sf::RectangleShape confirm({ConfirmButtonW, ConfirmButtonH});
        confirm.setPosition({ConfirmButtonX, ConfirmButtonY});
        confirm.setFillColor(selectedCardPick_ < 0 ? sf::Color(100, 100, 100, 150)
                                                   : (hoverConfirm_ ? sf::Color(140, 200, 90)
                                                                    : sf::Color(110, 170, 70)));
        confirm.setOutlineColor(sf::Color(200, 230, 160));
        confirm.setOutlineThickness(3.f);
        target.draw(confirm);
        drawLabel(target, "确认", {ConfirmButtonX + 48.f, ConfirmButtonY + 12.f}, 20,
                  sf::Color(245, 241, 216));
    }

    // 悬停提示：显示卡牌功能和介绍
    if (hoveredCardPick_ >= 0 && hoveredCardPick_ < static_cast<int>(cardChoices_.size()))
    {
        const auto &card = cardChoices_[static_cast<std::size_t>(hoveredCardPick_)];
        const sf::Font* font = assets_.getFont("default");
        if (font) {
            sf::FloatRect tipCardBounds = cardPickBounds(hoveredCardPick_);
            CardTooltip::drawCardTooltip(target, *font, card.name, card.description,
                                         tipCardBounds, LogicalWidth, LogicalHeight);
        }
    }
}

void MapScene::drawChoiceCard(sf::RenderTarget &target, const CardData &card,
                              sf::FloatRect bounds, bool hovered, bool selected) const
{
    if (card.kind == CardKind::Plant)
    {
        const sf::Texture *texture = plantTexture(card.id);
        if (texture)
        {
            drawTexturedCard(target, *texture, bounds, -1, hovered, selected);
            return;
        }
    }

    if (card.kind == CardKind::Skill)
    {
        const sf::Texture *texture = skillTexture(card.id);
        if (texture)
        {
            drawTexturedCard(target, *texture, bounds, -1, hovered, selected);
            return;
        }
    }

    // Fallback：无纹理时手绘卡牌
    sf::RectangleShape shape({bounds.width, bounds.height});
    shape.setPosition({bounds.left, bounds.top});
    sf::Color fill = sf::Color(66, 74, 128);
    if (selected)
    {
        fill = sf::Color(100, 110, 170);
    }
    shape.setFillColor(fill);
    sf::Color outline = hovered ? sf::Color(255, 238, 120) : sf::Color(224, 210, 144);
    if (selected)
    {
        outline = sf::Color(255, 230, 92);
    }
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(selected ? 5.f : (hovered ? 4.f : 2.f));
    target.draw(shape);

    sf::RectangleShape band({bounds.width, 28.f});
    band.setPosition({bounds.left, bounds.top});
    band.setFillColor(sf::Color(54, 60, 105));
    target.draw(band);

    drawLabel(target, "技能", {bounds.left + 18.f, bounds.top + 5.f}, 16,
              sf::Color(240, 238, 218));
    drawLabel(target, card.name, {bounds.left + 22.f, bounds.top + 44.f}, 24,
              sf::Color(245, 241, 216));
    drawLabel(target, card.description, {bounds.left + 22.f, bounds.top + 84.f}, 16,
              sf::Color(224, 226, 204));
    drawLabel(target, "阳光 " + std::to_string(card.cost),
              {bounds.left + bounds.width - 86.f, bounds.top + 10.f}, 15,
              sf::Color(252, 221, 97));

    // 选中效果：发光边框已在上面处理
}

void MapScene::drawTexturedCard(sf::RenderTarget &target, const sf::Texture &texture,
                                sf::FloatRect bounds, int health, bool hovered,
                                bool selected) const
{
    // 保持原图比例（contain模式）：按比例缩放后居中放入 bounds 框内
    sf::Sprite sprite(texture);
    const sf::Vector2u textureSize = texture.getSize();
    const float scaleX = bounds.width / static_cast<float>(textureSize.x);
    const float scaleY = bounds.height / static_cast<float>(textureSize.y);
    const float scale = std::min(scaleX, scaleY);
    const float imgW = static_cast<float>(textureSize.x) * scale;
    const float imgH = static_cast<float>(textureSize.y) * scale;
    const float offsetX = (bounds.width - imgW) * 0.5f;
    const float offsetY = (bounds.height - imgH) * 0.5f;
    sprite.setPosition({bounds.left + offsetX, bounds.top + offsetY});
    sprite.setScale(scale, scale);

    // 选中时高亮
    if (selected)
    {
        sprite.setColor(sf::Color(255, 255, 220, 255));
    }
    target.draw(sprite);

    const sf::Font *font = assets_.getFont("default");
    if (font && health >= 0)
    {
        const std::string text = std::to_string(health);
        unsigned size = static_cast<unsigned>(std::max(9.f, std::min(21.f, bounds.height * 0.205f)));
        sf::Text label(sf::String::fromUtf8(text.begin(), text.end()), *font, size);
        label.setStyle(sf::Text::Bold);
        sf::FloatRect textBounds = label.getLocalBounds();
        label.setOrigin({textBounds.left + textBounds.width * 0.5f,
                         textBounds.top + textBounds.height * 0.5f});
        label.setPosition({bounds.left + bounds.width * 0.875f,
                           bounds.top + bounds.height * 0.815f});
        label.setFillColor(sf::Color(18, 10, 6));
        target.draw(label);
    }

    // 悬停/选中边框
    if (hovered || selected)
    {
        sf::RectangleShape frame({bounds.width, bounds.height});
        frame.setPosition({bounds.left, bounds.top});
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(selected ? sf::Color(255, 236, 92) : sf::Color(255, 238, 120));
        frame.setOutlineThickness(selected ? 5.f : 4.f);
        target.draw(frame);
    }

    // 选中时添加阴影遮罩效果
    if (selected)
    {
        sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
        glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(255, 230, 100, 100));
        glow.setOutlineThickness(6.f);
        target.draw(glow);
    }
}

// ===== 新增：卡牌池 =====
std::vector<CardData> MapScene::createPlantPool() const
{
    return {
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"sunflower", "向日葵", CardTooltip::getCardDescription("sunflower"), CardKind::Plant, 1, false},
        {"wall_nut", "坚果墙", CardTooltip::getCardDescription("wall_nut"), CardKind::Plant, 1, false},
        {"potato_mine", "土豆雷", CardTooltip::getCardDescription("potato_mine"), CardKind::Plant, 1, true},
        {"cherry_bomb", "樱桃炸弹", CardTooltip::getCardDescription("cherry_bomb"), CardKind::Plant, 3, true},
        {"melon_pult", "西瓜投手", CardTooltip::getCardDescription("melon_pult"), CardKind::Plant, 4, true},
        {"gold_bloom", "黄金蓓蕾", CardTooltip::getCardDescription("gold_bloom"), CardKind::Plant, 0, false},
        {"ice_shroom", "寒冰菇", CardTooltip::getCardDescription("ice_shroom"), CardKind::Plant, 4, false},
        {"heavenly_peach", "仙桃", CardTooltip::getCardDescription("heavenly_peach"), CardKind::Plant, 2, true},
        {"revenge", "复仇菇", CardTooltip::getCardDescription("revenge"), CardKind::Plant, 2, true},
    };
}

std::vector<CardData> MapScene::createSkillPool() const
{
    return {
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"sun_shovel", "阳光铲", CardTooltip::getCardDescription("sun_shovel"), CardKind::Skill, 1, true},
        {"group_up", "抱团", CardTooltip::getCardDescription("group_up"), CardKind::Skill, 2, false},
        {"sonic_boom", "音爆", CardTooltip::getCardDescription("sonic_boom"), CardKind::Skill, 2, true},
        {"overload", "过载", CardTooltip::getCardDescription("overload"), CardKind::Skill, 2, false},
        {"blood_debt", "血债血偿", CardTooltip::getCardDescription("blood_debt"), CardKind::Skill, 1, true},
        {"mobile_roots", "活动根须", CardTooltip::getCardDescription("mobile_roots"), CardKind::Skill, 1, true},
        {"magic_change", "魔术把戏", CardTooltip::getCardDescription("magic_change"), CardKind::Skill, 0, true},
        {"sunshine_producer", "光合改造", CardTooltip::getCardDescription("sunshine_producer"), CardKind::Skill, 2, true},
        {"forward", "前进", CardTooltip::getCardDescription("forward"), CardKind::Skill, 2, true},
    };
}

int MapScene::plantHealth(const std::string &id) const
{
    if (id == "pea_shooter")
    {
        return 10;
    }
    if (id == "sunflower")
    {
        return 15;
    }
    if (id == "wall_nut")
    {
        return 30;
    }
    if (id == "melon_pult")
    {
        return 16;
    }
    if (id == "heavenly_peach")
    {
        return 15;
    }
    if (id == "revenge")
    {
        return 15;
    }
    if (id == "potato_mine" || id == "cherry_bomb" || id == "gold_bloom" ||
        id == "ice_shroom")
    {
        return 1;
    }
    return 0;
}

const sf::Texture *MapScene::plantTexture(const std::string &id) const
{
    if (id.empty())
    {
        return nullptr;
    }
    return assets_.getTexture("plant_card_" + id);
}

const sf::Texture *MapScene::skillTexture(const std::string &id) const
{
    if (id.empty())
    {
        return nullptr;
    }
    return assets_.getTexture("skill_card_" + id);
}

// ===== 宝箱面板常量（与抽卡界面一致：card_pick_bg蒙版 + 居中布局） =====
constexpr float ChestTextY = 100.f;
constexpr float ChestCardW = 260.f;
constexpr float ChestCardH = 144.f;
constexpr float ChestCardX = (LogicalWidth - ChestCardW) * 0.5f; // 水平居中 510
constexpr float ChestCardGap = 30.f;
constexpr float ChestCardPlantY = 160.f;
constexpr float ChestCardSkillY = ChestCardPlantY + ChestCardH + ChestCardGap; // 334
constexpr float ChestConfirmButtonY = ChestCardSkillY + ChestCardH + 40.f;     // 518

// ===== 新增：准备宝箱卡牌 =====
void MapScene::prepareChestCards()
{
    chestHoveredCard_ = -1;
    chestSelectedCard_ = -1;
    chestCardsRevealed_ = false;
    chestHoverConfirm_ = false;

    // 植物卡：从未拥有的卡池中随机选一张
    std::vector<CardData> plantPool = filterOwnedCards(createPlantPool());
    if (plantPool.empty())
    {
        plantPool = createPlantPool(); //  fallback：如果全部拥有，则从完整池选
    }
    std::shuffle(plantPool.begin(), plantPool.end(), std::mt19937(std::random_device{}()));
    chestPlantCard_ = plantPool.empty() ? CardData{} : plantPool[0];

    // 技能卡：从未拥有的卡池中随机选一张
    std::vector<CardData> skillPool = filterOwnedCards(createSkillPool());
    if (skillPool.empty())
    {
        skillPool = createSkillPool();
    }
    std::shuffle(skillPool.begin(), skillPool.end(), std::mt19937(std::random_device{}()));
    chestSkillCard_ = skillPool.empty() ? CardData{} : skillPool[0];
}

// ===== 新增：检测鼠标在哪张宝箱卡上 =====
int MapScene::chestCardAt(sf::Vector2f point) const
{
    sf::FloatRect plantRect(ChestCardX, ChestCardPlantY, ChestCardW, ChestCardH);
    sf::FloatRect skillRect(ChestCardX, ChestCardSkillY, ChestCardW, ChestCardH);
    if (plantRect.contains(point))
        return 0;
    if (skillRect.contains(point))
        return 1;
    return -1;
}

// ===== 新增：选择宝箱卡 =====
void MapScene::selectChestCard(int index)
{
    if (!chestCardsRevealed_)
    {
        chestSelectedCard_ = index;
    }
}

// ===== 新增：确认宝箱选择（翻面展示 + 3秒后自动关闭） =====
void MapScene::confirmChestPick()
{
    if (chestSelectedCard_ < 0 || chestCardsRevealed_)
        return;

    // 翻面
    chestCardsRevealed_ = true;
    chestRevealTimer_ = 3.f;

    // 将选中的卡加入牌组
    std::vector<CardData> deck;
    if (scenes_.hasPlayerDeck())
    {
        deck = scenes_.playerDeck();
    }
    if (chestSelectedCard_ == 0)
    {
        deck.push_back(chestPlantCard_);
    }
    else
    {
        deck.push_back(chestSkillCard_);
    }
    scenes_.setPlayerDeck(std::move(deck));

    // 标记节点完成并更新当前位置
    if (activeChestNode_ >= 0)
    {
        markNodeCompleted(activeChestNode_);
    }
}

// ===== 新增：宝箱确认按钮区域检测 =====
bool MapScene::isChestConfirmButton(sf::Vector2f point) const
{
    return sf::FloatRect(ConfirmButtonX, ChestConfirmButtonY, ConfirmButtonW, ConfirmButtonH)
        .contains(point);
}

// ===== 新增：绘制宝箱面板 =====
void MapScene::drawChestPanel(sf::RenderTarget &target) const
{
    // 蒙版背景（与抽卡界面一致）
    const sf::Texture *bgTexture = assets_.getTexture("card_pick_bg");
    if (bgTexture)
    {
        sf::Sprite bg(*bgTexture);
        const sf::Vector2u bgSize = bgTexture->getSize();
        bg.setScale(LogicalWidth / static_cast<float>(bgSize.x),
                    LogicalHeight / static_cast<float>(bgSize.y));
        target.draw(bg);
    }

    // 文字提示（居中）
    const std::string tipText = chestCardsRevealed_
                                    ? "卡牌已翻开"
                                    : "从以下卡牌中随机翻开一张进入卡组";
    const sf::Font *font = assets_.getFont("default");
    float textWidth = 0.f;
    if (font)
    {
        sf::Text measure(sf::String::fromUtf8(tipText.begin(), tipText.end()), *font, 22);
        textWidth = measure.getLocalBounds().width;
    }
    float textX = (LogicalWidth - textWidth) * 0.5f;
    drawLabel(target, tipText, {textX, ChestTextY}, 22, sf::Color(238, 232, 212));

    // 植物卡（卡背或正面）
    {
        sf::FloatRect bounds(ChestCardX, ChestCardPlantY, ChestCardW, ChestCardH);
        bool hovered = (chestHoveredCard_ == 0);
        bool selected = (chestSelectedCard_ == 0);
        if (!chestCardsRevealed_)
        {
            const sf::Texture *backTexture = assets_.getTexture("card_back_plant");
            if (backTexture)
            {
                sf::Sprite sprite(*backTexture);
                sprite.setPosition({bounds.left, bounds.top});
                sprite.setScale(bounds.width / static_cast<float>(backTexture->getSize().x),
                                bounds.height / static_cast<float>(backTexture->getSize().y));
                if (selected)
                {
                    sprite.setColor(sf::Color(255, 255, 220, 255));
                }
                target.draw(sprite);
            }
            if (hovered || selected)
            {
                sf::RectangleShape frame({bounds.width, bounds.height});
                frame.setPosition({bounds.left, bounds.top});
                frame.setFillColor(sf::Color::Transparent);
                frame.setOutlineColor(selected ? sf::Color(255, 236, 92) : sf::Color(255, 238, 120));
                frame.setOutlineThickness(selected ? 5.f : 4.f);
                target.draw(frame);
            }
            if (selected)
            {
                sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
                glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
                glow.setFillColor(sf::Color::Transparent);
                glow.setOutlineColor(sf::Color(255, 230, 100, 100));
                glow.setOutlineThickness(6.f);
                target.draw(glow);
            }
        }
        else
        {
            drawChoiceCard(target, chestPlantCard_, bounds, false, selected);
        }
    }

    // 技能卡（卡背或正面）
    {
        sf::FloatRect bounds(ChestCardX, ChestCardSkillY, ChestCardW, ChestCardH);
        bool hovered = (chestHoveredCard_ == 1);
        bool selected = (chestSelectedCard_ == 1);
        if (!chestCardsRevealed_)
        {
            const sf::Texture *backTexture = assets_.getTexture("card_back_skill");
            if (backTexture)
            {
                sf::Sprite sprite(*backTexture);
                sprite.setPosition({bounds.left, bounds.top});
                sprite.setScale(bounds.width / static_cast<float>(backTexture->getSize().x),
                                bounds.height / static_cast<float>(backTexture->getSize().y));
                if (selected)
                {
                    sprite.setColor(sf::Color(255, 255, 220, 255));
                }
                target.draw(sprite);
            }
            if (hovered || selected)
            {
                sf::RectangleShape frame({bounds.width, bounds.height});
                frame.setPosition({bounds.left, bounds.top});
                frame.setFillColor(sf::Color::Transparent);
                frame.setOutlineColor(selected ? sf::Color(255, 236, 92) : sf::Color(255, 238, 120));
                frame.setOutlineThickness(selected ? 5.f : 4.f);
                target.draw(frame);
            }
            if (selected)
            {
                sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
                glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
                glow.setFillColor(sf::Color::Transparent);
                glow.setOutlineColor(sf::Color(255, 230, 100, 100));
                glow.setOutlineThickness(6.f);
                target.draw(glow);
            }
        }
        else
        {
            drawChoiceCard(target, chestSkillCard_, bounds, false, selected);
        }
    }

    // 确认按钮（仅未翻面时显示）
    if (!chestCardsRevealed_)
    {
        const sf::Texture *confirmTexture = assets_.getTexture("confirm_button");
        if (confirmTexture)
        {
            sf::Sprite confirm(*confirmTexture);
            confirm.setPosition({ConfirmButtonX, ChestConfirmButtonY});
            const float scaleX = ConfirmButtonW / static_cast<float>(confirmTexture->getSize().x);
            const float scaleY = ConfirmButtonH / static_cast<float>(confirmTexture->getSize().y);
            confirm.setScale(scaleX, scaleY);
            if (chestSelectedCard_ < 0)
            {
                confirm.setColor(sf::Color(255, 255, 255, 120));
            }
            else if (chestHoverConfirm_)
            {
                confirm.setColor(sf::Color(255, 255, 220, 255));
            }
            target.draw(confirm);
        }
    }

    // ===== 宝箱卡牌悬停提示（翻面后才显示） =====
    if (chestCardsRevealed_ && chestHoveredCard_ >= 0)
    {
        const CardData* hovCard = nullptr;
        float cardTopY = 0.f;
        if (chestHoveredCard_ == 0) {
            hovCard = &chestPlantCard_;
            cardTopY = ChestCardPlantY;
        } else if (chestHoveredCard_ == 1) {
            hovCard = &chestSkillCard_;
            cardTopY = ChestCardSkillY;
        }

        if (hovCard && !hovCard->id.empty())
        {
            const sf::Font *font = assets_.getFont("default");
            if (font) {
                sf::FloatRect chestBounds(ChestCardX, cardTopY, ChestCardW, ChestCardH);
                CardTooltip::drawCardTooltip(target, *font, hovCard->name, hovCard->description,
                                             chestBounds, LogicalWidth, LogicalHeight);
            }
        }
    }
}

// ===== 休息区：获取非僵尸卡牌索引列表 =====
std::vector<int> MapScene::getNonZombieIndices() const
{
    std::vector<int> indices;
    if (!scenes_.hasPlayerDeck())
        return indices;
    const auto &deck = scenes_.playerDeck();
    for (int i = 0; i < static_cast<int>(deck.size()); ++i)
    {
        if (deck[static_cast<std::size_t>(i)].kind != CardKind::Zombie)
        {
            indices.push_back(i);
        }
    }
    return indices;
}

// ===== 休息区：检测鼠标在哪个按钮上 =====
int MapScene::restButtonAt(sf::Vector2f point) const
{
    sf::FloatRect lifeBtn(RestBtnLifeX, RestBtnY, RestBtnLifeW, RestBtnH);
    sf::FloatRect deleteBtn(RestBtnDeleteX, RestBtnY, RestBtnDeleteW, RestBtnH);
    sf::FloatRect sleepBtn(RestBtnSleepX, RestBtnSleepY, RestBtnSleepW, RestBtnSleepH);
    if (lifeBtn.contains(point))
        return 0;
    if (deleteBtn.contains(point))
        return 1;
    if (sleepBtn.contains(point))
        return 2;
    return -1;
}

// ===== 休息区：生命值+5 =====
void MapScene::onRestLifeClicked()
{
    gameState_.life += 5;
    if (activeRestNode_ >= 0)
    {
        markNodeCompleted(activeRestNode_);
    }
    closeEventPanel();
}

// ===== 休息区：睡个觉 =====
void MapScene::onRestSleepClicked()
{
    panelState_ = EventPanelState::RestDream;
    dreamTimer_ = 2.f;
}

// ===== 删除卡牌面板：检测鼠标在哪个卡上 =====
int MapScene::deleteCardAt(sf::Vector2f point) const
{
    const auto nzIndices = getNonZombieIndices();
    const int count = static_cast<int>(nzIndices.size());
    for (int i = 0; i < count; ++i)
    {
        const int col = i % DeleteCardCols;
        const int row = i / DeleteCardCols;
        const float x = DeleteCardStartX + static_cast<float>(col) * (PickCardW + DeleteCardGapX);
        const float y = DeleteCardStartY + static_cast<float>(row) * (PickCardH + DeleteCardRowGap) - deleteCardScrollOffset_;
        // 只检测可见区域内的卡牌
        if (y + PickCardH < DeleteCardStartY || y > DeleteCardVisibleBottom)
            continue;
        if (sf::FloatRect(x, y, PickCardW, PickCardH).contains(point))
            return i;
    }
    return -1;
}

// ===== 删除卡牌面板：限制滚动范围 =====
void MapScene::clampDeleteScroll()
{
    const auto nzIndices = getNonZombieIndices();
    const int totalRows = (static_cast<int>(nzIndices.size()) + DeleteCardCols - 1) / DeleteCardCols;
    const float totalH = static_cast<float>(totalRows) * (PickCardH + DeleteCardRowGap) - DeleteCardRowGap;
    const float visibleH = DeleteCardVisibleBottom - DeleteCardStartY;
    const float maxScroll = std::max(0.f, totalH - visibleH);
    deleteCardScrollOffset_ = std::max(0.f, std::min(deleteCardScrollOffset_, maxScroll));
}

// ===== 删除卡牌面板：确认删除 =====
void MapScene::confirmDeleteCard()
{
    if (deleteCardSelected_ < 0 || !scenes_.hasPlayerDeck())
        return;
    const auto nzIndices = getNonZombieIndices();
    if (deleteCardSelected_ >= static_cast<int>(nzIndices.size()))
        return;
    const int deckIndex = nzIndices[static_cast<std::size_t>(deleteCardSelected_)];
    // 重建不含被删卡牌的牌组
    const auto &deck = scenes_.playerDeck();
    std::vector<CardData> newDeck;
    for (int i = 0; i < static_cast<int>(deck.size()); ++i)
    {
        if (i != deckIndex)
        {
            newDeck.push_back(deck[static_cast<std::size_t>(i)]);
        }
    }
    scenes_.setPlayerDeck(std::move(newDeck));
    if (activeRestNode_ >= 0)
    {
        nodes_[static_cast<std::size_t>(activeRestNode_)].completed = true;
        currentNode_ = activeRestNode_;
    }
    closeEventPanel();
}

// ===== 绘制休息区面板 =====
void MapScene::drawRestPanel(sf::RenderTarget &target) const
{
    // 休息场景背景（全屏铺满）
    const sf::Texture *bgTex = assets_.getTexture("rest_background");
    if (bgTex)
    {
        sf::Sprite bg(*bgTex);
        const sf::Vector2u bgSize = bgTex->getSize();
        bg.setScale(LogicalWidth / static_cast<float>(bgSize.x),
                    LogicalHeight / static_cast<float>(bgSize.y));
        target.draw(bg);
    }

    // ===== 绘制三个按钮 =====
    // 生命值+5
    const sf::Texture *lifeTex = assets_.getTexture("rest_life");
    if (lifeTex)
    {
        sf::Sprite btn(*lifeTex);
        btn.setPosition({RestBtnLifeX, RestBtnY});
        btn.setScale(RestBtnLifeW / static_cast<float>(lifeTex->getSize().x),
                     RestBtnH / static_cast<float>(lifeTex->getSize().y));
        if (hoveredRestButton_ == 0)
        {
            btn.setColor(sf::Color(255, 255, 220, 255));
        }
        target.draw(btn);
    }

    // 删除卡牌
    const sf::Texture *deleteTex = assets_.getTexture("rest_delete_btn");
    if (deleteTex)
    {
        sf::Sprite btn(*deleteTex);
        btn.setPosition({RestBtnDeleteX, RestBtnY});
        btn.setScale(RestBtnDeleteW / static_cast<float>(deleteTex->getSize().x),
                     RestBtnH / static_cast<float>(deleteTex->getSize().y));
        if (hoveredRestButton_ == 1)
        {
            btn.setColor(sf::Color(255, 255, 220, 255));
        }
        target.draw(btn);
    }

    // 睡个觉
    const sf::Texture *sleepTex = assets_.getTexture("rest_sleep");
    if (sleepTex)
    {
        sf::Sprite btn(*sleepTex);
        btn.setPosition({RestBtnSleepX, RestBtnSleepY});
        btn.setScale(RestBtnSleepW / static_cast<float>(sleepTex->getSize().x),
                     RestBtnSleepH / static_cast<float>(sleepTex->getSize().y));
        if (hoveredRestButton_ == 2)
        {
            btn.setColor(sf::Color(255, 255, 220, 255));
        }
        target.draw(btn);
    }
}

// ===== 绘制做梦画面（全屏铺满） =====
void MapScene::drawDreamPanel(sf::RenderTarget &target) const
{
    const sf::Texture *dreamTex = assets_.getTexture("dream");
    if (dreamTex)
    {
        sf::Sprite dream(*dreamTex);
        const sf::Vector2u dSize = dreamTex->getSize();
        // 保持原图比例，全屏铺满（cover 模式）
        const float scaleX = LogicalWidth / static_cast<float>(dSize.x);
        const float scaleY = LogicalHeight / static_cast<float>(dSize.y);
        const float scale = std::max(scaleX, scaleY);
        const float imgW = static_cast<float>(dSize.x) * scale;
        const float imgH = static_cast<float>(dSize.y) * scale;
        dream.setPosition({(LogicalWidth - imgW) * 0.5f, (LogicalHeight - imgH) * 0.5f});
        dream.setScale(scale, scale);
        target.draw(dream);
    }
}

// ===== 绘制删除卡牌面板（覆盖在休息区背景上） =====
void MapScene::drawRestDeletePanel(sf::RenderTarget &target) const
{
    // 半透明遮罩
    sf::RectangleShape shade({LogicalWidth, LogicalHeight});
    shade.setFillColor(sf::Color(0, 0, 0, 140));
    target.draw(shade);

    // 卡牌组查看背景
    const sf::Texture *bgTex = assets_.getTexture("delete_bg");
    if (bgTex)
    {
        sf::Sprite bg(*bgTex);
        bg.setPosition({DeleteBgX, DeleteBgY});
        bg.setScale(DeleteBgScale, DeleteBgScale);
        target.draw(bg);
    }

    // 删除话术图片
    const sf::Texture *textTex = assets_.getTexture("delete_text");
    if (textTex)
    {
        sf::Sprite txt(*textTex);
        txt.setPosition({DeleteTextX, DeleteTextY});
        txt.setScale(DeleteTextW / static_cast<float>(textTex->getSize().x),
                     DeleteTextH / static_cast<float>(textTex->getSize().y));
        target.draw(txt);
    }

    // ===== 绘制卡牌网格（带滚动） =====
    if (scenes_.hasPlayerDeck())
    {
        const auto &deck = scenes_.playerDeck();
        const auto nzIndices = getNonZombieIndices();
        const int count = static_cast<int>(nzIndices.size());

        // 用 viewport 裁剪，超出面板的卡牌不会显示到面板外
        const float clipW = DeleteBgW;
        const float clipH = DeleteCardVisibleBottom - DeleteCardStartY;
        const sf::View oldView = target.getView();
        sf::View clipView;
        clipView.setViewport(sf::FloatRect(
            DeleteBgX / LogicalWidth,
            DeleteCardStartY / LogicalHeight,
            clipW / LogicalWidth,
            clipH / LogicalHeight));
        clipView.setCenter({DeleteBgX + clipW * 0.5f, DeleteCardStartY + clipH * 0.5f});
        clipView.setSize({clipW, clipH});
        target.setView(clipView);

        for (int i = 0; i < count; ++i)
        {
            const int col = i % DeleteCardCols;
            const int row = i / DeleteCardCols;
            const float x = DeleteCardStartX + static_cast<float>(col) * (PickCardW + DeleteCardGapX);
            const float y = DeleteCardStartY + static_cast<float>(row) * (PickCardH + DeleteCardRowGap) - deleteCardScrollOffset_;
            // 跳过不可见卡牌（上下各留200余量）
            if (y + PickCardH < DeleteCardStartY - deleteCardScrollOffset_ - 200 ||
                y > DeleteCardVisibleBottom + 200)
                continue;

            const auto &card = deck[static_cast<std::size_t>(nzIndices[static_cast<std::size_t>(i)])];
            const bool hovered = (deleteCardHovered_ == i);
            const bool selected = (deleteCardSelected_ == i);
            drawChoiceCard(target, card, {x, y, PickCardW, PickCardH}, hovered, selected);
        }

        target.setView(oldView);

        // 如果没有非僵尸卡牌，显示提示
        if (count == 0)
        {
            drawLabel(target, "没有可删除的卡牌",
                      {DeleteBgX + DeleteBgW * 0.5f - 80.f, DeleteCardStartY + 50.f},
                      20, sf::Color(240, 200, 150));
        }
    }
    else
    {
        drawLabel(target, "没有可删除的卡牌",
                  {DeleteBgX + DeleteBgW * 0.5f - 80.f, DeleteCardStartY + 50.f},
                  20, sf::Color(240, 200, 150));
    }

    // 确认按钮
    const sf::Texture *confirmTex = assets_.getTexture("delete_confirm");
    if (confirmTex)
    {
        sf::Sprite confirm(*confirmTex);
        confirm.setPosition({ConfirmButtonX, DeleteConfirmY});
        confirm.setScale(ConfirmButtonW / static_cast<float>(confirmTex->getSize().x),
                         ConfirmButtonH / static_cast<float>(confirmTex->getSize().y));
        if (deleteCardSelected_ < 0)
        {
            confirm.setColor(sf::Color(255, 255, 255, 120));
        }
        else if (deleteCardHoverConfirm_)
        {
            confirm.setColor(sf::Color(255, 255, 220, 255));
        }
        target.draw(confirm);
    }

    // ===== 卡牌悬停提示 =====
    if (scenes_.hasPlayerDeck() && deleteCardHovered_ >= 0)
    {
        const auto &deck = scenes_.playerDeck();
        const auto nzIndices = getNonZombieIndices();
        const int count = static_cast<int>(nzIndices.size());
        if (deleteCardHovered_ < count)
        {
            const auto &card = deck[static_cast<std::size_t>(nzIndices[static_cast<std::size_t>(deleteCardHovered_)])];
            const int col = deleteCardHovered_ % DeleteCardCols;
            const int row = deleteCardHovered_ / DeleteCardCols;
            const float cx = DeleteCardStartX + static_cast<float>(col) * (PickCardW + DeleteCardGapX);
            const float cy = DeleteCardStartY + static_cast<float>(row) * (PickCardH + DeleteCardRowGap) - deleteCardScrollOffset_;

            const sf::Font* font = assets_.getFont("default");
            if (font) {
                sf::FloatRect deleteCardBounds(cx, cy, PickCardW, PickCardH);
                CardTooltip::drawCardTooltip(target, *font, card.name, card.description,
                                             deleteCardBounds, LogicalWidth, LogicalHeight);
            }
        }
    }
}

// ===== 卡牌数量统计面板 =====
void MapScene::drawCardStatsPanel(sf::RenderTarget &target) const
{
    // 半透明遮罩
    sf::RectangleShape shade({LogicalWidth, LogicalHeight});
    shade.setFillColor(sf::Color(0, 0, 0, 140));
    target.draw(shade);

    // 卡牌组查看背景（复用删除面板的背景）
    const sf::Texture *bgTex = assets_.getTexture("delete_bg");
    if (bgTex)
    {
        sf::Sprite bg(*bgTex);
        bg.setPosition({DeleteBgX, DeleteBgY});
        bg.setScale(DeleteBgScale, DeleteBgScale);
        target.draw(bg);
    }

    // 标题文字
    drawLabel(target, "卡牌数量统计 - 查看全部卡牌",
              {DeleteBgX + DeleteBgW * 0.5f - 150.f, DeleteTextY + 7.f},
              22, sf::Color::White);

    // 卡牌总数
    const int totalCards = scenes_.hasPlayerDeck()
                               ? static_cast<int>(scenes_.playerDeck().size())
                               : 0;
    drawLabel(target, "当前拥有卡牌: " + std::to_string(totalCards) + " 张",
              {DeleteBgX + 30.f, DeleteTextY + 41.f},
              18, sf::Color(207, 220, 230));

    // ===== 绘制卡牌网格（带滚动） =====
    if (scenes_.hasPlayerDeck())
    {
        const auto &deck = scenes_.playerDeck();
        const int count = static_cast<int>(deck.size());

        // 用 viewport 裁剪
        const float clipW = DeleteBgW;
        const float clipH = DeleteCardVisibleBottom - DeleteCardStartY;
        const sf::View oldView = target.getView();
        sf::View clipView;
        clipView.setViewport(sf::FloatRect(
            DeleteBgX / LogicalWidth,
            DeleteCardStartY / LogicalHeight,
            clipW / LogicalWidth,
            clipH / LogicalHeight));
        clipView.setCenter({DeleteBgX + clipW * 0.5f, DeleteCardStartY + clipH * 0.5f});
        clipView.setSize({clipW, clipH});
        target.setView(clipView);

        for (int i = 0; i < count; ++i)
        {
            const int col = i % DeleteCardCols;
            const int row = i / DeleteCardCols;
            const float x = DeleteCardStartX + static_cast<float>(col) * (PickCardW + DeleteCardGapX);
            const float y = DeleteCardStartY + static_cast<float>(row) * (PickCardH + DeleteCardRowGap) - cardStatsScrollOffset_;
            // 跳过不可见卡牌
            if (y + PickCardH < DeleteCardStartY - cardStatsScrollOffset_ - 200 ||
                y > DeleteCardVisibleBottom + 200)
                continue;

            const auto &card = deck[static_cast<std::size_t>(i)];
            const bool hovered = (cardStatsHovered_ == i);
            drawChoiceCard(target, card, {x, y, PickCardW, PickCardH}, hovered, false);
        }

        target.setView(oldView);

        // ===== 卡牌悬停提示 =====
        if (cardStatsHovered_ >= 0 && cardStatsHovered_ < count)
        {
            const auto &card = deck[static_cast<std::size_t>(cardStatsHovered_)];
            const int col = cardStatsHovered_ % DeleteCardCols;
            const int row = cardStatsHovered_ / DeleteCardCols;
            const float cx = DeleteCardStartX + static_cast<float>(col) * (PickCardW + DeleteCardGapX);
            const float cy = DeleteCardStartY + static_cast<float>(row) * (PickCardH + DeleteCardRowGap) - cardStatsScrollOffset_;

            const sf::Font* font = assets_.getFont("default");
            if (font) {
                sf::FloatRect statsCardBounds(cx, cy, PickCardW, PickCardH);
                CardTooltip::drawCardTooltip(target, *font, card.name, card.description,
                                                     statsCardBounds, LogicalWidth, LogicalHeight);
            }
        }

        if (count == 0)
        {
            drawLabel(target, "暂无卡牌",
                      {DeleteBgX + DeleteBgW * 0.5f - 40.f, DeleteCardStartY + 50.f},
                      20, sf::Color(240, 200, 150));
        }
    }
    else
    {
        drawLabel(target, "暂无卡牌",
                  {DeleteBgX + DeleteBgW * 0.5f - 40.f, DeleteCardStartY + 50.f},
                  20, sf::Color(240, 200, 150));
    }

    // 提示文字
    drawLabel(target, "按 Esc 关闭",
              {DeleteBgX + DeleteBgW * 0.5f - 50.f, DeleteBgY + DeleteBgH + 15.f},
              16, sf::Color(180, 170, 150));
}

int MapScene::cardStatsAt(sf::Vector2f point) const
{
    if (!scenes_.hasPlayerDeck())
        return -1;
    const auto &deck = scenes_.playerDeck();
    const int count = static_cast<int>(deck.size());

    for (int i = 0; i < count; ++i)
    {
        const int col = i % DeleteCardCols;
        const int row = i / DeleteCardCols;
        const float x = DeleteCardStartX + static_cast<float>(col) * (PickCardW + DeleteCardGapX);
        const float y = DeleteCardStartY + static_cast<float>(row) * (PickCardH + DeleteCardRowGap) - cardStatsScrollOffset_;
        sf::FloatRect bounds(x, y, PickCardW, PickCardH);
        if (bounds.contains(point))
            return i;
    }
    return -1;
}

void MapScene::clampCardStatsScroll()
{
    if (!scenes_.hasPlayerDeck())
        return;
    const int count = static_cast<int>(scenes_.playerDeck().size());
    const int rows = (count + DeleteCardCols - 1) / DeleteCardCols;
    const float totalHeight = static_cast<float>(rows) * (PickCardH + DeleteCardRowGap) - DeleteCardRowGap;
    const float visibleHeight = DeleteCardVisibleBottom - DeleteCardStartY;
    const float maxScroll = std::max(0.f, totalHeight - visibleHeight + 20.f);
    if (cardStatsScrollOffset_ < 0.f)
        cardStatsScrollOffset_ = 0.f;
    if (cardStatsScrollOffset_ > maxScroll)
        cardStatsScrollOffset_ = maxScroll;
}

void MapScene::drawLabel(sf::RenderTarget &target, const std::string &text,
                         sf::Vector2f position, unsigned size, sf::Color color) const
{
    const sf::Font *font = assets_.getFont("default");
    if (!font)
    {
        return;
    }

    sf::String content = sf::String::fromUtf8(text.begin(), text.end());
    sf::Text label(content, *font, size);
    label.setPosition(position);
    label.setFillColor(color);
    target.draw(label);
}
