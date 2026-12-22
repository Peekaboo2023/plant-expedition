#include "BattleScene.h"

#include "CardTooltip.h"
#include "MapScene.h"
#include "VictoryScene.h"
#include "GameOverScene.h"
#include "BattleRewardScene.h"

#include <algorithm>
#include <array>
#include <random>
#include <string>
#include <utility>
#include <iostream>
#include <fstream>

namespace {
constexpr float LogicalWidth = 1280.f;
constexpr float LogicalHeight = 720.f;
constexpr int Rows = 3;
constexpr int Cols = 5;
constexpr int BaseSunPerTurn = 2;
constexpr int CardsPerTurn = 5;
constexpr float CellWidth = 222.f;
constexpr float CellHeight = 150.f;
constexpr float GridX = 158.f;
constexpr float GridY = 108.f;
constexpr int PlayerColumns = 2;
constexpr float BoardWidth = CellWidth * Cols;
constexpr float BoardHeight = CellHeight * Rows;
constexpr float HandScale = 1.1f;
constexpr float CardW = 132.f * HandScale;   // 145.2
constexpr float CardH = 74.f * HandScale;    // 81.4
constexpr float CardGap = 30.f * HandScale;  // 33.0

} // namespace

// ===== 幽灵附身：判断僵尸是否在正式战场（0-based: col 0-3，排除 col 4 预备列）=====
static bool isInBattleField(int col) {
    return col >= 0 && col <= 3;
}

constexpr float HandY = 593.f;  // 上移 10px
constexpr int MaxHandSize = 5;
constexpr float HandCardsW = CardW * MaxHandSize + CardGap * (MaxHandSize - 1.f);
constexpr float HandX = (LogicalWidth - HandCardsW) * 0.5f;
constexpr float BoardPlantCardW = 178.f;
constexpr float BoardPlantCardH = 99.f;

const sf::FloatRect EndTurnButtonBounds(1054.f, 622.f, 164.f, 48.f);

// 按钮常量
constexpr float ButtonH = 54.f;
constexpr float EndTurnBtnX = 893.f;
constexpr float EndTurnBtnY = 23.f;
constexpr float ExitBtnX = 1076.f;
constexpr float ExitBtnY = 23.f;

// 抽牌堆/弃牌堆图标高度
constexpr float PileIconH = 84.f;
constexpr float DrawPileX = 20.f;
constexpr float DrawPileY = 595.f;
constexpr float DiscardPileRightX = 1245.f;
constexpr float DiscardPileY = 595.f;

// 牌堆查看面板（参考MapScene卡牌数量统计面板：4列，260x144横版卡牌）
constexpr float PilePanelW = 1150.f;
constexpr float PilePanelH = 620.f;
constexpr float PilePanelX = (1280.f - PilePanelW) / 2.f;
constexpr float PilePanelY = (720.f - PilePanelH) / 2.f;
constexpr float PilePanelPadding = 20.f;
constexpr float PileCardW = 260.f;
constexpr float PileCardH = 144.f;
constexpr float PileCardGapX = 15.f;
constexpr float PileCardGapY = 15.f;
constexpr int PileCardCols = 4;

sf::FloatRect cellBounds(int row, int col) {
    return {GridX + static_cast<float>(col) * CellWidth,
            GridY + static_cast<float>(row) * CellHeight, CellWidth, CellHeight};
}

int plantCardHealth(const std::string& id) {
    if (id == "pea_shooter") {
        return 10;
    }
    if (id == "sunflower") {
        return 15;
    }
    if (id == "wall_nut") {
        return 30;
    }
    if (id == "potato_mine" || id == "cherry_bomb" || id == "gold_bloom" ||
        id == "ice_shroom") {
        return 1;
    }
    if (id == "melon_pult") {
        return 16;
    }
    if (id == "heavenly_peach") {
        return 15;
    }
    if (id == "revenge") {
        return 15;
    }
    return 0;
}

std::vector<CardData> createStarterDeck() {
    return {
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"sunflower", "向日葵", CardTooltip::getCardDescription("sunflower"), CardKind::Plant, 1, false},
        {"sunflower", "向日葵", CardTooltip::getCardDescription("sunflower"), CardKind::Plant, 1, false},
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
    };
}

// ===== 修改：构造函数增加GameState引用和战斗类型 =====
BattleScene::BattleScene(AssetManager& assets, SceneManager& scenes, GameState& gameState, BattleType battleType)
    : assets_(assets),
      scenes_(scenes),
      gameState_(gameState),
      hoveredCell_(-1, -1),
      selectedCell_(-1, -1),
      mousePosition_(0.f, 0.f),
      hoverEndTurn_(false),
      draggingCard_(false),
      selectedCard_(-1),
      draggedCard_(-1),
      pendingRootSource_(-1, -1),
      pendingFreeMove_(-1, -1),
      pendingMagicChange_(-1, -1),
      turn_(1),
      // ===== 修改：从全局状态读取阳光和生命值 =====
      sun_(gameState_.sun),
      life_(gameState_.life),
      spawnedZombies_(0),
      defeatedZombies_(0),
      escapedZombies_(0),
      resolvedZombieCount_(0),
      spawnedEliteZombieCount_(0),
      spawnedNormalZombieCount_(0),
      bossSpawned_(false),
      spawnedBossOtherZombieCount_(0),
      spawnCursor_(0),
      // ===== 新增：战斗类型和总僵尸数量 =====
      battleType_(battleType),
      battleWon_(false),
      victoryTimer_(0.f),
      gameOverTimer_(0.f),
      // ===== 新增：僵尸生成时机相关 =====
      turnsSinceLastSpawn_(0),
      spawnInterval_(1),
      zombiesToSpawn_(0),
      nextSpawnRow_(0),
      message_("战斗开始：牌组已洗牌并抽5张。") {
    // ===== 调试：输出战斗类型到文件 =====
    std::ofstream debugLog("battle_debug.txt", std::ios::app);
    debugLog << "[BattleScene] 战斗类型: ";
    if (battleType_ == BattleType::Normal) debugLog << "普通";
    else if (battleType_ == BattleType::Hard) debugLog << "困难";
    else if (battleType_ == BattleType::Boss) debugLog << "Boss";
    debugLog << std::endl;
    debugLog.close();
    // ===== 新增：根据战斗类型设置总僵尸数量 =====
    switch (battleType_) {
    case BattleType::Normal:
        totalZombies_ = 10;  // 普通敌人：10个僵尸（普通、豌豆、幽灵）
        break;
    case BattleType::Hard:
        totalZombies_ = 10;  // 困难敌人：4个精英 + 6个普通 = 10个
        break;
    case BattleType::Boss:
        totalZombies_ = 11; // Boss：1个Boss + 10个其他
        break;
    }
    // ===== 坏事件A：额外精英僵尸加入总数，流程中逐步生成 =====
    extraEliteZombiesToSpawn_ = gameState_.extraZombiesNextBattle;
    totalZombies_ += extraEliteZombiesToSpawn_;
    gameState_.extraZombiesNextBattle = 0;
    // ===== 困难节点精英僵尸数（随机分散在流程中） =====
    hardEliteToSpawn_ = (battleType_ == BattleType::Hard) ? 4 : 0;

    // ===== 预生成僵尸生成序列（确保精英僵尸真正随机分散） =====
    buildSpawnSequence();

    // ===== 调试日志：关卡初始化 =====
    std::cout << "[LEVEL_INIT]"
              << " nodeType=" << static_cast<int>(battleType_)
              << " totalZombieCount=" << totalZombies_
              << (battleType_ == BattleType::Hard ? " (elite=4 normal=6)" : "")
              << (battleType_ == BattleType::Boss ? " (boss=1 other=10)" : "")
              << std::endl;

    assets_.loadTexture("battle_board", "assets/battle_board.jpg");
    assets_.loadTexture("brain_hp", "assets/ui/brain_hp.png");
    assets_.loadTexture("sunshine_total", "assets/ui/sunshine_total.png");
    // ===== 新增：加载护盾图标 =====
    assets_.loadTexture("shield_plant", "assets/ui/shield_plant.png");
    assets_.loadTexture("shield_zombie", "assets/ui/shield_zombie.png");
    // ===== 加载爆炸特效贴图 =====
    explosionTexture_.loadFromFile("assets/animation/PotatoMine/explosion_frame0.png");
    // ===== 加载土豆雷未成熟素材 =====
    potatoMineReadyTexture_.loadFromFile("assets/animation/PotatoMine/ready.png");
    // ===== 加载樱桃炸弹爆炸动画帧（Boom/1~11.png）=====
    boomFrames_.resize(11);
    for (int i = 0; i < 11; ++i) {
        boomFrames_[static_cast<std::size_t>(i)].loadFromFile(
            "assets/animation/Boom/" + std::to_string(i + 1) + ".png");
    }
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
    // ===== 牌堆查看面板背景 =====
    assets_.loadTexture("delete_bg", "assets/rest/delete_bg.png");
    assets_.loadTexture("zombie_card_normal", "assets/cards/zombies/normal_zombie.png");
    assets_.loadTexture("zombie_card_pea", "assets/cards/zombies/pea_zombie.png");
    assets_.loadTexture("zombie_card_ghost", "assets/cards/zombies/ghost_zombie.png");
    assets_.loadTexture("zombie_card_pole_vault", "assets/cards/zombies/pole_vault_zombie.png");
    assets_.loadTexture("zombie_card_bucket", "assets/cards/zombies/bucket_zombie.png");
    assets_.loadTexture("zombie_card_boss", "assets/cards/zombies/boss_zombie.png");
    // ===== 新增：预览列僵尸素材（number文件夹，图片本身已带数字）=====
    assets_.loadTexture("zombie_card_normal_number", "assets/cards/zombies/number/normal_zombie.png");
    assets_.loadTexture("zombie_card_pea_number", "assets/cards/zombies/number/pea_zombie.png");
    assets_.loadTexture("zombie_card_ghost_number", "assets/cards/zombies/number/ghost_zombie.png");
    assets_.loadTexture("zombie_card_pole_vault_number", "assets/cards/zombies/number/pole_vault_zombie.png");
    assets_.loadTexture("zombie_card_bucket_number", "assets/cards/zombies/number/bucket_zombie.png");
    assets_.loadTexture("zombie_card_boss_number", "assets/cards/zombies/number/boss_zombie.png");
    assets_.loadTexture("board_plant_pea_shooter", "assets/cards/plants/board/pea_shooter.png");
    assets_.loadTexture("board_plant_sunflower", "assets/cards/plants/board/sunflower.png");
    assets_.loadTexture("board_plant_wall_nut", "assets/cards/plants/board/wall_nut.png");
    assets_.loadTexture("board_plant_potato_mine", "assets/cards/plants/board/potato_mine.png");
    assets_.loadTexture("board_plant_cherry_bomb", "assets/cards/plants/board/cherry_bomb.png");
    assets_.loadTexture("board_plant_melon_pult", "assets/cards/plants/board/melon_pult.png");
    assets_.loadTexture("board_plant_gold_bloom", "assets/cards/plants/board/gold_bloom.png");
    assets_.loadTexture("board_plant_ice_shroom", "assets/cards/plants/board/ice_shroom.png");
    assets_.loadTexture("board_plant_heavenly_peach", "assets/cards/plants/board/heavenly_peach.png");
    assets_.loadTexture("board_plant_revenge", "assets/cards/plants/board/revenger.png");
    assets_.loadTexture("board_zombie_normal", "assets/cards/zombies/board/normal.png");
    assets_.loadTexture("board_zombie_pea", "assets/cards/zombies/board/pea.png");
    assets_.loadTexture("board_zombie_ghost", "assets/cards/zombies/board/ghost.png");
    assets_.loadTexture("board_zombie_pole_vault", "assets/cards/zombies/board/pole_vault.png");
    assets_.loadTexture("board_zombie_bucket", "assets/cards/zombies/board/bucket.png");
    assets_.loadTexture("board_zombie_boss", "assets/cards/zombies/board/boss.png");
    // ===== 冻结僵尸纹理（coding文件夹，用于冻结状态下的僵尸卡牌显示）=====
    assets_.loadTexture("frozen_zombie_normal", "assets/cards/zombies/coding/normal_zombie.png");
    assets_.loadTexture("frozen_zombie_pea", "assets/cards/zombies/coding/pea_zombie.png");
    assets_.loadTexture("frozen_zombie_ghost", "assets/cards/zombies/coding/ghost_zombie.png");
    assets_.loadTexture("frozen_zombie_pole_vault", "assets/cards/zombies/coding/pole_vault_zombie.png");
    assets_.loadTexture("frozen_zombie_bucket", "assets/cards/zombies/coding/bucket_zombie.png");
    assets_.loadTexture("frozen_zombie_boss", "assets/cards/zombies/coding/boss_zombie.png");
    // ===== 幽灵飘浮动画素材 =====
    assets_.loadTexture("ghost_float_sprite", "assets/animation/zoombie/ghost_zoombie.png");
    assets_.loadFont("stat_number", "assets/fonts/dianzixuansongzhen.ttf");
    // ===== 新增：战斗场景UI素材 =====
    assets_.loadTexture("draw_pile", "assets/ui/get_card.png");
    assets_.loadTexture("discard_pile", "assets/ui/lose_card.png");
    assets_.loadTexture("end_turn_btn", "assets/ui/end_this.png");
    assets_.loadTexture("exit_btn", "assets/ui/return_map.png");
    assets_.loadTexture("card_bg", "assets/ui/card_bg.png");
    plants_.resize(Rows * Cols);
    zombies_.resize(Rows * Cols);
    previewZombies_.resize(Rows);
    initializeDeck();

    // ===== 初始僵尸生成：最多3个，全部放在第4列(col=3)，每行一个 =====
    const int initialCount = std::min(3, totalZombies_);
    for (int i = 0; i < initialCount; ++i) {
        const ZombieType type = nextZombieType();
        const int row = i % Rows;
        const int col = 3;  // 第4列（0-based: col=3）
        const int index = row * Cols + col;
        // 如果该位置已被占用（极端情况），跳过
        if (!zombies_[static_cast<std::size_t>(index)].occupied) {
            zombies_[static_cast<std::size_t>(index)] = createZombie(type);
            ++spawnedZombies_;
            // 更新分类型计数
            if (type == ZombieType::Boss) bossSpawned_ = true;
            else if (isEliteZombieType(type)) ++spawnedEliteZombieCount_;
            else if (isNormalZombieType(type)) ++spawnedNormalZombieCount_;
            if (bossSpawned_ && !isEliteZombieType(type) && type != ZombieType::Boss)
                ++spawnedBossOtherZombieCount_;
        }
        ++spawnCursor_;
    }

    // ===== 初始化第一只预告僵尸：直接放入第5列(col=4)作为真实实体 =====
    if (spawnedZombies_ < totalZombies_) {
        // 选择僵尸最少的行（包含第5列预告列）
        int minZombieRow = 0;
        int minCount = Cols;
        for (int r = 0; r < Rows; ++r) {
            int rowCount = 0;
            for (int c = PlayerColumns; c < Cols; ++c) {
                if (zombies_[static_cast<std::size_t>(r * Cols + c)].occupied) ++rowCount;
            }
            if (rowCount < minCount) {
                minCount = rowCount;
                minZombieRow = r;
            }
        }
        // 将预告僵尸直接放入zombies_[col=4]，作为真实实体（下一回合自动左移）
        const int previewIdx = minZombieRow * Cols + (Cols - 1);
        const ZombieType nextType = nextZombieType();
        zombies_[static_cast<std::size_t>(previewIdx)] = createZombie(nextType);
        ++spawnedZombies_;
        // 更新分类型计数
        if (nextType == ZombieType::Boss) bossSpawned_ = true;
        else if (isEliteZombieType(nextType)) ++spawnedEliteZombieCount_;
        else if (isNormalZombieType(nextType)) ++spawnedNormalZombieCount_;
        if (bossSpawned_ && !isEliteZombieType(nextType) && nextType != ZombieType::Boss)
            ++spawnedBossOtherZombieCount_;
        ++spawnCursor_;

        // ===== 调试日志：初始预告僵尸生成到第5列 =====
        const auto& initPreview = zombies_[static_cast<std::size_t>(previewIdx)];
        std::cout << "[SPAWN_PREVIEW] id=" << initPreview.id
                  << " type=" << zombieTypeName(initPreview.type)
                  << " row=" << minZombieRow
                  << " col=" << (Cols - 1)
                  << std::endl;

        // 如果还有更多僵尸，缓存下一只到nextSpawnUnit_
        if (spawnedZombies_ < totalZombies_) {
            nextSpawnRow_ = minZombieRow;
            nextSpawnUnit_ = createZombie(nextZombieType());
        }
    }

    // ===== 阳光动画帧从AssetManager获取（已预加载，无IO开销） =====
    assets_.loadSunAnimFrames("assets/animation/sunshine/");
    sunAnimTextures_ = &assets_.sunAnimFrames();

    // ===== 初始预告显示（现在是no-op，预览僵尸已由drawUnits渲染）=====
    updateSpawnPreview();

}

void BattleScene::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    // ===== 音爆动画期间屏蔽所有交互（退出按钮和 ESC 除外）=====
    if (turnPhase_ == TurnPhase::AnimatingSonicBoom) {
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left) {
            sf::Vector2f pos = window.mapPixelToCoords(
                {event.mouseButton.x, event.mouseButton.y});
            if (isExitButton(pos)) {
                gameState_.life = life_;
                scenes_.change(std::make_unique<MapScene>(assets_, scenes_, gameState_));
            }
        }
        return;
    }

    // ===== 攻击卡抖动动画期间屏蔽交互 =====
    if (attackShakeActive_) {
        return;
    }

    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
        // 牌堆面板打开时不处理ESC
        if (pileViewType_ != PileViewType::None) return;
        // 如果生命值已归零，跳转到游戏结束场景
        if (life_ <= 0) {
            scenes_.change(std::make_unique<GameOverScene>(assets_, scenes_, gameState_));
            return;
        }
        // ===== 修改：返回地图前将当前生命值和阳光写回全局状态 =====
        gameState_.life = life_;
        gameState_.sun = sun_;
        scenes_.change(std::make_unique<MapScene>(assets_, scenes_, gameState_));
        return;
    }

    if (event.type == sf::Event::MouseMoved) {
        mousePosition_ = window.mapPixelToCoords({event.mouseMove.x, event.mouseMove.y});

        // ===== 牌堆面板打开时屏蔽下层交互 =====
        if (pileViewType_ != PileViewType::None) {
            // 只检测面板内卡牌悬停，不更新战斗地图的hover状态
            pileViewHoveredCard_ = -1;
            const auto& cards = (pileViewType_ == PileViewType::DrawPile) ?
                deck_.drawPile() : deck_.discardPile();
            const int count = static_cast<int>(cards.size());
            const float totalCardAreaW = PileCardCols * PileCardW + (PileCardCols - 1) * PileCardGapX;
            const float cardStartX = PilePanelX + (PilePanelW - totalCardAreaW) / 2.f;
            const float contentAreaY = PilePanelY + PilePanelPadding + 20.f;
            const float cardStepX = PileCardW + PileCardGapX;
            const float cardStepY = PileCardH + PileCardGapY;
            for (int i = 0; i < count; ++i) {
                const int col = i % PileCardCols;
                const int row = i / PileCardCols;
                const float cx = cardStartX + static_cast<float>(col) * cardStepX;
                const float cy = contentAreaY + static_cast<float>(row) * cardStepY - pileViewScrollOffset_;
                if (sf::FloatRect(cx, cy, PileCardW, PileCardH).contains(mousePosition_)) {
                    pileViewHoveredCard_ = i;
                    break;
                }
            }
            return; // 面板打开时屏蔽所有其他鼠标移动处理
        }

        hoveredCell_ = cellAt(mousePosition_);
        hoverEndTurn_ = isEndTurnButton(mousePosition_);
        hoverExit_ = isExitButton(mousePosition_);
        hoveredCard_ = cardAt(mousePosition_);
    }

    if (event.type == sf::Event::MouseButtonPressed &&
        event.mouseButton.button == sf::Mouse::Left) {
        mousePosition_ = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});

        // ===== 牌堆面板打开时的处理 =====
        if (pileViewType_ != PileViewType::None) {
            // 点击面板外部或面板内部空白 → 关闭面板
            // 面板内部卡牌上的点击暂时也关闭（暂无卡牌交互需求）
            pileViewType_ = PileViewType::None;
            pileViewScrollOffset_ = 0.f;
            pileViewHoveredCard_ = -1;
            return; // 面板打开时屏蔽其他交互
        }

        if (isBattleLost()) {
            clearTurnSelectionState();
            message_ = "战斗失败：生命已归零，即将跳转到游戏结束界面。";
            return;
        }

        const int cardIndex = cardAt(mousePosition_);
        if (cardIndex >= 0) {
            pendingRootSource_ = sf::Vector2i(-1, -1);
            selectedCard_ = cardIndex;
            draggedCard_ = cardIndex;
            draggingCard_ = true;
            message_ = "已选择卡牌：" + hand_[static_cast<std::size_t>(cardIndex)].name;
            return;
        }

        const sf::Vector2i cell = cellAt(mousePosition_);
        if (cell.x >= 0) {
            selectedCell_ = cell;

            // ===== 自由移动模式：已选中 mobileRoots 植物，点击目标格移动 =====
            if (pendingFreeMove_.x >= 0) {
                const int fromIndex = cellIndex(pendingFreeMove_);
                const int toIndex = cellIndex(cell);
                if (isPlayerCell(cell) && !plants_[static_cast<std::size_t>(toIndex)].occupied &&
                    !zombies_[static_cast<std::size_t>(toIndex)].occupied) {
                    const std::string plantName = plants_[static_cast<std::size_t>(fromIndex)].name;
                    if (movePlantUnit(fromIndex, toIndex)) {
                        plants_[static_cast<std::size_t>(toIndex)].mobileRoots = true;
                        message_ = plantName + "移动到新位置（活动根须）。";
                    }
                } else {
                    // 点击了另一个带mobileRoots的植物，切换选中
                    if (isPlayerCell(cell) && plants_[static_cast<std::size_t>(toIndex)].occupied &&
                        plants_[static_cast<std::size_t>(toIndex)].mobileRoots) {
                        pendingFreeMove_ = cell;
                        message_ = "已选中" + plants_[static_cast<std::size_t>(toIndex)].name +
                                   "，请点击目标格移动。";
                        return;
                    }
                    message_ = "目标格无效，请选择我方空格。";
                }
                pendingFreeMove_ = sf::Vector2i(-1, -1);
                return;
            }

            // ===== 点击带 mobileRoots 的植物，进入自由移动模式 =====
            if (isPlayerCell(cell) && selectedCard_ < 0) {
                const int index = cellIndex(cell);
                if (plants_[static_cast<std::size_t>(index)].occupied &&
                    plants_[static_cast<std::size_t>(index)].mobileRoots) {
                    pendingFreeMove_ = cell;
                    message_ = "已选中" + plants_[static_cast<std::size_t>(index)].name +
                               "（活动根须），请点击目标格移动。";
                    return;
                }
            }

            if (selectedCard_ >= 0) {
                playCardOnCell(selectedCard_, cell);
            }
            return;
        }

        if (isExitButton(mousePosition_)) {
            // 退出战斗返回地图
            gameState_.life = life_;
            scenes_.change(std::make_unique<MapScene>(assets_, scenes_, gameState_));
            return;
        }

        // ===== 点击抽牌堆/弃牌堆图标 =====
        if (isDrawPileIcon(mousePosition_)) {
            pileViewType_ = PileViewType::DrawPile;
            pileViewScrollOffset_ = 0.f;
            pileViewHoveredCard_ = -1;
            return;
        }
        if (isDiscardPileIcon(mousePosition_)) {
            pileViewType_ = PileViewType::DiscardPile;
            pileViewScrollOffset_ = 0.f;
            pileViewHoveredCard_ = -1;
            return;
        }

        if (isEndTurnButton(mousePosition_) && turnPhase_ == TurnPhase::Idle) {
            advanceTurn();
        }
    }

    if (event.type == sf::Event::MouseButtonReleased &&
        event.mouseButton.button == sf::Mouse::Left) {
        mousePosition_ = window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        if (draggingCard_ && draggedCard_ >= 0) {
            const sf::Vector2i cell = cellAt(mousePosition_);
            if (cell.x >= 0) {
                playCardOnCell(draggedCard_, cell);
            } else if (draggedCard_ < static_cast<int>(hand_.size())) {
                selectedCard_ = draggedCard_;
                message_ = "已选择卡牌：" + hand_[static_cast<std::size_t>(draggedCard_)].name +
                           "。请点击目标格。";
            }
        }

        draggingCard_ = false;
        draggedCard_ = -1;
    }

    // ===== 牌堆面板滚轮滚动 =====
    if (event.type == sf::Event::MouseWheelScrolled && pileViewType_ != PileViewType::None) {
        handlePileViewScroll(event.mouseWheelScroll.delta);
    }
}

void BattleScene::update(sf::Time delta) {
    // ===== 始终更新伤害浮字（任何阶段都会随时间衰减消失） =====
    for (auto& dn : damageNumbers_) {
        dn.elapsed += delta.asSeconds();
    }
    damageNumbers_.erase(
        std::remove_if(damageNumbers_.begin(), damageNumbers_.end(),
                       [](const DamageNumber& d) { return d.elapsed >= d.duration; }),
        damageNumbers_.end());

    // ===== 始终更新治疗浮字（绿色 +6）=====
    for (auto& hn : healNumbers_) {
        hn.elapsed += delta.asSeconds();
    }
    healNumbers_.erase(
        std::remove_if(healNumbers_.begin(), healNumbers_.end(),
                       [](const HealNumber& h) { return h.elapsed >= h.duration; }),
        healNumbers_.end());

    // ===== 始终更新飞溅特效（任何阶段都会随时间衰减消失） =====
    for (auto& se : splashEffects_) {
        se.elapsed += delta.asSeconds();
    }
    splashEffects_.erase(
        std::remove_if(splashEffects_.begin(), splashEffects_.end(),
                       [](const SplashEffect& s) { return s.elapsed >= s.duration; }),
        splashEffects_.end());

    // ===== 更新所有消散动画（手牌 + 植物 + 僵尸，所有阶段均执行） =====
    {
        constexpr float dissolveDuration = 0.5f;
        // 手牌消散
        for (auto& card : hand_) {
            if (card.dissolving) {
                card.dissolveAlpha -= delta.asSeconds() / dissolveDuration;
                if (card.dissolveAlpha < 0.0f) card.dissolveAlpha = 0.0f;
            }
        }
        hand_.erase(
            std::remove_if(hand_.begin(), hand_.end(),
                           [](const HandCard& c) { return c.dissolving && c.dissolveAlpha <= 0.0f; }),
            hand_.end());
        // 植物消散
        for (auto& plant : plants_) {
            if (plant.dissolving) {
                plant.dissolveAlpha -= delta.asSeconds() / dissolveDuration;
                if (plant.dissolveAlpha <= 0.0f) {
                    plant = PlantUnit{}; // 动画结束，彻底清除
                }
            }
        }
        // 僵尸消散
        for (auto& zombie : zombies_) {
            if (zombie.dissolving) {
                zombie.dissolveAlpha -= delta.asSeconds() / dissolveDuration;
                if (zombie.dissolveAlpha <= 0.0f) {
                    zombie = ZombieUnit{}; // 动画结束，彻底清除
                }
            }
        }
    }

    // ===== 阳光动画阶段：只更新动画，不处理其他逻辑 =====
    if (turnPhase_ == TurnPhase::AnimatingSunflowers || turnPhase_ == TurnPhase::AnimatingCard) {
        updateSunAnimation(delta.asSeconds());
        return;
    }

    // ===== 战斗动画阶段：更新碰撞冲刺动画 =====
    if (turnPhase_ == TurnPhase::AnimatingBattle) {
        updateBattleAnimations(delta.asSeconds());
        updateExplosionAnimation(delta.asSeconds());
        updateCherryBombExplosion(delta.asSeconds());
        return;
    }

    // ===== 音爆动画阶段：播放音爆摇晃和伤害数字动画 =====
    if (turnPhase_ == TurnPhase::AnimatingSonicBoom) {
        updateSonicBoomAnimation(delta.asSeconds());
        return;
    }

    // ===== 攻击卡抖动动画更新 =====
    if (attackShakeActive_) {
        updateAttackShakeAnimation(delta.asSeconds());
    }

    // ===== 幽灵飘浮动画更新 =====
    if (ghostFloatActive_) {
        updateGhostFloatAnimation(delta.asSeconds());
    }

    // ===== 更新爆炸动画 =====
    updateExplosionAnimation(delta.asSeconds());
    updateCherryBombExplosion(delta.asSeconds());

    // ===== 战斗胜利后根据战斗类型跳转到不同场景 =====
    if (battleWon_) {
        victoryTimer_ += delta.asSeconds();
        if (victoryTimer_ >= 2.f) { // 2秒后自动跳转
            gameState_.life = life_; // 保存生命值
            gameState_.sun = sun_;   // 保存阳光值
            // ===== 真正打赢后才标记节点完成并推进当前位置 =====
            if (gameState_.combatNode >= 0) {
                gameState_.nodeCompleted[static_cast<std::size_t>(gameState_.combatNode)] = true;
                gameState_.currentNode = gameState_.combatNode;
                gameState_.combatNode = -1;
            }
            // Boss战胜利 -> 通关场景
            if (battleType_ == BattleType::Boss) {
                scenes_.change(std::make_unique<VictoryScene>(assets_, scenes_, gameState_));
            } else {
                // 普通/困难战斗胜利 -> 卡牌奖励界面
                BattleRewardScene::BattleType rewardType =
                    (battleType_ == BattleType::Hard)
                        ? BattleRewardScene::BattleType::Hard
                        : BattleRewardScene::BattleType::Normal;
                scenes_.change(std::make_unique<BattleRewardScene>(assets_, scenes_, gameState_, rewardType));
            }
        }
        return; // 胜利后不再检查失败条件
    }

    // ===== 生命归零或标记了待切换时，延迟后安全跳转到游戏结束场景 =====
    if (life_ <= 0 || pendingGameOver_) {
        pendingGameOver_ = true; // 确保标记设置
        gameOverTimer_ += delta.asSeconds();
        if (gameOverTimer_ >= 0.3f) { // 0.3秒延迟，让玩家看到生命归零
            scenes_.change(std::make_unique<GameOverScene>(assets_, scenes_, gameState_));
        }
    } else {
        // 生命值大于0时重置计时器
        gameOverTimer_ = 0.f;
    }
}

void BattleScene::render(sf::RenderTarget& target) const {
    drawBackground(target);
    drawHud(target);
    drawGrid(target);
    drawUnits(target);
    drawSpawnPreview(target);
    drawSplashEffects(target);       // 西瓜投手飞溅特效
    drawBattleAnimations(target);   // 碰撞冲刺动画（卡牌位移覆盖层）
    drawDamageNumbers(target);      // 伤害浮字
    drawHealNumbers(target);        // 治疗浮字（绿色 +6）
    drawGhostFloatAnimation(target); // 幽灵飘浮动画（死亡后飘向被附身僵尸）
    drawHand(target);
    drawSunAnimations(target); // 阳光产出动画（在 UI 之上绘制）
    drawExplosionAnimations(target); // 爆炸动画
    drawCherryBombExplosions(target); // 樱桃炸弹爆炸动画
    drawHoverTip(target);
    drawDragPreview(target);

    // ===== 牌堆查看面板（最顶层） =====
    if (pileViewType_ != PileViewType::None) {
        drawPileViewPanel(target);
    }
}

sf::Vector2i BattleScene::cellAt(sf::Vector2f point) const {
    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < Cols; ++col) {
            if (cellBounds(row, col).contains(point)) {
                return {col, row};
            }
        }
    }

    return {-1, -1};
}

int BattleScene::cardAt(sf::Vector2f point) const {
    for (int i = static_cast<int>(hand_.size()) - 1; i >= 0; --i) {
        if (hand_[static_cast<std::size_t>(i)].dissolving) continue; // 消散中不可交互
        if (cardBounds(i).contains(point)) {
            return i;
        }
    }

    return -1;
}

sf::FloatRect BattleScene::cardBounds(int index) const {
    const float x = HandX + static_cast<float>(index) * (CardW + CardGap);
    return {x, HandY, CardW, CardH};
}

bool BattleScene::isEndTurnButton(sf::Vector2f point) const {
    const sf::Texture* tex = assets_.getTexture("end_turn_btn");
    if (!tex) return false;
    const float w = ButtonH * tex->getSize().x / tex->getSize().y;
    return sf::FloatRect(EndTurnBtnX, EndTurnBtnY, w, ButtonH).contains(point);
}

bool BattleScene::isExitButton(sf::Vector2f point) const {
    const sf::Texture* tex = assets_.getTexture("exit_btn");
    if (!tex) return false;
    const float w = ButtonH * tex->getSize().x / tex->getSize().y;
    return sf::FloatRect(ExitBtnX, ExitBtnY, w, ButtonH).contains(point);
}

bool BattleScene::playCardOnCell(int cardIndex, sf::Vector2i cell) {
    if (isBattleLost()) {
        clearTurnSelectionState();
        message_ = "战斗失败：生命已归零，即将跳转到游戏结束界面。";
        return false;
    }

    if (cardIndex < 0 || cardIndex >= static_cast<int>(hand_.size())) {
        selectedCard_ = -1;
        return false;
    }

    const HandCard card = hand_[static_cast<std::size_t>(cardIndex)];
    selectedCell_ = cell;

    if (sun_ < card.cost) {
        message_ = "阳光不足，无法使用「" + card.name + "。";
        return false;
    }

    if (!canTargetCell(card, cell)) {
        if (card.kind == CardKind::Plant) {
            message_ = "植物卡只能放在空的我方格子。";
        } else if (card.id == "attack") {
            message_ = "攻击卡需要选择有僵尸的格子。";
        } else {
            message_ = "这张技能牌的目标不合法。";
        }
        return false;
    }

    if (card.id == "cherry_bomb") {
        startCherryBombExplosion(cell.y, cell.x);  // 播放爆炸动画
        const int hits = damageZombiesInArea(cell.y, cell.x, 25);
        sun_ -= card.cost;
        message_ = "「樱桃炸弹」爆炸，命中 " + std::to_string(hits) + " 个僵尸。";
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "gold_bloom") {
        sun_ -= card.cost;  // 先扣费（cost 为 0，实际不扣）
        // 从屏幕中央开始播放 3 个阳光动画
        startCardSunAnimation(
            sf::Vector2f(LogicalWidth * 0.5f, LogicalHeight * 0.5f),
            3, 3, cardIndex,
            "「黄金蓓蕾」立刻获得 3 点阳光。"
        );
        return true;
    }

    if (card.id == "sun_shovel") {
        PlantUnit& plant = plants_[static_cast<std::size_t>(cellIndex(cell))];
        const std::string plantName = plant.name;
        // 阳光铲移除植物：非消耗型植物进弃牌堆
        if (!plant.consumable && !plant.sourceCard.id.empty()) {
            deck_.discardCard(plant.sourceCard);
        }
        // 计算植物格子中心位置
        const int idx = cellIndex(cell);
        const int row = idx / Cols;
        const int col = idx % Cols;
        const sf::Vector2f plantCenter(
            GridX + static_cast<float>(col) * CellWidth + CellWidth * 0.5f,
            GridY + static_cast<float>(row) * CellHeight + CellHeight * 0.5f);
        plant.dissolving = true;
        plant.dissolveAlpha = 1.0f;
        plant.occupied = false;
        // ===== 复仇菇：阳光铲杀死植物也算友方死亡 =====
        ++pendingFriendlyDeaths_;
        processRevengeBuffs();
        sun_ -= card.cost;  // 扣除卡牌费用，动画结束后+3
        // 从植物位置播放 3 个阳光动画
        startCardSunAnimation(
            plantCenter, 3, 3, cardIndex,
            "「阳光铲」移除" + plantName + "，获得 3 点阳光。"
        );
        return true;
    }

    if (card.id == "group_up") {
        const int sourceIndex = cellIndex(cell);
        const PlantUnit& source = plants_[static_cast<std::size_t>(sourceIndex)];
        const int sharedArmor = source.armor / 2;
        const int affected = grantArmorToOtherPlants(sourceIndex, sharedArmor);
        sun_ -= card.cost;
        message_ = "「抱团」让 " + std::to_string(affected) + " 个植物获得 " +
                   std::to_string(sharedArmor) + " 点护甲。";
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "sonic_boom") {
        sun_ -= card.cost;
        message_ = "「音爆」对全体僵尸造成 4 点伤害。";
        startSonicBoomAnimation(cardIndex);
        return true;
    }

    if (card.id == "overload") {
        PlantUnit& plant = plants_[static_cast<std::size_t>(cellIndex(cell))];
        plant.armor *= 2;
        sun_ -= card.cost;
        message_ = "「过载」使" + plant.name + "护甲翻倍为 " +
                   std::to_string(plant.armor) + "。";
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "blood_debt") {
        const int index = cellIndex(cell);
        PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
        const std::string plantName = plant.name;
        const int damage = std::max(1, plant.health / 2);
        // 血债血偿献祭植物：非消耗型植物进弃牌堆
        if (!plant.consumable && !plant.sourceCard.id.empty()) {
            deck_.discardCard(plant.sourceCard);
        }
        plant.dissolving = true;
        plant.dissolveAlpha = 1.0f;
        plant.occupied = false;
        const int hits = damageAllZombies(damage, true);
        // ===== 复仇菇：献祭植物也算友方死亡 =====
        ++pendingFriendlyDeaths_;
        processRevengeBuffs();
        sun_ -= card.cost;
        message_ = "「血债血偿」献祭" + plantName + "，对 " + std::to_string(hits) +
                   " 个僵尸造成 " + std::to_string(damage) + " 点伤害。";
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "mobile_roots") {
        if (pendingRootSource_.x < 0) {
            pendingRootSource_ = cell;
            selectedCard_ = cardIndex;
            message_ = "「活动根须」已选择植物，请点击一个空格子移动。";
            return true;
        }

        const int fromIndex = cellIndex(pendingRootSource_);
        const int toIndex = cellIndex(cell);
        if (!plants_[static_cast<std::size_t>(fromIndex)].occupied) {
            pendingRootSource_ = sf::Vector2i(-1, -1);
            message_ = "原植物已不存在，请重新选择「活动根须」目标。";
            return false;
        }

        const std::string plantName = plants_[static_cast<std::size_t>(fromIndex)].name;
        if (!movePlantUnit(fromIndex, toIndex)) {
            message_ = "「活动根须」移动失败，请选择空格子。";
            return false;
        }
        // ===== 标记该植物获得全局自由移动能力 =====
        plants_[static_cast<std::size_t>(toIndex)].mobileRoots = true;
        pendingRootSource_ = sf::Vector2i(-1, -1);
        sun_ -= card.cost;
        message_ = "「活动根须」移动了" + plantName + "，此后可自由移动。";
        removeCard(cardIndex);
        return true;
    }

    if (card.kind == CardKind::Plant) {
        PlantUnit& plant = plants_[static_cast<std::size_t>(cellIndex(cell))];
        plant = createPlant(card);
        sun_ -= card.cost;
        message_ = "种下「" + card.name + "」，生命 " + std::to_string(plant.health) +
                   "，攻击 " + std::to_string(plant.attack) + "。";
        if (card.id == "ice_shroom") {
            pendingFreezeRow_ = cell.y;  // 延迟冻结：回合结束结算时执行
            message_ = "「寒冰菇」已种植，回合结束时将冻结本行僵尸。";
        }
        if (card.id == "revenge") {
            std::cout << "[REVENGE_DEPLOY] row=" << cell.y
                      << " col=" << cell.x
                      << " hp=" << plant.health
                      << " attack=" << plant.attack
                      << std::endl;
        }
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "defend") {
        PlantUnit& plant = plants_[static_cast<std::size_t>(cellIndex(cell))];
        plant.armor += 4;
        sun_ -= card.cost;
        message_ = "「防御」使" + plant.name + "获得 4 点护甲。";
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "sun_gain") {
        sun_ += 2;
        message_ = "「阳光冲刺」获得 2 点阳光。";
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "magic_change") {
        if (pendingMagicChange_.x < 0) {
            // 第一次选择：选中第一个僵尸
            const int index = cellIndex(cell);
            if (!zombies_[static_cast<std::size_t>(index)].occupied) {
                message_ = "请选择一个僵尸。";
                return false;
            }
            pendingMagicChange_ = cell;
            selectedCard_ = cardIndex;
            message_ = "「魔术把戏」已选择第一个僵尸，请选择第二个僵尸交换位置。";
            return true;
        }

        // 第二次选择：选中第二个僵尸，执行交换
        const int firstIndex = cellIndex(pendingMagicChange_);
        const int secondIndex = cellIndex(cell);

        if (!zombies_[static_cast<std::size_t>(secondIndex)].occupied) {
            message_ = "请选择第二个僵尸。";
            return false;
        }

        // 交换两个僵尸的位置
        ZombieUnit temp = zombies_[static_cast<std::size_t>(firstIndex)];
        zombies_[static_cast<std::size_t>(firstIndex)] = zombies_[static_cast<std::size_t>(secondIndex)];
        zombies_[static_cast<std::size_t>(secondIndex)] = temp;

        sun_ -= card.cost;
        message_ = "「魔术把戏」交换了两个僵尸的位置。";
        pendingMagicChange_ = sf::Vector2i(-1, -1);
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "sunshine_producer") {
        const int index = cellIndex(cell);
        PlantUnit& plant = plants_[static_cast<std::size_t>(index)];

        // 不允许对向日葵使用
        if (plant.cardId == "sunflower") {
            message_ = "「光合改造」不能对向日葵使用。";
            return false;
        }

        // 标记植物获得生产者能力
        plant.sunProducer = true;
        sun_ -= card.cost;
        message_ = "「光合改造」使" + plant.name + "获得生产者能力，每回合生成一个阳光。";
        removeCard(cardIndex);
        return true;
    }

    if (card.id == "forward") {
        const int index = cellIndex(cell);
        PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
        const int nextCol = cell.x + 1;
        const int nextIndex = cell.y * Cols + nextCol;

        // 先给植物加 9 层护盾（叠加到当前护盾上）
        plant.armor += 9;

        // 前方有僵尸：不移动，仅加护盾
        if (zombies_[static_cast<std::size_t>(nextIndex)].occupied) {
            sun_ -= card.cost;
            message_ = "「前进」使" + plant.name + "获得 9 层护盾，前方有敌人，保持原位。";
            removeCard(cardIndex);
            return true;
        }

        // 前方为空：移动到前方一格
        plants_[static_cast<std::size_t>(nextIndex)] = plant;
        plants_[static_cast<std::size_t>(index)] = PlantUnit{};
        sun_ -= card.cost;
        message_ = "「前进」使" + plants_[static_cast<std::size_t>(nextIndex)].name + "前进一格并获得 9 层护盾。";
        removeCard(cardIndex);
        return true;
    }

    const int targetIndex = cellIndex(cell);
    const std::string zombieName = zombies_[static_cast<std::size_t>(targetIndex)].name;
    sun_ -= card.cost;
    message_ = "「攻击」对" + zombieName + "造成 2 点伤害。";
    // 启动攻击抖动动画（动画结束后结算伤害和移除卡牌）
    startAttackShakeAnimation(targetIndex, cardIndex);
    return true;
}

bool BattleScene::canTargetCell(const HandCard& card, sf::Vector2i cell) const {
    if (cell.x < 0 || cell.x >= Cols || cell.y < 0 || cell.y >= Rows) {
        return false;
    }

    const int index = cellIndex(cell);
    if (card.id == "cherry_bomb") {
        return true;
    }

    if (card.kind == CardKind::Plant) {
        return isPlayerCell(cell) && !plants_[static_cast<std::size_t>(index)].occupied &&
               !zombies_[static_cast<std::size_t>(index)].occupied;
    }

    if (card.id == "attack") {
        return zombies_[static_cast<std::size_t>(index)].occupied && !isPreviewCell(cell);
    }

    if (card.id == "defend") {
        // 允许选中任何有我方植物的格子（包括被置换到非种植区域的植物）
        return plants_[static_cast<std::size_t>(index)].occupied;
    }

    if (card.id == "sun_shovel" || card.id == "group_up" || card.id == "overload" ||
        card.id == "blood_debt") {
        // 允许选中任何有我方植物的格子（包括被置换到非种植区域的植物）
        return plants_[static_cast<std::size_t>(index)].occupied;
    }

    if (card.id == "sonic_boom") {
        return countZombies() > 0;
    }

    if (card.id == "mobile_roots") {
        if (pendingRootSource_.x >= 0) {
            // 移动目标：任意空的我方或敌方格子（不含预览列）
            return cell.x >= 0 && cell.x < Cols - 1 && cell.y >= 0 && cell.y < Rows &&
                   !plants_[static_cast<std::size_t>(index)].occupied &&
                   !zombies_[static_cast<std::size_t>(index)].occupied;
        }
        // 选择源植物：任意有我方植物的格子
        return plants_[static_cast<std::size_t>(index)].occupied;
    }

    if (card.id == "sun_gain") {
        return true;
    }

    if (card.id == "magic_change") {
        if (pendingMagicChange_.x >= 0) {
            // 第二次选择：选择第二个僵尸
            return zombies_[static_cast<std::size_t>(index)].occupied;
        }
        // 第一次选择：选择第一个僵尸
        return zombies_[static_cast<std::size_t>(index)].occupied;
    }

    if (card.id == "sunshine_producer") {
        // 允许选中任何有我方植物的格子（不包括向日葵）
        return plants_[static_cast<std::size_t>(index)].occupied &&
               plants_[static_cast<std::size_t>(index)].cardId != "sunflower";
    }

    if (card.id == "forward") {
        // 必须是有植物的格子
        if (!plants_[static_cast<std::size_t>(index)].occupied) {
            return false;
        }
        // 前方格子（col+1）必须在合法范围内（不能进入预览列 col=Cols-1）
        const int nextCol = cell.x + 1;
        if (nextCol >= Cols - 1) {
            return false;  // 越界或进入预览列
        }
        // 前方格子有友方植物 → 不能使用
        const int nextIndex = cell.y * Cols + nextCol;
        if (plants_[static_cast<std::size_t>(nextIndex)].occupied) {
            return false;
        }
        // 前方空格或前方有敌方僵尸 → 可以使用
        return true;
    }

    return false;
}

bool BattleScene::isPlayerCell(sf::Vector2i cell) const {
    return cell.x >= 0 && cell.x < PlayerColumns && cell.y >= 0 && cell.y < Rows;
}

bool BattleScene::isEnemyCell(sf::Vector2i cell) const {
    // 第5列(col=4)现在也包含真实僵尸实体（预告僵尸），但玩家不能在此放植物
    return cell.x >= PlayerColumns && cell.x < Cols && cell.y >= 0 && cell.y < Rows;
}

bool BattleScene::isPreviewCell(sf::Vector2i cell) const {
    return cell.x == Cols - 1 && cell.y >= 0 && cell.y < Rows;
}

int BattleScene::cellIndex(sf::Vector2i cell) const {
    return cell.y * Cols + cell.x;
}

void BattleScene::removeCard(int cardIndex) {
    auto& card = hand_[static_cast<std::size_t>(cardIndex)];
    moveCardToDeckPile(card);
    // 直接从手牌中删除，不播放渐隐动画
    hand_.erase(hand_.begin() + cardIndex);
    selectedCard_ = -1;
    draggedCard_ = -1;
    draggingCard_ = false;
    pendingRootSource_ = sf::Vector2i(-1, -1);
}

BattleScene::HandCard BattleScene::createHandCard(const CardData& card) const {
    HandCard handCard;
    handCard.id = card.id;
    handCard.name = card.name;
    handCard.description = card.description;
    handCard.kind = card.kind;
    handCard.cost = card.cost;
    handCard.health = plantCardHealth(card.id);
    handCard.exhaust = card.exhaust;

    if (card.id == "pea_shooter") {
        handCard.shortName = "豌豆";
        handCard.color = sf::Color(74, 125, 80);
    } else if (card.id == "sunflower") {
        handCard.shortName = "阳光";
        handCard.color = sf::Color(107, 144, 70);
    } else if (card.id == "wall_nut") {
        handCard.shortName = "坚果";
        handCard.color = sf::Color(142, 104, 66);
    } else if (card.id == "potato_mine") {
        handCard.shortName = "土豆";
        handCard.color = sf::Color(124, 94, 57);
    } else if (card.id == "cherry_bomb") {
        handCard.shortName = "樱桃";
        handCard.color = sf::Color(168, 65, 62);
    } else if (card.id == "melon_pult") {
        handCard.shortName = "西瓜";
        handCard.color = sf::Color(88, 148, 82);
    } else if (card.id == "gold_bloom") {
        handCard.shortName = "蓓蕾";
        handCard.color = sf::Color(205, 168, 64);
    } else if (card.id == "ice_shroom") {
        handCard.shortName = "寒冰";
        handCard.color = sf::Color(86, 162, 190);
    } else if (card.id == "attack") {
        handCard.shortName = "攻击";
        handCard.color = sf::Color(100, 102, 152);
    } else if (card.id == "defend") {
        handCard.shortName = "防御";
        handCard.color = sf::Color(80, 118, 154);
    } else if (card.id == "sun_gain") {
        handCard.shortName = "阳光";
        handCard.color = sf::Color(154, 128, 62);
    } else if (card.id == "sun_shovel") {
        handCard.shortName = "铲子";
        handCard.color = sf::Color(168, 122, 62);
    } else if (card.id == "group_up") {
        handCard.shortName = "抱团";
        handCard.color = sf::Color(82, 116, 158);
    } else if (card.id == "sonic_boom") {
        handCard.shortName = "音爆";
        handCard.color = sf::Color(117, 94, 168);
    } else if (card.id == "overload") {
        handCard.shortName = "过载";
        handCard.color = sf::Color(151, 86, 126);
    } else if (card.id == "blood_debt") {
        handCard.shortName = "血债";
        handCard.color = sf::Color(152, 68, 72);
    } else if (card.id == "mobile_roots") {
        handCard.shortName = "根须";
        handCard.color = sf::Color(83, 135, 104);
    } else if (card.id == "magic_change") {
        handCard.shortName = "魔法";
        handCard.color = sf::Color(138, 98, 160);
    } else if (card.id == "sunshine_producer") {
        handCard.shortName = "光合";
        handCard.color = sf::Color(190, 155, 50);
    } else if (card.id == "forward") {
        handCard.shortName = "前进";
        handCard.color = sf::Color(68, 140, 160);
    } else if (card.id == "heavenly_peach") {
        handCard.shortName = "仙桃";
        handCard.color = sf::Color(210, 100, 130);
    } else if (card.id == "revenge") {
        handCard.shortName = "复仇";
        handCard.color = sf::Color(140, 70, 80);
    } else {
        handCard.shortName = card.name;
        handCard.color = card.kind == CardKind::Plant ? sf::Color(84, 125, 82)
                                                       : sf::Color(91, 96, 145);
    }

    return handCard;
}

CardData BattleScene::createCardData(const HandCard& card) const {
    return {card.id, card.name, card.description, card.kind, card.cost, card.exhaust};
}

BattleScene::PlantUnit BattleScene::createPlant(const HandCard& card) const {
    PlantUnit plant;
    plant.occupied = true;
    plant.cardId = card.id;
    plant.name = card.name;
    plant.shortName = card.shortName;
    plant.color = card.color;
    plant.sourceCard = createCardData(card);  // 保存卡牌数据供死亡时使用

    if (card.id == "pea_shooter") {
        plant.type = PlantType::PeaShooter;
        plant.maxHealth = 10;
        plant.health = 10;
        plant.attack = 3;
    } else if (card.id == "sunflower") {
        plant.type = PlantType::Sunflower;
        plant.maxHealth = 15;
        plant.health = 15;
        plant.attack = 0;
    } else if (card.id == "wall_nut") {
        plant.type = PlantType::WallNut;
        plant.maxHealth = 30;
        plant.health = 30;
        plant.attack = 0;
    } else if (card.id == "potato_mine") {
        plant.type = PlantType::PotatoMine;
        plant.maxHealth = 1;
        plant.health = 1;
        plant.attack = 20;
        plant.consumable = true;  // 消耗型：死亡后不进弃牌堆
        plant.mature = false;     // 刚种下未成熟，需要1回合生长
    } else if (card.id == "cherry_bomb") {
        plant.type = PlantType::CherryBomb;
        plant.maxHealth = 1;
        plant.health = 1;
        plant.attack = 25;
        plant.consumable = true;  // 消耗型
    } else if (card.id == "melon_pult") {
        plant.type = PlantType::MelonPult;
        plant.maxHealth = 16;
        plant.health = 16;
        plant.attack = 3;
    } else if (card.id == "gold_bloom") {
        plant.type = PlantType::GoldBloom;
        plant.maxHealth = 1;
        plant.health = 1;
        plant.attack = 0;
        plant.consumable = true;  // 消耗型
    } else if (card.id == "ice_shroom") {
        plant.type = PlantType::IceShroom;
        plant.maxHealth = 1;
        plant.health = 1;
        plant.attack = 0;
        plant.consumable = true;  // 消耗型
    } else if (card.id == "heavenly_peach") {
        plant.type = PlantType::HeavenlyPeach;
        plant.maxHealth = 15;
        plant.health = 15;
        plant.attack = 0;
        plant.consumable = true;  // 使用后消耗（不进弃牌堆）
        plant.healer = true;      // 每回合触发治疗
    } else if (card.id == "revenge") {
        plant.type = PlantType::RevengeMushroom;
        plant.maxHealth = 15;
        plant.health = 15;
        plant.attack = 4;
        plant.consumable = true;  // 使用后消耗（不进弃牌堆）
    }

    return plant;
}

BattleScene::ZombieUnit BattleScene::createZombie(ZombieType type) {
    ZombieUnit zombie;
    zombie.occupied = true;
    zombie.type = type;

    if (type == ZombieType::Normal) {
        zombie.name = "普通僵尸";
        zombie.shortName = "普通";
        zombie.description = "最远攻击距离2。";
        zombie.maxHealth = 10;
        zombie.health = 10;
        zombie.attack = 3;
        zombie.range = 3;
        zombie.move = 1;
        zombie.color = sf::Color(132, 144, 105);
        zombie.frostVulnerable = false;
    } else if (type == ZombieType::Pea) {
        zombie.name = "豌豆僵尸";
        zombie.shortName = "豌豆";
        zombie.description = "最远攻击距离5。";
        zombie.maxHealth = 1;
        zombie.health = 1;
        zombie.attack = 12;
        zombie.range = 5;
        zombie.move = 1;
        zombie.color = sf::Color(136, 168, 118);
        zombie.frostVulnerable = false;
    } else if (type == ZombieType::Ghost) {
        zombie.name = "幽灵僵尸";
        zombie.shortName = "幽灵";
        zombie.description = "最远攻击距离2。死亡后随机使一个在场僵尸增加一次攻击次数，只限一回合。";
        zombie.maxHealth = 8;
        zombie.health = 8;
        zombie.attack = 3;
        zombie.range = 3;
        zombie.move = 1;
        zombie.color = sf::Color(142, 150, 170, 220);
        zombie.frostVulnerable = false;
    } else if (type == ZombieType::PoleVault) {
        zombie.name = "撑杆僵尸";
        zombie.shortName = "撑杆";
        zombie.description = "最远攻击距离2。每回合移动2格，如果移动时被单位阻挡，则与该单位进行交换，浪费一格移动。";
        zombie.maxHealth = 6;
        zombie.health = 6;
        zombie.attack = 5;
        zombie.range = 2;
        zombie.move = 2;
        zombie.color = sf::Color(156, 132, 86);
        zombie.frostVulnerable = false;
    } else if (type == ZombieType::Bucket) {
        zombie.name = "铁桶僵尸";
        zombie.shortName = "铁桶";
        zombie.description = "最远攻击距离2。";
        zombie.maxHealth = 10;
        zombie.health = 10;
        zombie.armor = 25;
        zombie.attack = 5;
        zombie.range = 3;
        zombie.move = 1;
        zombie.color = sf::Color(126, 132, 132);
        zombie.frostVulnerable = false;
    } else if (type == ZombieType::Boss) {
        zombie.name = "简笔僵尸";
        zombie.shortName = "Boss";
        zombie.description = "受击后换行移动并置换植物。每3回合攻击力+5。";
        zombie.maxHealth = 66;
        zombie.health = 66;
        zombie.attack = 5;
        zombie.range = 3;
        zombie.move = 1;
        zombie.color = sf::Color(116, 94, 132);
        zombie.frostVulnerable = false;
    }

    zombie.id = nextZombieId_++;
    return zombie;
}

void BattleScene::initializeDeck() {
    std::vector<CardData> deck;
    if (scenes_.hasPlayerDeck()) {
        deck = scenes_.playerDeck();
    } else {
        deck = createStarterDeck();
    }
    deck_.setMasterDeck(std::move(deck));
    deck_.startBattle();
    drawOpeningHand();
}

void BattleScene::drawOpeningHand() {
    hand_.clear();
    const std::vector<CardData> drawnCards = deck_.drawFirstHand(5, 3, 5);
    for (const auto& card : drawnCards) {
        hand_.push_back(createHandCard(card));
    }
}

int BattleScene::drawNewHand() {
    const std::vector<CardData> drawnCards = deck_.draw(CardsPerTurn);
    hand_.reserve(hand_.size() + drawnCards.size());
    for (const auto& card : drawnCards) {
        hand_.push_back(createHandCard(card));
    }
    return static_cast<int>(drawnCards.size());
}

int BattleScene::discardRemainingHand() {
    std::vector<CardData> discardedCards;
    discardedCards.reserve(hand_.size());
    for (const auto& card : hand_) {
        // 魔术把戏：如果未使用，返回抽牌堆而不是弃牌堆
        if (card.id == "magic_change") {
            deck_.returnToDrawPile(createCardData(card));
        } else {
            discardedCards.push_back(createCardData(card));
        }
    }

    const int discardedCount = static_cast<int>(discardedCards.size());
    deck_.discardHand(discardedCards);
    hand_.clear();
    return discardedCount;
}

void BattleScene::moveCardToDeckPile(const HandCard& card) {
    if (card.kind == CardKind::Plant) {
        // 消耗型植物（土豆雷、樱桃炸弹、黄金蓓蕾、寒冰菇）：使用后直接消耗，不进抽/弃牌堆
        // 普通植物（豌豆射手、向日葵、坚果墙、西瓜投手）：种植后暂不进牌堆，死亡时由 damagePlantAt 放入弃牌堆
        const std::string& id = card.id;
        if (id == "potato_mine" || id == "cherry_bomb" || id == "gold_bloom" || id == "ice_shroom" ||
            id == "heavenly_peach" || id == "revenge") {
            deck_.exhaustCard(createCardData(card));
        }
        // 其他植物：什么都不做，等死亡触发
        return;
    }
    if (card.exhaust) {
        deck_.exhaustCard(createCardData(card));
    } else {
        deck_.discardCard(createCardData(card));
    }
}

void BattleScene::buildSpawnSequence() {
    // ===== 预生成整个僵尸生成序列，确保精英僵尸随机分散 =====
    // 普通池：普通、豌豆、幽灵
    static const ZombieType normalPool[] = {ZombieType::Normal, ZombieType::Pea, ZombieType::Ghost};
    // 精英池：撑杆、铁桶
    static const ZombieType elitePool[] = {ZombieType::PoleVault, ZombieType::Bucket};

    spawnSequence_.clear();
    spawnSequence_.reserve(static_cast<std::size_t>(totalZombies_));

    switch (battleType_) {
    case BattleType::Normal:
        // 全部从普通池随机
        for (int i = 0; i < totalZombies_; ++i) {
            std::uniform_int_distribution<int> dist(0, 2);
            spawnSequence_.push_back(normalPool[dist(rng_)]);
        }
        break;

    case BattleType::Hard:
        {
            // 困难节点：4个精英 + 6个普通 = 10个（加上坏事件额外精英）
            // 先生成所有僵尸类型列表，然后打乱
            std::vector<ZombieType> pool;
            // 4个精英僵尸（从精英池随机选）
            for (int i = 0; i < 4; ++i) {
                std::uniform_int_distribution<int> eliteDist(0, 1);
                pool.push_back(elitePool[eliteDist(rng_)]);
            }
            // 额外精英僵尸（坏事件A）
            for (int i = 0; i < extraEliteZombiesToSpawn_; ++i) {
                std::uniform_int_distribution<int> eliteDist(0, 1);
                pool.push_back(elitePool[eliteDist(rng_)]);
            }
            // 普通僵尸填满剩余位置
            const int normalCount = totalZombies_ - static_cast<int>(pool.size());
            for (int i = 0; i < normalCount; ++i) {
                std::uniform_int_distribution<int> dist(0, 2);
                pool.push_back(normalPool[dist(rng_)]);
            }
            // Fisher-Yates 洗牌，确保随机分散
            for (int i = static_cast<int>(pool.size()) - 1; i > 0; --i) {
                std::uniform_int_distribution<int> shuffleDist(0, i);
                std::swap(pool[static_cast<std::size_t>(i)],
                          pool[static_cast<std::size_t>(shuffleDist(rng_))]);
            }
            spawnSequence_ = std::move(pool);
            // 不再需要动态概率判断
            hardEliteToSpawn_ = 0;
        }
        break;

    case BattleType::Boss:
        {
            // Boss节点：只预生成Boss第1只，剩余10只在spawnNextZombie中实时按概率生成
            spawnSequence_.push_back(ZombieType::Boss);
            // 后续10只不在预生成序列中，spawnNextZombie会根据概率实时决定类型
        }
        break;
    }
}

BattleScene::ZombieType BattleScene::nextZombieType() const {
    // ===== 优先从预生成序列中取（困难节点和普通节点） =====
    if (spawnCursor_ < static_cast<int>(spawnSequence_.size())) {
        return spawnSequence_[static_cast<std::size_t>(spawnCursor_)];
    }

    // 兜底：如果序列用完了（不应发生），随机生成普通僵尸
    static const ZombieType normalPool[] = {ZombieType::Normal, ZombieType::Pea, ZombieType::Ghost};
    std::uniform_int_distribution<int> dist(0, 2);
    return normalPool[dist(rng_)];
}

BattleScene::ZombieType BattleScene::zombieTypeAtCursor(int cursor) const {
    // ===== 优先从预生成序列中取（与 nextZombieType 保持一致） =====
    if (cursor < static_cast<int>(spawnSequence_.size())) {
        return spawnSequence_[static_cast<std::size_t>(cursor)];
    }
    // 兜底
    return ZombieType::Normal;
}

BattleScene::SpawnResult BattleScene::spawnZombie(ZombieType type, int preferredRow) {
    SpawnResult result;
    result.type = type;
    result.preferredRow = preferredRow;

    for (int offset = 0; offset < Rows; ++offset) {
        const int row = (preferredRow + offset) % Rows;
        for (int col = Cols - 2; col >= PlayerColumns; --col) {
            const int index = row * Cols + col;
            if (!zombies_[static_cast<std::size_t>(index)].occupied) {
                zombies_[static_cast<std::size_t>(index)] = createZombie(type);
                // 赋予暂存的幽灵僵尸连击效果
                if (pendingGhostComboBuffCount_ > 0) {
                    zombies_[static_cast<std::size_t>(index)].extraAttacks += 1;
                    --pendingGhostComboBuffCount_;
                }
                ++spawnedZombies_;
                result.row = row;
                result.col = col;
                result.spawned = true;
                return result;
            }
        }
    }

    result.blocked = true;
    return result;
}

BattleScene::SpawnResult BattleScene::spawnNextZombie() {
    // 所有僵尸已生成完毕 → 清空缓存，不再预览
    if (spawnedZombies_ >= totalZombies_) {
        nextSpawnUnit_ = ZombieUnit{};  // 清空，updateSpawnPreview 会看到 !occupied 而不显示预览
        SpawnResult result;
        result.spawned = false;
        result.blocked = true;
        std::cout << "[ZOMBIE_SPAWN_STOP]"
                  << " spawnedZombieCount=" << spawnedZombies_
                  << " totalZombieCount=" << totalZombies_
                  << std::endl;
        return result;
    }

    // ===== 僵尸生成时机逻辑（1-2回合生成一次，1-3只） =====
    ++turnsSinceLastSpawn_;

    // 还没到生成时间
    if (turnsSinceLastSpawn_ < spawnInterval_) {
        SpawnResult result;
        result.spawned = false;
        result.blocked = false;
        return result;
    }

    // 到达生成时间：确定本轮批次数量（只在批次开始时决定）
    if (zombiesToSpawn_ == 0) {
        std::uniform_int_distribution<int> dist(1, 3);
        zombiesToSpawn_ = dist(rng_);
        zombiesToSpawn_ = std::min(zombiesToSpawn_, totalZombies_ - spawnedZombies_);
    }

    // ── 生成一只：直接把缓存的 nextSpawnUnit_ 搬到战场格子 ──
    // 规则：预告列的行号（nextSpawnRow_）即为该僵尸的固定行号，进场时不得偏移。
    //       若该行所有列均已占用，本次生成失败，nextSpawnUnit_ 保留至下回合重试。
    // 安全保护：如果缓存为空（不应发生），立即生成一个
    if (!nextSpawnUnit_.occupied) {
        ZombieType fallbackType;
        if (battleType_ == BattleType::Boss) {
            if (!bossSpawned_) {
                fallbackType = ZombieType::Boss;
            } else {
                fallbackType = nextZombieType(); // 兜底
            }
        } else {
            fallbackType = nextZombieType();
        }
        nextSpawnUnit_ = createZombie(fallbackType);
        // 选择僵尸最少的行（包含第5列预告列）
        int minZombieRow = 0;
        int minCount = Cols;
        for (int r = 0; r < Rows; ++r) {
            int rowCount = 0;
            for (int c = PlayerColumns; c < Cols; ++c) {
                if (zombies_[static_cast<std::size_t>(r * Cols + c)].occupied) ++rowCount;
            }
            if (rowCount < minCount) {
                minCount = rowCount;
                minZombieRow = r;
            }
        }
        nextSpawnRow_ = minZombieRow;
    }

    SpawnResult result;
    result.type = nextSpawnUnit_.type;
    result.preferredRow = nextSpawnRow_;

    const int row = nextSpawnRow_;

    // ── 核心修改：预告僵尸直接放入第5列(col=4)，作为真实僵尸实体 ──
    // 下一回合通过正常的移动逻辑从col=4前进到col=3，绝不销毁重建
    const int spawnCol = Cols - 1;  // 第5列（预告列）
    const int spawnIdx = row * Cols + spawnCol;

    if (zombies_[static_cast<std::size_t>(spawnIdx)].occupied) {
        // 预告列已被占用（上一只预告僵尸还没移动），保留nextSpawnUnit_下回合重试
        result.blocked = true;
        return result;
    }

    zombies_[static_cast<std::size_t>(spawnIdx)] = nextSpawnUnit_;
    ++spawnedZombies_;
    // ===== 更新分类型计数 =====
    {
        const ZombieType placedType = nextSpawnUnit_.type;
        if (placedType == ZombieType::Boss) {
            bossSpawned_ = true;
        } else if (isEliteZombieType(placedType)) {
            ++spawnedEliteZombieCount_;
        } else if (isNormalZombieType(placedType)) {
            ++spawnedNormalZombieCount_;
        }
        if (bossSpawned_ && placedType != ZombieType::Boss) {
            ++spawnedBossOtherZombieCount_;
        }
        // ===== 调试日志：僵尸生成成功 =====
        std::cout << "[ZOMBIE_SPAWN_SUCCESS]"
                  << " zombieId=" << nextSpawnUnit_.id
                  << " type=" << zombieTypeName(placedType)
                  << " spawnedZombieCount=" << spawnedZombies_
                  << "/" << totalZombies_
                  << " (elite=" << spawnedEliteZombieCount_
                  << " normal=" << spawnedNormalZombieCount_
                  << " bossOther=" << spawnedBossOtherZombieCount_
                  << " bossSpawned=" << (bossSpawned_ ? 1 : 0) << ")"
                  << std::endl;
    }
    result.row = row;
    result.col = spawnCol;
    result.spawned = true;

    // ===== 调试日志：新僵尸生成到第5列预告区 =====
    std::cout << "[SPAWN_PREVIEW] id=" << nextSpawnUnit_.id
              << " type=" << zombieTypeName(nextSpawnUnit_.type)
              << " row=" << row
              << " col=" << spawnCol
              << std::endl;

    ++spawnCursor_;
    --zombiesToSpawn_;

    // ── 为下一只僵尸预先准备行号和实体 ──
    if (spawnedZombies_ < totalZombies_) {
        // 还有僵尸要生成：缓存下一只
        // 优先选择僵尸最少的行，避免僵尸集中在同一行（包含第5列）
        int minZombieRow = 0;
        int minCount = Cols; // 最大值
        for (int r = 0; r < Rows; ++r) {
            int rowCount = 0;
            for (int c = PlayerColumns; c < Cols; ++c) {
                if (zombies_[static_cast<std::size_t>(r * Cols + c)].occupied) ++rowCount;
            }
            if (rowCount < minCount) {
                minCount = rowCount;
                minZombieRow = r;
            }
        }
        // 如果多行僵尸数相同，随机选一个
        std::vector<int> bestRows;
        for (int r = 0; r < Rows; ++r) {
            int rowCount = 0;
            for (int c = PlayerColumns; c < Cols; ++c) {
                if (zombies_[static_cast<std::size_t>(r * Cols + c)].occupied) ++rowCount;
            }
            if (rowCount == minCount) bestRows.push_back(r);
        }
        std::uniform_int_distribution<int> bestDist(0, static_cast<int>(bestRows.size()) - 1);
        nextSpawnRow_ = bestRows[static_cast<std::size_t>(bestDist(rng_))];

        // ===== 根据节点类型选择下一只僵尸的类型 =====
        ZombieType nextType;
        if (battleType_ == BattleType::Boss) {
            if (!bossSpawned_) {
                // 先生成 Boss
                nextType = ZombieType::Boss;
            } else if (spawnedBossOtherZombieCount_ < 10) {
                // Boss已生成，其他僵尸按60%/40%概率实时决定类型
                std::uniform_real_distribution<float> probDist(0.0f, 1.0f);
                const float r = probDist(rng_);
                static const ZombieType normalPool[] = {ZombieType::Normal, ZombieType::Pea, ZombieType::Ghost};
                static const ZombieType elitePool[] = {ZombieType::PoleVault, ZombieType::Bucket};
                if (r < 0.6f) {
                    std::uniform_int_distribution<int> normalDist(0, 2);
                    nextType = normalPool[normalDist(rng_)];
                } else {
                    std::uniform_int_distribution<int> eliteDist(0, 1);
                    nextType = elitePool[eliteDist(rng_)];
                }
                std::cout << "[BOSS_OTHER_ZOMBIE_RANDOM]"
                          << " randomValue=" << r
                          << " selectedType=" << zombieTypeName(nextType)
                          << " spawnedBossOtherZombieCount=" << spawnedBossOtherZombieCount_
                          << "/10"
                          << std::endl;
            } else {
                nextType = nextZombieType(); // 兜底
            }
        } else {
            // Normal/Hard：使用预生成序列
            nextType = nextZombieType();
        }
        nextSpawnUnit_ = createZombie(nextType);
    } else {
        // 所有僵尸已生成完毕：清空缓存，预览消失
        nextSpawnUnit_ = ZombieUnit{};
    }

    // 本批次生成完毕：重置间隔
    if (zombiesToSpawn_ <= 0) {
        turnsSinceLastSpawn_ = 0;
        zombiesToSpawn_ = 0;
        std::uniform_int_distribution<int> dist2(1, 2);
        spawnInterval_ = dist2(rng_);
    }

    return result;
}

void BattleScene::advanceTurn() {
    if (isBattleLost()) {
        clearTurnSelectionState();
        message_ = "战斗失败：生命已归零，即将跳转到游戏结束界面。";
        return;
    }

    if (battleWon_) {
        message_ = "战斗胜利！正在返回地图...";
        return;
    }

    ++turn_;

    // Step 1: 植物成长（年龄+1、土豆雷武装）- 此时不加阳光
    resolvePlantGrowth();

    // Step 2: 检查是否有向日葵或光合改造植物 → 播放阳光产出动画
    const int sunflowerCount = countSunflowers();
    const int sunProducerCount = countSunProducers();
    const int totalSunProducers = sunflowerCount + sunProducerCount;
    if (totalSunProducers > 0) {
        pendingSunCount_ = totalSunProducers;
        startSunAnimationPhase();
        return; // 等待动画完成后再执行后续逻辑
    }

    // 没有向日葵，直接完成回合
    pendingSunCount_ = 0;
    finalizeTurn();
}

// ===== 新增：仅处理植物成长，不加阳光 =====
int BattleScene::resolvePlantGrowth() {
    for (auto& plant : plants_) {
        if (!plant.occupied) continue;
        ++plant.age;
    }
    return 0;
}

// ===== 启动阳光产出动画阶段（向日葵 + 光合改造植物）=====
void BattleScene::startSunAnimationPhase() {
    turnPhase_ = TurnPhase::AnimatingSunflowers;
    message_ = "阳光植物正在产生阳光...";
    sunAnims_.clear();

    int animIdx = 0;
    for (int i = 0; i < static_cast<int>(plants_.size()); ++i) {
        if (!plants_[i].occupied) continue;
        // 向日葵或光合改造植物才产生阳光
        if (plants_[i].type != PlantType::Sunflower && !plants_[i].sunProducer) continue;

        const int row = i / Cols;
        const int col = i % Cols;

        SunAnimation anim;
        // 起始位置：植物所在的格中心
        anim.startPos = sf::Vector2f(
            GridX + static_cast<float>(col) * CellWidth + CellWidth * 0.5f,
            GridY + static_cast<float>(row) * CellHeight + CellHeight * 0.5f);
        // 目标位置：全局阳光统计图标中心区域 (sunshine_total 中心约 88, 113)
        anim.endPos = sf::Vector2f(88.f, 113.f);
        // 错开启动，形成级联效果
        anim.delay = static_cast<float>(animIdx) * 0.25f;
        anim.duration = 1.2f;
        sunAnims_.push_back(anim);
        ++animIdx;
    }
}

// ===== 新增：启动卡牌阳光动画（黄金蓓蕾/阳光铲等） =====
void BattleScene::startCardSunAnimation(sf::Vector2f startPos, int count,
                                         int sunToGrant, int cardIndex,
                                         const std::string& message) {
    turnPhase_ = TurnPhase::AnimatingCard;
    sunAnims_.clear();

    // 三个阳光：不同起点偏移 + 不同弧度 + 不同水平偏移，形成清晰不重叠的三条弧线
    const float startOffX[3] = {-45.f,  0.f,  45.f};  // 起点水平分散
    const float startOffY[3] = {-15.f, -30.f, -15.f};  // 起点垂直错开（中间略高）
    const float arcHeights[3] = {100.f, 60.f, 25.f};   // 弧高度递减：左高右低
    const float arcOffsets[3] = {-70.f, 0.f, 70.f};    // 水平偏移：左中右三条明显不同的弧线

    for (int i = 0; i < count; ++i) {
        SunAnimation anim;
        // 每个阳光的起始位置略有偏移，避免三个阳光在起点完全重叠
        anim.startPos = sf::Vector2f(
            startPos.x + startOffX[i % 3],
            startPos.y + startOffY[i % 3]);
        anim.endPos = sf::Vector2f(88.f, 113.f);
        anim.delay = static_cast<float>(i) * 0.3f;  // 级联启动，与向日葵节奏接近
        anim.duration = 1.2f;                        // 与向日葵动画时长一致
        anim.arcHeight = arcHeights[i % 3];
        anim.arcOffsetX = arcOffsets[i % 3];
        sunAnims_.push_back(anim);
    }

    pendingAction_.sunToGrant = sunToGrant;
    pendingAction_.cardIndex = cardIndex;
    pendingAction_.message = message;
}

// ===== 新增：更新阳光动画（每帧调用） =====
void BattleScene::updateSunAnimation(float dt) {
    bool allCollected = true;

    for (auto& anim : sunAnims_) {
        if (anim.collected) continue;
        allCollected = false;

        // 处理延迟启动
        if (!anim.started) {
            anim.delay -= dt;
            if (anim.delay > 0.f) continue;
            anim.started = true;
        }

        anim.elapsed += dt;

        // 逐帧播放阳光动画（约 20fps）
        anim.frameTimer += dt;
        constexpr float frameInterval = 0.05f;
        if (anim.frameTimer >= frameInterval && sunAnimTextures_ && !sunAnimTextures_->empty()) {
            anim.frameTimer -= frameInterval;
            anim.currentFrame =
                (anim.currentFrame + 1) % static_cast<int>(sunAnimTextures_->size());
        }

        // 到达目标 → 阳光 +1
        if (anim.elapsed >= anim.duration) {
            anim.collected = true;
            sun_ += 1;
        }
    }

    if (allCollected) {
        if (turnPhase_ == TurnPhase::AnimatingCard) {
            // 卡牌动画完成：应用待处理动作
            sunAnims_.clear();
            if (pendingAction_.cardIndex >= 0) {
                removeCard(pendingAction_.cardIndex);
            }
            message_ = pendingAction_.message;
            turnPhase_ = TurnPhase::Idle;
            // 重置待处理动作
            pendingAction_ = PendingCardAction{};
        } else {
            finalizeTurn();
        }
    }
}

// ===== 新增：动画完成后执行回合收尾逻辑 =====
void BattleScene::finalizeTurn() {
    sunAnims_.clear();
    turnPhase_ = TurnPhase::Idle;

    // ===== 寒冰菇延迟冻结：在回合结束结算时执行 =====
    if (pendingFreezeRow_ >= 0) {
        // turns=2：当回合战斗消耗1次，下回合再消耗1次，真正实现"持续1回合"
        freezeZombiesInRow(pendingFreezeRow_, 2);
        message_ = "「寒冰菇」冻结第" + std::to_string(pendingFreezeRow_ + 1) + "行僵尸 1 回合。";
        pendingFreezeRow_ = -1;
    }

    // 每个回合默认 +2 阳光
    sun_ += BaseSunPerTurn;

    // ===== 使用带动画的战斗序列代替即时结算 =====
    // 构建战斗动作队列：先僵尸行动，再植物行动，最后回合收尾
    battleActionQueue_.clear();

    // 收集僵尸动作（包含第5列预告僵尸，使其能在本回合向左移动）
    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < Cols; ++col) {
            const int idx = row * Cols + col;
            if (zombies_[static_cast<std::size_t>(idx)].occupied) {
                BattleAction action;
                action.type = BattleAction::Type::ZombieAttack;
                action.row = row;
                action.col = col;
                battleActionQueue_.push_back(action);
            }
        }
    }

    // 收集植物动作（覆盖所有列，植物可能被置换到非种植区域）
    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < Cols - 1; ++col) {
            const int idx = row * Cols + col;
            if (plants_[static_cast<std::size_t>(idx)].occupied) {
                BattleAction action;
                action.type = BattleAction::Type::PlantAttack;
                action.row = row;
                action.col = col;
                battleActionQueue_.push_back(action);
            }
        }
    }

    // 最后加一个"回合结束"动作
    {
        BattleAction action;
        action.type = BattleAction::Type::FinalizeTurn;
        battleActionQueue_.push_back(action);
    }

    // 启动战斗动画序列
    turnPhase_ = TurnPhase::AnimatingBattle;
    battleAnimRunning_ = false;
    runNextBattleAction();
}

// ===== 新增：绘制阳光动画精灵 =====
void BattleScene::drawSunAnimations(sf::RenderTarget& target) const {
    if (!sunAnimTextures_ || sunAnimTextures_->empty()) return;

    for (const auto& anim : sunAnims_) {
        if (!anim.started || anim.collected) continue;

        // 二次缓出曲线
        float t = std::min(1.f, anim.elapsed / anim.duration);
        float eased = 1.f - (1.f - t) * (1.f - t);

        // 线性插值 + 抛物线弧（使用每阳光独立的弧参数）
        sf::Vector2f pos;
        pos.x = anim.startPos.x + (anim.endPos.x - anim.startPos.x) * eased
                + anim.arcOffsetX * std::sin(t * 3.14159f);
        pos.y = anim.startPos.y + (anim.endPos.y - anim.startPos.y) * eased
                - anim.arcHeight * t * (1.f - t) * 4.f;

        const sf::Texture& tex = (*sunAnimTextures_)[static_cast<std::size_t>(anim.currentFrame)];
        sf::Sprite sprite(tex);
        constexpr float sunSize = 50.f;
        const float scale = sunSize / static_cast<float>(tex.getSize().y);
        sprite.setScale(scale, scale);
        sprite.setPosition(pos.x - static_cast<float>(tex.getSize().x) * scale * 0.5f,
                          pos.y - static_cast<float>(tex.getSize().y) * scale * 0.5f);
        target.draw(sprite);
    }
}

BattleScene::PlantTurnResult BattleScene::resolvePlantGrowthAndIncome() {
    PlantTurnResult result;
    result.baseSun = BaseSunPerTurn;
    result.sunflowerBonus = countSunflowers();
    result.sunGained = result.baseSun + result.sunflowerBonus;

    for (auto& plant : plants_) {
        if (!plant.occupied) {
            continue;
        }
        ++plant.age;

        // 光合改造：每回合产生一个阳光
        if (plant.sunProducer) {
            ++result.sunGained;
        }
    }

    sun_ += result.sunGained;
    return result;
}

void BattleScene::clearTurnSelectionState() {
    selectedCell_ = sf::Vector2i(-1, -1);
    selectedCard_ = -1;
    draggedCard_ = -1;
    draggingCard_ = false;
    pendingRootSource_ = sf::Vector2i(-1, -1);
    pendingFreeMove_ = sf::Vector2i(-1, -1);
}

void BattleScene::updateTurnMessage(const TurnResult& result) {
    message_ = "第" + std::to_string(turn_) + "回合 阳光+" +
               std::to_string(result.sunGained) + " 僵尸" +
               std::to_string(result.zombieActions) + " 植物" +
               std::to_string(result.plantShots) + "\n";
    if (result.battleLost) {
        message_ += "生命归零，战斗失败。";
        return;
    }
    if (result.battleWon) {
        message_ = "战斗胜利！所有僵尸已被消灭！";
        return;
    }
    if (result.spawn.spawned) {
        message_ += "新：" + zombieTypeName(result.spawn.type) + " ";
    } else if (result.spawn.blocked) {
        message_ += "敌阵已满 ";
    }
    message_ += "弃" + std::to_string(result.cardsDiscarded) + " 抽" +
                std::to_string(result.cardsDrawn);
}

bool BattleScene::isBattleLost() const {
    return life_ <= 0;
}

// ===== 完整战斗胜利判断 =====
bool BattleScene::isBattleWon() const {
    if (battleWon_) {
        return true;
    }
    return canBattleWin();
}

bool BattleScene::canBattleWin() const {
    const bool spawnedEnough = spawnedZombies_ >= totalZombies_;
    const bool resolvedEnough = resolvedZombieCount_ >= totalZombies_;
    const bool noAliveZombies = countAliveZombieIncludingPreview() == 0;
    const bool noPendingSpawn = !hasPendingSpawnZombie();
    const bool notLost = life_ > 0;

    // 调试日志
    std::cout << "[CHECK_BATTLE_WIN]"
              << " spawned=" << spawnedZombies_ << "/" << totalZombies_
              << " resolved=" << resolvedZombieCount_ << "/" << totalZombies_
              << " aliveIncludingPreview=" << countAliveZombieIncludingPreview()
              << " alivePreview=" << countAlivePreviewZombies()
              << " pendingSpawn=" << (hasPendingSpawnZombie() ? 1 : 0)
              << " spawnedEnough=" << (spawnedEnough ? 1 : 0)
              << " resolvedEnough=" << (resolvedEnough ? 1 : 0)
              << " noAlive=" << (noAliveZombies ? 1 : 0)
              << " noPending=" << (noPendingSpawn ? 1 : 0)
              << std::endl;

    // 错误检测日志
    if (spawnedEnough && resolvedEnough && noAliveZombies && !noPendingSpawn) {
        std::cout << "[ERROR_WIN_WITH_PENDING_SPAWN]" << std::endl;
    }
    if (spawnedZombies_ < totalZombies_ && noAliveZombies) {
        std::cout << "[ERROR_WIN_BEFORE_ALL_SPAWNED]"
                  << " spawned=" << spawnedZombies_ << "/" << totalZombies_
                  << std::endl;
    }
    if (noAliveZombies && countAlivePreviewZombies() > 0) {
        std::cout << "[ERROR_WIN_WITH_PREVIEW_ZOMBIE]"
                  << " previewCount=" << countAlivePreviewZombies()
                  << std::endl;
    }

    return spawnedEnough && resolvedEnough && noAliveZombies && noPendingSpawn && notLost;
}

int BattleScene::countAliveZombieIncludingPreview() const {
    int count = 0;
    for (int i = 0; i < static_cast<int>(zombies_.size()); ++i) {
        if (zombies_[static_cast<std::size_t>(i)].occupied) {
            ++count;
        }
    }
    return count;
}

int BattleScene::countAlivePreviewZombies() const {
    int count = 0;
    for (int r = 0; r < Rows; ++r) {
        const int idx = r * Cols + (Cols - 1);
        if (zombies_[static_cast<std::size_t>(idx)].occupied) {
            ++count;
        }
    }
    return count;
}

bool BattleScene::hasPendingSpawnZombie() const {
    // 如果缓存中还有待生成的僵尸，说明还有僵尸没进战场
    return nextSpawnUnit_.occupied;
}

// static
bool BattleScene::isEliteZombieType(ZombieType type) {
    return type == ZombieType::PoleVault || type == ZombieType::Bucket;
}

// static
bool BattleScene::isNormalZombieType(ZombieType type) {
    return type == ZombieType::Normal || type == ZombieType::Pea || type == ZombieType::Ghost;
}

std::string BattleScene::zombieTypeName(ZombieType type) const {
    if (type == ZombieType::Pea) {
        return "豌豆僵尸";
    }
    if (type == ZombieType::Ghost) {
        return "幽灵僵尸";
    }
    if (type == ZombieType::PoleVault) {
        return "撑杆僵尸";
    }
    if (type == ZombieType::Bucket) {
        return "铁桶僵尸";
    }
    if (type == ZombieType::Boss) {
        return "简笔僵尸";
    }
    if (type == ZombieType::Normal) {
        return "普通僵尸";
    }
    return "无";
}

int BattleScene::resolveZombieActions() {
    int actions = 0;
    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < Cols - 1; ++col) {
            if (resolveZombieActionAt(row, col)) {
                ++actions;
                if (isBattleLost()) {
                    return actions;
                }
            }
        }
    }

    return actions;
}

int BattleScene::resolvePlantActions() {
    int shots = 0;
    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < PlayerColumns; ++col) {
            if (resolvePeaShooterAttackAt(row, col)) {
                ++shots;
            }
            if (resolveMelonPultAttackAt(row, col)) {
                ++shots;
            }
        }
    }

    return shots;
}

bool BattleScene::resolveZombieActionAt(int row, int col) {
    const int index = row * Cols + col;
    if (!zombies_[static_cast<std::size_t>(index)].occupied) {
        return false;
    }

    ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
    if (zombie.lastActionTurn == turn_) {
        return false;
    }
    zombie.lastActionTurn = turn_;

    if (zombie.frozenControl) {
        zombie.frozenControl = false;
        zombie.extraAttacks = 0;
        return true;
    }

    // ===== 统一行动逻辑：先攻击，再移动 =====
    // 1. 攻击阶段：在当前位置攻击射程内最近的植物
    // 2. 移动阶段：向前走步（撑杆僵尸走两步，碰到植物跳越）

    // 攻击阶段
    bool attacked = tryZombieRangedAttack(row, col);

    // 攻击后僵尸可能已死（如被土豆雷炸死），检查
    const int postAtkIdx = row * Cols + col;
    if (!zombies_[static_cast<std::size_t>(postAtkIdx)].occupied) {
        return attacked;
    }

    // 移动阶段
    const ZombieUnit& zombieRef = zombies_[static_cast<std::size_t>(postAtkIdx)];

    bool advanced = false;
    int currentCol = col;

    const int steps = std::max(1, zombieRef.move);
    for (int step = 0; step < steps; ++step) {
        const int curIdx = row * Cols + currentCol;
        if (!zombies_[static_cast<std::size_t>(curIdx)].occupied) break;

        const int targetCol = currentCol - 1;
        if (targetCol < 0) {
            resolveZombieBreakthrough(curIdx);
            return true;
        }

        const int targetIdx = row * Cols + targetCol;

        // ===== 撑杆僵尸：被阻挡时与单位交换，不再继续前进 =====
        if (zombieRef.type == ZombieType::PoleVault) {
            bool blocked = false;
            if (plants_[static_cast<std::size_t>(targetIdx)].occupied) {
                // 碰到植物：交换位置，停止移动
                resolveZombiePlantCollision(curIdx, targetIdx);
                blocked = true;
            } else if (zombies_[static_cast<std::size_t>(targetIdx)].occupied) {
                // 前方有其他僵尸：交换位置，停止移动
                std::swap(zombies_[static_cast<std::size_t>(curIdx)],
                          zombies_[static_cast<std::size_t>(targetIdx)]);
                blocked = true;
            }

            if (blocked) {
                // 交换完成，不再继续前进（换位置即可）
                advanced = true;
                break;
            }

            // 前方为空，正常移动
            if (moveZombie(curIdx, targetIdx)) {
                advanced = true;
                currentCol = targetCol;
            } else {
                break;
            }
            continue;
        }

        if (plants_[static_cast<std::size_t>(targetIdx)].occupied) {
            // 碰到植物
            break;
        }
        if (zombies_[static_cast<std::size_t>(targetIdx)].occupied) {
            // 前方有其他僵尸，停下
            break;
        }

        if (moveZombie(curIdx, targetIdx)) {
            advanced = true;
            currentCol = targetCol;
        } else {
            break;
        }
    }

    return advanced || attacked;
}

bool BattleScene::tryZombieRangedAttack(int row, int col) {
    const int index = row * Cols + col;
    ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
    if (!zombie.occupied || zombie.range <= 0) {
        return false;
    }

    const int firstTarget = findNearestPlantInRow(row, col, zombie.range);
    if (firstTarget < 0) {
        return false;
    }

    const int attacks = 1 + std::max(0, zombie.extraAttacks);
    zombie.extraAttacks = 0;
    for (int attackIndex = 0; attackIndex < attacks; ++attackIndex) {
        const int targetPlant = findNearestPlantInRow(row, col, zombie.range);
        if (targetPlant < 0) {
            break;
        }
        // 土豆雷特殊处理：攻击土豆雷时触发爆炸（仅成熟后）
        PlantUnit& plant = plants_[static_cast<std::size_t>(targetPlant)];
        if (plant.type == PlantType::PotatoMine) {
            if (!plant.mature) {
                // 未成熟：直接死亡，不爆炸
                plant.dissolving = true;
                plant.dissolveAlpha = 1.0f;
                plant.occupied = false;
            } else {
                const int mineDamage = plant.attack;
                const int plantRow = targetPlant / Cols;
                const int plantCol = targetPlant % Cols;
                startPotatoMineExplosion(plantRow, plantCol);
                plant.dissolving = true;
                plant.dissolveAlpha = 1.0f;
                plant.occupied = false;
                damageZombieAt(index, mineDamage);
                // 僵尸可能被炸死，检查
                if (!zombies_[static_cast<std::size_t>(index)].occupied) break;
            }
        } else {
            damagePlantAt(targetPlant, zombie.attack);
        }
    }
    return true;
}


bool BattleScene::resolveZombieAdvance(int row, int col) {
    int currentCol = col;
    int currentIndex = row * Cols + currentCol;
    const int steps = std::max(1, zombies_[static_cast<std::size_t>(currentIndex)].move);
    bool acted = false;
    const ZombieType zType = zombies_[static_cast<std::size_t>(currentIndex)].type;

    for (int step = 0; step < steps; ++step) {
        if (!zombies_[static_cast<std::size_t>(currentIndex)].occupied) {
            return acted;
        }

        const int targetCol = currentCol - 1;
        if (targetCol < 0) {
            resolveZombieBreakthrough(currentIndex);
            return true;
        }

        const int targetIndex = row * Cols + targetCol;

        // ===== 撑杆僵尸：被阻挡时与单位交换，不再继续前进 =====
        if (zType == ZombieType::PoleVault) {
            bool blocked = false;
            if (plants_[static_cast<std::size_t>(targetIndex)].occupied) {
                // 碰到植物：交换位置，停止移动
                resolveZombiePlantCollision(currentIndex, targetIndex);
                blocked = true;
            } else if (zombies_[static_cast<std::size_t>(targetIndex)].occupied) {
                // 前方有其他僵尸：检查是否是Boss，Boss不能被交换位置
                const ZombieType targetType = zombies_[static_cast<std::size_t>(targetIndex)].type;
                if (targetType == ZombieType::Boss) {
                    // Boss不能被交换位置，撑杆僵尸停留在当前位置
                    blocked = true;
                } else {
                    // 前方有普通僵尸：交换位置，停止移动
                    std::swap(zombies_[static_cast<std::size_t>(currentIndex)],
                               zombies_[static_cast<std::size_t>(targetIndex)]);
                    blocked = true;
                }
            }

            if (blocked) {
                // 交换完成，不再继续前进（换位置即可）
                acted = true;
                return acted;
            }

            // 前方为空，正常移动
            if (moveZombie(currentIndex, targetIndex)) {
                acted = true;
                currentCol = targetCol;
                currentIndex = targetIndex;
            } else {
                return acted;
            }
            continue;
        }

        if (plants_[static_cast<std::size_t>(targetIndex)].occupied) {
            PlantUnit& plant = plants_[static_cast<std::size_t>(targetIndex)];

            // 土豆雷特殊处理：触碰就爆炸（仅成熟后）
            if (plant.type == PlantType::PotatoMine) {
                if (!plant.mature) {
                    // 未成熟：直接死亡，不爆炸
                    plant.dissolving = true;
                    plant.dissolveAlpha = 1.0f;
                    plant.occupied = false;
                } else {
                    const int mineDamage = plant.attack;
                    startPotatoMineExplosion(row, targetCol);  // 播放爆炸动画
                    plant.dissolving = true;
                    plant.dissolveAlpha = 1.0f;
                    plant.occupied = false;
                    damageZombieAt(currentIndex, mineDamage);
                }
                acted = true;
                // 爆炸后植物格子已清空，继续尝试移动
            } else {
                // 普通植物：攻击，若打死则继续走，否则停下
                const int attack = zombies_[static_cast<std::size_t>(currentIndex)].attack;
                damagePlantAt(targetIndex, attack);
                acted = true;
                if (plants_[static_cast<std::size_t>(targetIndex)].occupied) {
                    return acted;  // 植物还活着，停止
                }
                // 植物死了，继续走
            }
        }

        if (zombies_[static_cast<std::size_t>(targetIndex)].occupied) {
            return acted;
        }

        // 确认僵尸还活着（土豆雷可能已将其击杀）
        if (!zombies_[static_cast<std::size_t>(currentIndex)].occupied) {
            return acted;
        }

        if (!moveZombie(currentIndex, targetIndex)) {
            return acted;
        }

        acted = true;
        currentCol = targetCol;
        currentIndex = targetIndex;
    }

    return acted;
}

void BattleScene::resolveZombieBreakthrough(int index) {
    const ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
    life_ = std::max(0, life_ - std::max(1, zombie.attack));
    auto& z = zombies_[static_cast<std::size_t>(index)];
    z.dissolving = true;
    z.dissolveAlpha = 1.0f;
    z.occupied = false;
    ++escapedZombies_;

    // ===== 增加 resolved 计数（避免重复统计）=====
    if (!z.countedAsResolved) {
        ++resolvedZombieCount_;
        z.countedAsResolved = true;
        std::cout << "[ZOMBIE_RESOLVED]"
                  << " zombieId=" << zombie.id
                  << " type=" << zombieTypeName(zombie.type)
                  << " cause=breakthrough"
                  << " resolvedZombieCount=" << resolvedZombieCount_
                  << "/" << totalZombies_
                  << std::endl;
    }

    // 如果生命值归零，标记需要切换场景（在update中安全切换，避免use-after-free）
    if (life_ <= 0) {
        gameState_.sun = sun_;
        pendingGameOver_ = true;
    }
}

bool BattleScene::resolveZombiePlantCollision(int zombieIndex, int plantIndex) {
    PlantUnit& plant = plants_[static_cast<std::size_t>(plantIndex)];
    if (plant.type == PlantType::PotatoMine) {
        if (!plant.mature) {
            // 未成熟：直接死亡，不爆炸
            plant.dissolving = true;
            plant.dissolveAlpha = 1.0f;
            plant.occupied = false;
        } else {
            // 土豆雷被僵尸攻击，直接引爆
            const int plantRow = plantIndex / Cols;
            const int plantCol = plantIndex % Cols;
            startPotatoMineExplosion(plantRow, plantCol);
            const int mineDamage = plant.attack;
            plant.dissolving = true;
            plant.dissolveAlpha = 1.0f;
            plant.occupied = false;
            damageZombieAt(zombieIndex, mineDamage);
        }
        return true;
    }

    ZombieUnit& zombie = zombies_[static_cast<std::size_t>(zombieIndex)];
    if (zombie.type == ZombieType::PoleVault) {
        std::swap(plants_[static_cast<std::size_t>(zombieIndex)],
                  plants_[static_cast<std::size_t>(plantIndex)]);
        std::swap(zombies_[static_cast<std::size_t>(zombieIndex)],
                  zombies_[static_cast<std::size_t>(plantIndex)]);
        return true;
    }

    const int attack = zombie.attack;
    damagePlantAt(plantIndex, attack);
    return true;
}

bool BattleScene::moveZombie(int fromIndex, int toIndex) {
    ZombieUnit& target = zombies_[static_cast<std::size_t>(toIndex)];
    if (target.occupied) {
        return false;
    }

    ZombieUnit& source = zombies_[static_cast<std::size_t>(fromIndex)];
    target = source;
    source = ZombieUnit{};
    return true;
}

bool BattleScene::resolvePeaShooterAttackAt(int row, int col) {
    const int index = row * Cols + col;
    const PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
    if (!plant.occupied || plant.type != PlantType::PeaShooter) {
        return false;
    }

    const int targetZombie = findNearestZombieInRow(row, col + 1);
    if (targetZombie < 0) {
        return false;
    }

    damageZombieAt(targetZombie, plant.attack);
    return true;
}

bool BattleScene::resolveMelonPultAttackAt(int row, int col) {
    const int index = row * Cols + col;
    const PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
    if (!plant.occupied || plant.type != PlantType::MelonPult) {
        return false;
    }

    // 西瓜投手：找同一行最近的僵尸
    const int targetZombie = findNearestZombieInRow(row, col + 1);
    if (targetZombie < 0) {
        return false;
    }

    damageZombiesInArea(targetZombie / Cols, targetZombie % Cols, plant.attack);
    return true;
}

int BattleScene::damageZombiesInArea(int centerRow, int centerCol, int amount, bool skillDamage) {
    int hits = 0;
    for (int row = centerRow - 1; row <= centerRow + 1; ++row) {
        if (row < 0 || row >= Rows) {
            continue;
        }
        for (int col = centerCol - 1; col <= centerCol + 1; ++col) {
            if (col < 0 || col >= Cols) {
                continue;
            }
            const int index = row * Cols + col;
            if (!zombies_[static_cast<std::size_t>(index)].occupied) {
                continue;
            }
            damageZombieAt(index, amount, skillDamage);
            ++hits;
        }
    }
    return hits;
}

int BattleScene::damageAllZombies(int amount, bool skillDamage) {
    int hits = 0;
    for (int index = 0; index < static_cast<int>(zombies_.size()); ++index) {
        if (!zombies_[static_cast<std::size_t>(index)].occupied) {
            continue;
        }
        if (index % Cols == Cols - 1) {
            continue; // 跳过第5列预览列
        }
        damageZombieAt(index, amount, skillDamage);
        ++hits;
    }
    return hits;
}

void BattleScene::freezeZombiesInRow(int row, int turns) {
    // 调试日志
    std::ofstream dbg("battle_debug.txt", std::ios::app);
    dbg << "[freezeZombiesInRow] row=" << row << " turns=" << turns << std::endl;

    for (int col = 0; col < Cols - 1; ++col) {
        const int index = row * Cols + col;
        ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
        if (zombie.occupied) {
            // 设 turns+1：当回合战斗序列消耗1次，下回合再消耗1次后归零
            zombie.frozenControl = true;
            zombie.frostVulnerable = true;
            zombie.everFrozen = true;
            dbg << "  col=" << col
                 << " frozenControl=1" << " frostVulnerable=1"
                 << " everFrozen=1" << std::endl;
        }
    }
    dbg.close();
}

int BattleScene::findNearestZombieInRow(int row, int minCol) const {
    for (int col = minCol; col < Cols - 1; ++col) {
        const int index = row * Cols + col;
        if (zombies_[static_cast<std::size_t>(index)].occupied) {
            return index;
        }
    }

    return -1;
}

int BattleScene::findNearestPlantInRow(int row, int fromCol, int range) const {
    for (int col = fromCol - 1; col >= 0; --col) {
        if (fromCol - col > range) {
            break;
        }
        const int index = row * Cols + col;
        if (plants_[static_cast<std::size_t>(index)].occupied) {
            return index;
        }
    }

    return -1;
}

bool BattleScene::damagePlantAt(int index, int amount) {
    PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
    if (!plant.occupied) {
        return false;
    }

    const int blocked = std::min(plant.armor, amount);
    plant.armor -= blocked;
    amount -= blocked;
    plant.health -= amount;
    if (plant.health <= 0) {
        // 非消耗型植物死亡 → 进入弃牌堆（可被重新抽到）
        if (!plant.consumable && !plant.sourceCard.id.empty()) {
            deck_.discardCard(plant.sourceCard);
        }
        plant.dissolving = true;
        plant.dissolveAlpha = 1.0f;
        plant.occupied = false;
        // ===== 复仇菇：记录友方单位死亡 =====
        ++pendingFriendlyDeaths_;
        return true;
    }

    return false;
}

bool BattleScene::damageZombieAt(int index, int amount, bool skillDamage) {
    ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
    if (!zombie.occupied) {
        return false;
    }

    // 冰冻易伤：带有该特性的僵尸受到技能伤害加倍
    if (skillDamage && zombie.frostVulnerable) {
        amount *= 2;
    }

    const int blocked = std::min(zombie.armor, amount);
    zombie.armor -= blocked;
    amount -= blocked;
    zombie.health -= amount;

    // Boss受伤标记：用于在植物攻击结算后触发上下换行位移
    if (zombie.type == ZombieType::Boss) {
        bossDamagedThisTurn_ = true;
    }

    if (zombie.health <= 0) {
        const ZombieUnit deadZombie = zombie;
        handleZombieDeath(index, deadZombie);
        return true;
    }

    return false;
}

void BattleScene::handleZombieDeath(int index, ZombieUnit deadZombie) {
    auto& zombie = zombies_[static_cast<std::size_t>(index)];
    zombie.dissolving = true;
    zombie.dissolveAlpha = 1.0f;
    zombie.occupied = false;
    ++defeatedZombies_;

    // ===== 增加 resolved 计数（使用副本避免重复统计）=====
    if (!deadZombie.countedAsResolved) {
        ++resolvedZombieCount_;
        zombie.countedAsResolved = true;  // 标记原对象
        std::cout << "[ZOMBIE_RESOLVED]"
                  << " zombieId=" << deadZombie.id
                  << " type=" << zombieTypeName(deadZombie.type)
                  << " cause=killed"
                  << " resolvedZombieCount=" << resolvedZombieCount_
                  << "/" << totalZombies_
                  << std::endl;
    }

    if (deadZombie.type != ZombieType::Ghost) {
        return;
    }

    // 幽灵僵尸死亡日志
    const int ghostRow = index / Cols;
    const int ghostCol = index % Cols;
    std::cout << "[GHOST_DEAD] id=" << deadZombie.id
              << " row=" << ghostRow
              << " col=" << ghostCol
              << std::endl;

    // 幽灵僵尸死亡：进行本回合剩余伤害预测，只从正式战场（col 0-3）预计存活的僵尸中选择附身目标
    std::vector<int> safeCandidates = predictSurvivingZombies(index);

    if (!safeCandidates.empty()) {
        // 从预计安全存活的候选僵尸中随机选择一个，立即赋予连击能力
        std::shuffle(safeCandidates.begin(), safeCandidates.end(), rng_);
        const int targetIdx = safeCandidates.front();
        auto& target = zombies_[static_cast<std::size_t>(targetIdx)];
        target.extraAttacks += 1;
        const int targetRow = targetIdx / Cols;
        const int targetCol = targetIdx % Cols;
        std::cout << "[GHOST_POSSESS] ghostId=" << deadZombie.id
                  << " targetId=" << target.id
                  << " targetRow=" << targetRow
                  << " targetCol=" << targetCol
                  << std::endl;
        // 播放幽灵飘浮动画：从死亡位置飘向被附身目标
        startGhostFloatAnimation(index, targetIdx);
    } else {
        // 正式战场（col 0-3）无安全候选：附身效果消散，不暂存给预备列僵尸
        std::cout << "[GHOST_POSSESS_FAILED] no valid zombie in column 1-4" << std::endl;
    }
}

void BattleScene::processPendingGhostComboBuffs() {
    // 处理幽灵僵尸死亡时因无安全候选而暂存的连击效果
    // 在回合结束后检查正式战场（col 0-3）是否有存活僵尸可接收暂存的连击能力
    while (pendingGhostComboBuffCount_ > 0) {
        // 收集正式战场中所有存活的僵尸（occupied、health > 0、不在第5列预备列）
        std::vector<int> alive;
        for (int i = 0; i < static_cast<int>(zombies_.size()); ++i) {
            const auto& z = zombies_[static_cast<std::size_t>(i)];
            const int col = i % Cols;
            if (z.occupied && z.health > 0 && !z.dissolving && isInBattleField(col)) {
                alive.push_back(i);
            }
        }

        if (alive.empty()) {
            // 正式战场无存活僵尸，附身效果消散
            std::cout << "[GHOST_POSSESS_FAILED] processPending: no valid zombie in column 1-4" << std::endl;
            pendingGhostComboBuffCount_ = 0;
            break;
        }

        // 随机选择一个正式战场存活僵尸
        std::shuffle(alive.begin(), alive.end(), rng_);
        const int targetIdx = alive.front();
        auto& target = zombies_[static_cast<std::size_t>(targetIdx)];
        std::cout << "[GHOST_POSSESS] ghostId=deferred"
                  << " targetId=" << target.id
                  << " targetRow=" << (targetIdx / Cols)
                  << " targetCol=" << (targetIdx % Cols)
                  << std::endl;
        target.extraAttacks += 1;
        --pendingGhostComboBuffCount_;
    }
}

// ===== 复仇菇：处理友方单位死亡后的攻击力提升 =====
void BattleScene::processRevengeBuffs() {
    if (pendingFriendlyDeaths_ <= 0) return;

    std::cout << "[FRIENDLY_DEAD] count=" << pendingFriendlyDeaths_ << std::endl;

    for (auto& plant : plants_) {
        if (plant.type == PlantType::RevengeMushroom && plant.occupied && plant.health > 0) {
            plant.attack += 3 * pendingFriendlyDeaths_;
            std::cout << "[REVENGE_ATTACK_UP] newAttack=" << plant.attack << std::endl;
        }
    }

    pendingFriendlyDeaths_ = 0;
}

// ===== 幽灵僵尸死亡预测：本回合剩余伤害模拟 =====

void BattleScene::simulateDamageToZombie(std::vector<ZombieUnit>& simZombies, int index, int amount) {
    if (index < 0 || index >= static_cast<int>(simZombies.size())) return;
    ZombieUnit& z = simZombies[static_cast<std::size_t>(index)];
    if (!z.occupied) return;

    // 护甲先吸收伤害
    const int blocked = std::min(z.armor, amount);
    z.armor -= blocked;
    amount -= blocked;
    z.health -= amount;

    if (z.health <= 0) {
        z.occupied = false;
        z.dissolving = true;
    }
}

std::vector<int> BattleScene::predictSurvivingZombies(int deadGhostIndex) {
    // 1. 复制当前僵尸状态作为模拟副本（不修改真实游戏数据）
    std::vector<ZombieUnit> simZombies = zombies_;

    // 2. 遍历本回合战斗动作队列中剩余的所有植物攻击，模拟后续伤害
    for (const auto& action : battleActionQueue_) {
        if (action.type != BattleAction::Type::PlantAttack) continue;

        const int row = action.row;
        const int col = action.col;
        if (row < 0 || row >= Rows || col < 0 || col >= Cols) continue;

        const int plantIndex = row * Cols + col;
        if (plantIndex < 0 || plantIndex >= static_cast<int>(plants_.size())) continue;

        const PlantUnit& plant = plants_[static_cast<std::size_t>(plantIndex)];
        if (!plant.occupied) continue;

        if (plant.type == PlantType::PeaShooter) {
            // 豌豆射手：对本行最近僵尸造成单体伤害
            int targetZombie = -1;
            for (int c = col + 1; c < Cols - 1; ++c) {
                const int idx = row * Cols + c;
                if (simZombies[static_cast<std::size_t>(idx)].occupied) {
                    targetZombie = idx;
                    break;
                }
            }
            if (targetZombie >= 0) {
                simulateDamageToZombie(simZombies, targetZombie, plant.attack);
            }
        } else if (plant.type == PlantType::RevengeMushroom) {
            // 复仇菇：对本行最近僵尸（距离≤4）造成单体伤害
            int targetZombie = -1;
            for (int c = col + 1; c < Cols - 1 && c <= col + 4; ++c) {
                const int idx = row * Cols + c;
                if (simZombies[static_cast<std::size_t>(idx)].occupied) {
                    targetZombie = idx;
                    break;
                }
            }
            if (targetZombie >= 0) {
                simulateDamageToZombie(simZombies, targetZombie, plant.attack);
            }
        } else if (plant.type == PlantType::MelonPult) {
            // 西瓜投手：对本行最近僵尸为中心造成 3×3 范围飞溅伤害
            int targetZombie = -1;
            for (int c = col + 1; c < Cols - 1; ++c) {
                const int idx = row * Cols + c;
                if (simZombies[static_cast<std::size_t>(idx)].occupied) {
                    targetZombie = idx;
                    break;
                }
            }
            if (targetZombie >= 0) {
                const int centerRow = targetZombie / Cols;
                const int centerCol = targetZombie % Cols;
                for (int r = centerRow - 1; r <= centerRow + 1; ++r) {
                    if (r < 0 || r >= Rows) continue;
                    for (int c = centerCol - 1; c <= centerCol + 1; ++c) {
                        if (c < 0 || c >= Cols) continue;
                        const int idx = r * Cols + c;
                        if (simZombies[static_cast<std::size_t>(idx)].occupied) {
                            simulateDamageToZombie(simZombies, idx, plant.attack);
                        }
                    }
                }
            }
        }
        // HeavenlyPeach/Sunflower/WallNut/PotatoMine/CherryBomb/GoldBloom/IceShroom:
        // 不对僵尸造成伤害，跳过
    }

    // 3. 收集预计在本回合结束后仍然存活的正式战场僵尸
    std::vector<int> safeCandidates;
    for (int i = 0; i < static_cast<int>(simZombies.size()); ++i) {
        // 跳过死亡幽灵僵尸自身
        if (i == deadGhostIndex) continue;

        const int col = i % Cols;
        const auto& z = simZombies[i];
        const bool inField = isInBattleField(col);

        std::cout << "[GHOST_CANDIDATE_CHECK] id=" << z.id
                  << " type=" << static_cast<int>(z.type)
                  << " row=" << (i / Cols)
                  << " col=" << col
                  << " hp=" << z.health
                  << " inBattleField=" << (inField ? 1 : 0)
                  << std::endl;

        // 跳过预备列（第5列）
        if (!inField) continue;

        // 必须同时满足：存活、有血量、未消散、非预备列
        if (z.occupied && z.health > 0 && !z.dissolving) {
            safeCandidates.push_back(i);
        }
    }

    return safeCandidates;
}

int BattleScene::grantArmorToOtherPlants(int sourceIndex, int armor) {
    int affected = 0;
    if (armor <= 0) {
        return affected;
    }

    for (int i = 0; i < static_cast<int>(plants_.size()); ++i) {
        if (i == sourceIndex || !plants_[static_cast<std::size_t>(i)].occupied) {
            continue;
        }
        plants_[static_cast<std::size_t>(i)].armor += armor;
        ++affected;
    }
    return affected;
}

bool BattleScene::movePlantUnit(int fromIndex, int toIndex) {
    if (fromIndex < 0 || fromIndex >= static_cast<int>(plants_.size()) || toIndex < 0 ||
        toIndex >= static_cast<int>(plants_.size())) {
        return false;
    }
    if (!plants_[static_cast<std::size_t>(fromIndex)].occupied ||
        plants_[static_cast<std::size_t>(toIndex)].occupied ||
        zombies_[static_cast<std::size_t>(toIndex)].occupied) {
        return false;
    }

    plants_[static_cast<std::size_t>(toIndex)] = plants_[static_cast<std::size_t>(fromIndex)];
    plants_[static_cast<std::size_t>(fromIndex)] = PlantUnit{};
    return true;
}

int BattleScene::countSunflowers() const {
    int count = 0;
    for (const auto& plant : plants_) {
        if (plant.occupied && plant.type == PlantType::Sunflower) {
            ++count;
        }
    }
    return count;
}

int BattleScene::countSunProducers() const {
    int count = 0;
    for (const auto& plant : plants_) {
        if (plant.occupied && plant.sunProducer) {
            ++count;
        }
    }
    return count;
}

int BattleScene::countPeaShooters() const {
    int count = 0;
    for (const auto& plant : plants_) {
        if (plant.occupied && plant.type == PlantType::PeaShooter) {
            ++count;
        }
    }
    return count;
}

int BattleScene::countZombies() const {
    int count = 0;
    for (int i = 0; i < static_cast<int>(zombies_.size()); ++i) {
        // 不统计第5列预告僵尸（尚未正式进场）
        if (i % Cols == Cols - 1) continue;
        if (zombies_[static_cast<std::size_t>(i)].occupied) {
            ++count;
        }
    }
    return count;
}

std::string BattleScene::nextZombieName() const {
    return zombieTypeName(nextZombieType());
}

const sf::Texture* BattleScene::plantCardTexture(const std::string& cardId) const {
    if (cardId.empty()) {
        return nullptr;
    }

    return assets_.getTexture("plant_card_" + cardId);
}

const sf::Texture* BattleScene::skillCardTexture(const std::string& cardId) const {
    if (cardId.empty()) {
        return nullptr;
    }
    return assets_.getTexture("skill_card_" + cardId);
}

const sf::Texture* BattleScene::zombieCardTexture(ZombieType type) const {
    if (type == ZombieType::Normal) {
        return assets_.getTexture("zombie_card_normal");
    }
    if (type == ZombieType::Pea) {
        return assets_.getTexture("zombie_card_pea");
    }
    if (type == ZombieType::Ghost) {
        return assets_.getTexture("zombie_card_ghost");
    }
    if (type == ZombieType::PoleVault) {
        return assets_.getTexture("zombie_card_pole_vault");
    }
    if (type == ZombieType::Bucket) {
        return assets_.getTexture("zombie_card_bucket");
    }
    if (type == ZombieType::Boss) {
        return assets_.getTexture("zombie_card_boss");
    }
    return nullptr;
}

const sf::Texture* BattleScene::previewZombieCardTexture(ZombieType type) const {
    if (type == ZombieType::Normal) {
        return assets_.getTexture("zombie_card_normal_number");
    }
    if (type == ZombieType::Pea) {
        return assets_.getTexture("zombie_card_pea_number");
    }
    if (type == ZombieType::Ghost) {
        return assets_.getTexture("zombie_card_ghost_number");
    }
    if (type == ZombieType::PoleVault) {
        return assets_.getTexture("zombie_card_pole_vault_number");
    }
    if (type == ZombieType::Bucket) {
        return assets_.getTexture("zombie_card_bucket_number");
    }
    if (type == ZombieType::Boss) {
        return assets_.getTexture("zombie_card_boss_number");
    }
    return nullptr;
}

const sf::Texture* BattleScene::boardPlantTexture(const std::string& cardId) const {
    if (cardId.empty()) {
        return nullptr;
    }
    return assets_.getTexture("board_plant_" + cardId);
}

const sf::Texture* BattleScene::boardZombieTexture(ZombieType type) const {
    if (type == ZombieType::Normal) {
        return assets_.getTexture("board_zombie_normal");
    }
    if (type == ZombieType::Pea) {
        return assets_.getTexture("board_zombie_pea");
    }
    if (type == ZombieType::Ghost) {
        return assets_.getTexture("board_zombie_ghost");
    }
    if (type == ZombieType::PoleVault) {
        return assets_.getTexture("board_zombie_pole_vault");
    }
    if (type == ZombieType::Bucket) {
        return assets_.getTexture("board_zombie_bucket");
    }
    if (type == ZombieType::Boss) {
        return assets_.getTexture("board_zombie_boss");
    }
    return nullptr;
}

const sf::Texture* BattleScene::frozenZombieTexture(ZombieType type) const {
    if (type == ZombieType::Normal) {
        return assets_.getTexture("frozen_zombie_normal");
    }
    if (type == ZombieType::Pea) {
        return assets_.getTexture("frozen_zombie_pea");
    }
    if (type == ZombieType::Ghost) {
        return assets_.getTexture("frozen_zombie_ghost");
    }
    if (type == ZombieType::PoleVault) {
        return assets_.getTexture("frozen_zombie_pole_vault");
    }
    if (type == ZombieType::Bucket) {
        return assets_.getTexture("frozen_zombie_bucket");
    }
    if (type == ZombieType::Boss) {
        return assets_.getTexture("frozen_zombie_boss");
    }
    return nullptr;
}

void BattleScene::drawBackground(sf::RenderTarget& target) const {
    const sf::Texture* texture = assets_.getTexture("battle_board");
    if (texture) {
        sf::Sprite background(*texture);
        const sf::View view = target.getView();
        const sf::Vector2f targetSize = view.getSize();
        const sf::Vector2f topLeft = view.getCenter() - targetSize * 0.5f;
        const sf::Vector2u textureSize = texture->getSize();
        background.setPosition(topLeft);
        background.setScale(targetSize.x / static_cast<float>(textureSize.x),
                            targetSize.y / static_cast<float>(textureSize.y));
        target.draw(background);
        return;
    }

    sf::RectangleShape fallback({1280.f, 720.f});
    fallback.setFillColor(sf::Color(70, 112, 68));
    target.draw(fallback);
}

void BattleScene::drawGrid(sf::RenderTarget& target) const {
    sf::RectangleShape splitLine({4.f, BoardHeight + 18.f});
    splitLine.setPosition({GridX + CellWidth * 2.f - 2.f, GridY - 9.f});
    splitLine.setFillColor(sf::Color(255, 240, 126, 110));
    target.draw(splitLine);

    const bool hasSelectedCard = selectedCard_ >= 0 && selectedCard_ < static_cast<int>(hand_.size());

    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < Cols; ++col) {
            const bool playerSide = col < PlayerColumns;
            const sf::Vector2i cellPos(col, row);
            sf::RectangleShape cell({CellWidth - 8.f, CellHeight - 8.f});
            cell.setPosition({GridX + static_cast<float>(col) * CellWidth + 4.f,
                              GridY + static_cast<float>(row) * CellHeight + 4.f});
            cell.setFillColor(playerSide ? sf::Color(94, 190, 74, 22)
                                         : (col == Cols - 1 ? sf::Color(80, 40, 20, 30)
                                                                    : sf::Color(174, 104, 56, 20)));
            cell.setOutlineColor(playerSide ? sf::Color(244, 255, 201, 92)
                                            : (col == Cols - 1 ? sf::Color(120, 60, 20, 60)
                                                                       : sf::Color(255, 230, 164, 82)));
            cell.setOutlineThickness(1.5f);
            target.draw(cell);

            if (hasSelectedCard && canTargetCell(hand_[static_cast<std::size_t>(selectedCard_)], cellPos)) {
                sf::RectangleShape valid({CellWidth - 24.f, CellHeight - 24.f});
                valid.setPosition({GridX + static_cast<float>(col) * CellWidth + 12.f,
                                   GridY + static_cast<float>(row) * CellHeight + 12.f});
                valid.setFillColor(sf::Color(255, 245, 122, 48));
                valid.setOutlineColor(sf::Color(255, 238, 132, 130));
                valid.setOutlineThickness(2.f);
                target.draw(valid);
            }

            // ===== 活动根须植物高亮 =====
            const int cellIdx = row * Cols + col;
            if (plants_[static_cast<std::size_t>(cellIdx)].occupied &&
                plants_[static_cast<std::size_t>(cellIdx)].mobileRoots) {
                sf::RectangleShape mobileGlow({CellWidth - 10.f, CellHeight - 10.f});
                mobileGlow.setPosition({GridX + static_cast<float>(col) * CellWidth + 5.f,
                                        GridY + static_cast<float>(row) * CellHeight + 5.f});
                mobileGlow.setFillColor(sf::Color::Transparent);
                mobileGlow.setOutlineColor(sf::Color(100, 230, 150, 180));
                mobileGlow.setOutlineThickness(3.f);
                target.draw(mobileGlow);
            }

            // ===== 待自由移动植物选中高亮 =====
            if (pendingFreeMove_.x == col && pendingFreeMove_.y == row) {
                sf::RectangleShape freeSel({CellWidth - 6.f, CellHeight - 6.f});
                freeSel.setPosition({GridX + static_cast<float>(col) * CellWidth + 3.f,
                                     GridY + static_cast<float>(row) * CellHeight + 3.f});
                freeSel.setFillColor(sf::Color(100, 255, 150, 36));
                freeSel.setOutlineColor(sf::Color(60, 220, 120));
                freeSel.setOutlineThickness(4.f);
                target.draw(freeSel);
            }
        }
    }

    if (selectedCell_.x >= 0) {
        sf::RectangleShape selected({CellWidth - 2.f, CellHeight - 2.f});
        selected.setPosition({GridX + static_cast<float>(selectedCell_.x) * CellWidth + 1.f,
                              GridY + static_cast<float>(selectedCell_.y) * CellHeight + 1.f});
        selected.setFillColor(sf::Color(255, 241, 112, 28));
        selected.setOutlineColor(sf::Color(255, 224, 76));
        selected.setOutlineThickness(5.f);
        target.draw(selected);
    }

    if (hoveredCell_.x >= 0) {
        sf::RectangleShape hover({CellWidth - 2.f, CellHeight - 2.f});
        hover.setPosition({GridX + static_cast<float>(hoveredCell_.x) * CellWidth + 1.f,
                           GridY + static_cast<float>(hoveredCell_.y) * CellHeight + 1.f});
        hover.setFillColor(sf::Color(255, 255, 255, 34));
        hover.setOutlineColor(sf::Color(245, 230, 130));
        hover.setOutlineThickness(4.f);
        target.draw(hover);
    }
}

void BattleScene::drawUnits(sf::RenderTarget& target) const {
    for (int row = 0; row < Rows; ++row) {
        for (int col = 0; col < Cols; ++col) {
            const int index = row * Cols + col;
            const float cx = GridX + static_cast<float>(col) * CellWidth + CellWidth * 0.5f;
            const float cy = GridY + static_cast<float>(row) * CellHeight + CellHeight * 0.5f;

            // 第5列（预告列）：只绘制僵尸（预告僵尸实体），用半透明/幽灵风格
            const bool isPreview = (col == Cols - 1);

            const PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
            if (!isPreview && (plant.occupied || plant.dissolving)) {
                drawPlant(target, plant, {cx, cy}, plant.dissolveAlpha);
                if (!plantCardTexture(plant.cardId)) {
                    drawPlantStats(target, plant,
                                   {GridX + static_cast<float>(col) * CellWidth + 28.f,
                                    GridY + static_cast<float>(row) * CellHeight + 98.f});
                }
            }

            const ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
            if (zombie.occupied || zombie.dissolving) {
                // 预告列僵尸：使用半透明幽灵风格渲染
                const float drawAlpha = isPreview ? 0.45f : zombie.dissolveAlpha;
                // 音爆动画期间对所有僵尸应用左右摇晃偏移（预告列除外）
                float shakeOffsetX = isPreview ? 0.f : getSonicBoomShakeOffset(sonicBoomAnim_.elapsed);
                // 攻击卡抖动动画：仅对被攻击的僵尸施加额外抖动
                if (attackShakeActive_ && attackShakeAnim_.zombieIndex == index) {
                    shakeOffsetX += getAttackShakeOffset(attackShakeAnim_.elapsed);
                }
                drawZombie(target, zombie, {cx + shakeOffsetX, cy}, drawAlpha);
                if (!zombieCardTexture(zombie.type) && !isPreview) {
                    drawZombieStats(target, zombie,
                                    {GridX + static_cast<float>(col) * CellWidth + 28.f + shakeOffsetX,
                                     GridY + static_cast<float>(row) * CellHeight + 98.f});
                }
            }
        }
    }
}


void BattleScene::drawPlant(sf::RenderTarget& target, const PlantUnit& plant, sf::Vector2f center, float alpha) const {
    // ===== 土豆雷未成熟：直接使用ready素材 =====
    if (plant.type == PlantType::PotatoMine && !plant.mature) {
        if (const auto* readyTex = &potatoMineReadyTexture_; readyTex->getSize().x > 0) {
            sf::Sprite readySprite(*readyTex);
            const float scaleX = BoardPlantCardW / static_cast<float>(readyTex->getSize().x);
            const float scaleY = BoardPlantCardH / static_cast<float>(readyTex->getSize().y);
            const float scale = std::min(scaleX, scaleY);
            readySprite.setScale({scale, scale});
            sf::FloatRect local = readySprite.getLocalBounds();
            readySprite.setOrigin({local.left + local.width * 0.5f, local.top + local.height * 0.5f});
            readySprite.setPosition(center);
            if (alpha < 1.0f) {
                readySprite.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)));
            }
            target.draw(readySprite);
        }
        return;
    }

    const sf::Texture* texture = boardPlantTexture(plant.cardId);
    if (texture) {
        const sf::FloatRect cardBounds(center.x - BoardPlantCardW * 0.5f,
                                       center.y - BoardPlantCardH * 0.5f,
                                       BoardPlantCardW, BoardPlantCardH);
        if (plant.type == PlantType::RevengeMushroom) {
            drawTexturedCard(target, *texture, cardBounds, false, false, false, plant.health, -1, false, alpha, 1.f, 1.f);
        } else {
            drawTexturedCard(target, *texture, cardBounds, false, false, false, plant.health, -1, false, alpha);
        }

        // ===== 当有护甲时，在整个卡牌上覆盖护盾图标 =====
        if (plant.armor > 0) {
            const sf::Texture* shieldTex = assets_.getTexture("shield_plant");
            if (shieldTex) {
                sf::Sprite shield(*shieldTex);
                shield.setPosition({cardBounds.left, cardBounds.top});
                shield.setScale({BoardPlantCardW / static_cast<float>(shieldTex->getSize().x),
                                BoardPlantCardH / static_cast<float>(shieldTex->getSize().y)});
                target.draw(shield);

                // 在护盾图标中央显示护甲数值（整体居中）
                {
                    const std::string armStr = std::to_string(plant.armor);
                    const sf::Font* armFont = assets_.getFont("stat_number");
                    if (armFont) {
                        sf::Text numText(sf::String::fromUtf8(armStr.begin(), armStr.end()), *armFont, 32);
                        sf::FloatRect tb = numText.getLocalBounds();
                        numText.setOrigin({tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f});
                        numText.setPosition({center.x - 3.f, center.y});
                        numText.setFillColor(sf::Color::White);
                        target.draw(numText);
                    }
                }
            }
        }

        // ===== 复仇菇：左下角显示攻击力（距底部5px，左边距10px） =====
        if (plant.type == PlantType::RevengeMushroom) {
            const sf::Font* atkFont = assets_.getFont("stat_number");
            if (atkFont) {
                const std::string atkStr = std::to_string(plant.attack);
                sf::Text atkText(sf::String::fromUtf8(atkStr.begin(), atkStr.end()), *atkFont, 18);
                atkText.setFillColor(sf::Color::Black);
                sf::FloatRect tb = atkText.getLocalBounds();
                atkText.setPosition({cardBounds.left + 28.f,
                                    cardBounds.top + cardBounds.height - 10.f - tb.height});
                target.draw(atkText);
            }
        }
        return;
    }

    if (plant.type == PlantType::Sunflower) {
        for (int i = 0; i < 8; ++i) {
            const float dx = (i % 2 == 0 ? 24.f : 17.f) * (i < 4 ? 1.f : -1.f);
            const float dy = (i < 2 || i > 5 ? -17.f : 17.f) * (i % 3 == 0 ? 1.f : 0.65f);
            sf::CircleShape petal(10.f);
            petal.setOrigin({10.f, 10.f});
            petal.setPosition({center.x + dx, center.y + dy});
            petal.setFillColor(sf::Color(246, 198, 64));
            target.draw(petal);
        }
    }

    sf::CircleShape body(plant.type == PlantType::WallNut ? 36.f : 31.f);
    body.setOrigin({body.getRadius(), body.getRadius()});
    body.setPosition(center);
    body.setFillColor(plant.type == PlantType::PotatoMine ? sf::Color(170, 120, 67) : plant.color);
    body.setOutlineColor(sf::Color(32, 52, 36));
    body.setOutlineThickness(3.f);
    if (plant.type == PlantType::WallNut) {
        body.setScale({0.9f, 1.14f});
    }
    target.draw(body);

    if (plant.type == PlantType::PeaShooter) {
        sf::CircleShape muzzle(11.f);
        muzzle.setOrigin({5.f, 11.f});
        muzzle.setPosition({center.x + 28.f, center.y - 2.f});
        muzzle.setFillColor(sf::Color(97, 160, 84));
        muzzle.setOutlineColor(sf::Color(34, 69, 37));
        muzzle.setOutlineThickness(2.f);
        target.draw(muzzle);
    }

    if (plant.type == PlantType::MelonPult) {
        sf::CircleShape melon(13.f);
        melon.setOrigin({13.f, 13.f});
        melon.setPosition({center.x + 22.f, center.y - 18.f});
        melon.setFillColor(sf::Color(64, 142, 72));
        melon.setOutlineColor(sf::Color(28, 86, 45));
        melon.setOutlineThickness(2.f);
        target.draw(melon);
    }

    if (plant.type == PlantType::IceShroom) {
        sf::CircleShape iceCap(20.f, 6);
        iceCap.setOrigin({20.f, 20.f});
        iceCap.setPosition({center.x, center.y - 16.f});
        iceCap.setFillColor(sf::Color(150, 225, 245, 210));
        iceCap.setOutlineColor(sf::Color(72, 136, 174));
        iceCap.setOutlineThickness(2.f);
        target.draw(iceCap);
    }

    if (plant.type == PlantType::PotatoMine) {
        drawLabel(target, "已长成", {center.x - 31.f, center.y + 28.f}, 13,
                  sf::Color(248, 232, 188));
    } else {
        drawLabel(target, plant.shortName, {center.x - 23.f, center.y - 12.f}, 17,
                  sf::Color(245, 241, 216));
    }
}

void BattleScene::drawPlantStats(sf::RenderTarget& target, const PlantUnit& plant, sf::Vector2f topLeft) const {
    const float hpRatio = plant.maxHealth > 0 ? static_cast<float>(plant.health) / plant.maxHealth : 0.f;

    sf::RectangleShape hpBack({86.f, 7.f});
    hpBack.setPosition(topLeft);
    hpBack.setFillColor(sf::Color(50, 44, 42));
    target.draw(hpBack);

    sf::RectangleShape hpFill({86.f * hpRatio, 7.f});
    hpFill.setPosition(topLeft);
    hpFill.setFillColor(sf::Color(211, 78, 76));
    target.draw(hpFill);

    drawLabel(target, "血" + std::to_string(plant.health) + "/" + std::to_string(plant.maxHealth),
              {topLeft.x, topLeft.y + 10.f}, 13, sf::Color(245, 221, 215), "stat_number");
    drawLabel(target, "攻" + std::to_string(plant.attack) + " 甲" + std::to_string(plant.armor),
              {topLeft.x, topLeft.y + 27.f}, 13, sf::Color(212, 228, 224), "stat_number");
}

void BattleScene::drawZombie(sf::RenderTarget& target, const ZombieUnit& zombie, sf::Vector2f center, float alpha) const {
    // 冻结状态下优先使用 coding 文件夹的冻结纹理
    // everFrozen：曾被冻结过，coding贴图持续到僵尸死亡
    const sf::Texture* texture = nullptr;
    if (zombie.everFrozen) {
        texture = frozenZombieTexture(zombie.type);
    }
    if (!texture) {
        texture = boardZombieTexture(zombie.type);
    }
    if (texture) {
        const sf::FloatRect cardBounds(center.x - BoardPlantCardW * 0.5f,
                                       center.y - BoardPlantCardH * 0.5f,
                                       BoardPlantCardW, BoardPlantCardH);
        const bool lightStatNumbers = zombie.type != ZombieType::Boss;
        drawTexturedCard(target, *texture, cardBounds, false, false, false,
                         zombie.health, -1, lightStatNumbers, alpha);

        // ===== 当有护甲时，在整个卡牌上覆盖护盾图标 =====
        if (zombie.armor > 0) {
            const sf::Texture* shieldTex = assets_.getTexture("shield_zombie");
            if (shieldTex) {
                sf::Sprite shield(*shieldTex);
                shield.setPosition({cardBounds.left, cardBounds.top});
                shield.setScale({BoardPlantCardW / static_cast<float>(shieldTex->getSize().x),
                                BoardPlantCardH / static_cast<float>(shieldTex->getSize().y)});
                target.draw(shield);

                // 在护盾图标中央显示护甲数值（整体居中，适配位数）
                const std::string armStr = std::to_string(zombie.armor);
                const sf::Font* armFont = assets_.getFont("stat_number");
                if (armFont) {
                    sf::Text numText(sf::String::fromUtf8(armStr.begin(), armStr.end()), *armFont, 32);
                    sf::FloatRect tb = numText.getLocalBounds();
                    numText.setOrigin({tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f});
                    numText.setPosition({center.x - 3.f, center.y});
                    numText.setFillColor(sf::Color::White);
                    target.draw(numText);
                }
            }
        }

        if (zombie.everFrozen || zombie.extraAttacks > 0) {
            sf::RectangleShape badge({48.f, 18.f});
            badge.setPosition({cardBounds.left + 8.f, cardBounds.top + 8.f});
            badge.setFillColor(sf::Color(18, 22, 24, 160));
            badge.setOutlineColor(sf::Color(210, 218, 220, 130));
            badge.setOutlineThickness(1.f);
            target.draw(badge);
            drawLabel(target, zombie.everFrozen ? "冻结" : "连击",
                      {badge.getPosition().x + 6.f, badge.getPosition().y + 1.f}, 12,
                      zombie.everFrozen ? sf::Color(174, 230, 246)
                                             : sf::Color(255, 218, 110));
        }

        // ===== Boss专属：卡牌左下角实时显示攻击力 =====
        // 位置：卡牌左下角，面板左下角锚点 = 卡牌左顶点向右10px、向上10px
        if (zombie.type == ZombieType::Boss) {
            const float atkPanelW = 44.f;
            const float atkPanelH = 38.f;
            // 面板左下角锚点
            const float anchorX = cardBounds.left + 10.f;
            const float anchorBottom = cardBounds.top + cardBounds.height - 10.f;
            const float atkPanelX = anchorX;
            const float atkPanelY = anchorBottom - atkPanelH;

            // 攻击力数字（仅黑色数字，无背景无文字标签）
            const std::string atkStr = std::to_string(zombie.attack);
            const sf::Font* font = assets_.getFont("stat_number");
            if (!font) font = assets_.getFont("default");
            if (font) {
                sf::Text atkLabel(sf::String::fromUtf8(atkStr.begin(), atkStr.end()), *font, 16);
                atkLabel.setStyle(sf::Text::Bold);
                atkLabel.setFillColor(sf::Color::Black);
                atkLabel.setOutlineThickness(0.f);
                sf::FloatRect tb = atkLabel.getLocalBounds();
                atkLabel.setOrigin({tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f});
                atkLabel.setPosition({atkPanelX + atkPanelW * 0.5f, atkPanelY + atkPanelH * 0.68f + 7.f});
                target.draw(atkLabel);
            }
        }
        return;
    }

    const float radius = zombie.type == ZombieType::Boss ? 40.f
                         : (zombie.type == ZombieType::Bucket ? 34.f : 32.f);
    sf::CircleShape body(radius);
    body.setOrigin({radius, radius});
    body.setPosition(center);
    body.setFillColor(zombie.everFrozen ? sf::Color(116, 188, 214) : zombie.color);
    body.setOutlineColor(sf::Color(46, 43, 41));
    body.setOutlineThickness(3.f);
    if (zombie.type == ZombieType::Ghost) {
        body.setScale({0.95f, 1.16f});
    } else if (zombie.type == ZombieType::Boss) {
        body.setScale({1.08f, 1.0f});
    }
    target.draw(body);

    if (zombie.type == ZombieType::PoleVault) {
        sf::RectangleShape pole({5.f, 78.f});
        pole.setOrigin({2.5f, 39.f});
        pole.setPosition({center.x + 38.f, center.y - 2.f});
        pole.setRotation(-14.f);
        pole.setFillColor(sf::Color(116, 72, 44));
        target.draw(pole);
    }

    if (zombie.type == ZombieType::Bucket) {
        sf::RectangleShape bucket({46.f, 22.f});
        bucket.setOrigin({23.f, 11.f});
        bucket.setPosition({center.x, center.y - 30.f});
        bucket.setFillColor(sf::Color(176, 184, 184));
        bucket.setOutlineColor(sf::Color(64, 68, 68));
        bucket.setOutlineThickness(2.f);
        target.draw(bucket);
    }

    if (zombie.type == ZombieType::Boss) {
        sf::CircleShape crown(10.f, 3);
        crown.setOrigin({10.f, 10.f});
        crown.setPosition({center.x, center.y - 42.f});
        crown.setFillColor(sf::Color(223, 177, 68));
        crown.setOutlineColor(sf::Color(76, 48, 68));
        crown.setOutlineThickness(2.f);
        target.draw(crown);
    }

    sf::CircleShape eye(4.f);
    eye.setFillColor(sf::Color(30, 34, 29));
    eye.setPosition({center.x - 10.f, center.y - 8.f});
    target.draw(eye);
    eye.setPosition({center.x + 9.f, center.y - 8.f});
    target.draw(eye);

    if (zombie.type == ZombieType::Pea) {
        sf::CircleShape pea(9.f);
        pea.setOrigin({9.f, 9.f});
        pea.setPosition({center.x - 28.f, center.y + 2.f});
        pea.setFillColor(sf::Color(94, 150, 82));
        pea.setOutlineColor(sf::Color(38, 64, 38));
        pea.setOutlineThickness(2.f);
        target.draw(pea);
    }

    drawLabel(target, zombie.everFrozen ? "冻结" : zombie.shortName,
              {center.x - 22.f, center.y + 25.f}, 17,
              sf::Color(244, 236, 214));
}

void BattleScene::drawZombieStats(sf::RenderTarget& target, const ZombieUnit& zombie, sf::Vector2f topLeft) const {
    const float hpRatio = zombie.maxHealth > 0 ? static_cast<float>(zombie.health) / zombie.maxHealth : 0.f;

    sf::RectangleShape hpBack({86.f, 7.f});
    hpBack.setPosition(topLeft);
    hpBack.setFillColor(sf::Color(50, 44, 42));
    target.draw(hpBack);

    sf::RectangleShape hpFill({86.f * hpRatio, 7.f});
    hpFill.setPosition(topLeft);
    hpFill.setFillColor(sf::Color(165, 70, 68));
    target.draw(hpFill);

    drawLabel(target, "血" + std::to_string(zombie.health) + "/" + std::to_string(zombie.maxHealth),
              {topLeft.x, topLeft.y + 10.f}, 13, sf::Color(246, 218, 212), "stat_number");
    drawLabel(target, "攻" + std::to_string(zombie.attack) + " 距" + std::to_string(zombie.range),
              {topLeft.x, topLeft.y + 27.f}, 13, sf::Color(232, 216, 198), "stat_number");
    if (zombie.armor > 0) {
        drawLabel(target, "甲" + std::to_string(zombie.armor), {topLeft.x + 56.f, topLeft.y + 27.f},
                  13, sf::Color(207, 220, 224), "stat_number");
    }
    if (zombie.everFrozen) {
        drawLabel(target, "冻", {topLeft.x + 72.f, topLeft.y + 27.f}, 13,
                  sf::Color(174, 230, 246));
    }
    if (zombie.extraAttacks > 0) {
        drawLabel(target, "连", {topLeft.x + 72.f, topLeft.y + 10.f}, 13,
                  sf::Color(255, 218, 110));
    }
}

void BattleScene::drawHud(sf::RenderTarget& target) const {
    // === 全局生命值（往下15px，y=23）===
    const sf::Texture* brainTex = assets_.getTexture("brain_hp");
    if (brainTex) {
        constexpr float BrainW = 180.f;
        constexpr float BrainH = BrainW * (138.f / 529.f);
        sf::Sprite brain(*brainTex);
        brain.setPosition({20.f, 23.f});
        brain.setScale(BrainW / static_cast<float>(brainTex->getSize().x),
                       BrainH / static_cast<float>(brainTex->getSize().y));
        target.draw(brain);
        drawLabel(target, std::to_string(life_),
                  {84.f, 20.f}, 40, sf::Color::White);
    }

    // === 全局阳光统计（左端对齐生命值图标，间距20px）===
    const sf::Texture* sunTex = assets_.getTexture("sunshine_total");
    if (sunTex) {
        constexpr float SunH = 47.f;  // 与生命值图标同高
        const float SunW = SunH * sunTex->getSize().x / sunTex->getSize().y;
        sf::Sprite sun(*sunTex);
        // 左端对齐brain_hp(20, 23)，下方间距20px → y = 23 + 47 + 20 = 90
        sun.setPosition({20.f, 90.f});
        sun.setScale(SunW / static_cast<float>(sunTex->getSize().x),
                     SunH / static_cast<float>(sunTex->getSize().y));
        target.draw(sun);
        drawLabel(target, std::to_string(sun_),
                  {20.f + SunW * 0.38f + 0.f, 90.f + SunH * 0.1f - 4.f}, 38, sf::Color::White);
    }

    // === 消息面板（已移除）===

    // 圆角阴影辅助函数
    auto drawRoundedShadow = [&target](float x, float y, float w, float h, float r, sf::Color color) {
        // 四个圆角
        sf::CircleShape corner(r);
        corner.setFillColor(color);
        corner.setPosition(x, y);                       target.draw(corner);
        corner.setPosition(x + w - 2.f*r, y);           target.draw(corner);
        corner.setPosition(x, y + h - 2.f*r);           target.draw(corner);
        corner.setPosition(x + w - 2.f*r, y + h - 2.f*r); target.draw(corner);
        // 填充矩形
        sf::RectangleShape rect;
        rect.setFillColor(color);
        rect.setSize({w - 2.f*r, r});   rect.setPosition(x + r, y);               target.draw(rect);
        rect.setSize({w - 2.f*r, r});   rect.setPosition(x + r, y + h - r);       target.draw(rect);
        rect.setSize({r, h - 2.f*r});   rect.setPosition(x, y + r);               target.draw(rect);
        rect.setSize({r, h - 2.f*r});   rect.setPosition(x + w - r, y + r);       target.draw(rect);
        rect.setSize({w - 2.f*r, h - 2.f*r}); rect.setPosition(x + r, y + r);     target.draw(rect);
    };

    // === 结束回合按钮（动画期间隐藏） ===
    const sf::Texture* endTurnTex = assets_.getTexture("end_turn_btn");
    if (endTurnTex && turnPhase_ == TurnPhase::Idle) {
        const float btnW = ButtonH * endTurnTex->getSize().x / endTurnTex->getSize().y;
        sf::Sprite endBtn(*endTurnTex);
        endBtn.setPosition({EndTurnBtnX, EndTurnBtnY});
        endBtn.setScale(ButtonH / endTurnTex->getSize().y, ButtonH / endTurnTex->getSize().y);
        // 悬停高亮和阴影
        if (hoverEndTurn_ && !isBattleLost()) {
            drawRoundedShadow(EndTurnBtnX + 3.f, EndTurnBtnY + 3.f,
                              btnW + 4.f, ButtonH + 4.f, 14.f,
                              sf::Color(0, 0, 0, 100));
            // 高亮
            endBtn.setColor(sf::Color(255, 255, 200, 255));
        }
        target.draw(endBtn);
    }

    // === 退出游戏按钮（使用素材，1232, 35）===
    const sf::Texture* exitTex = assets_.getTexture("exit_btn");
    if (exitTex) {
        const float btnW = ButtonH * exitTex->getSize().x / exitTex->getSize().y;
        sf::Sprite exitBtn(*exitTex);
        exitBtn.setPosition({ExitBtnX, ExitBtnY});
        exitBtn.setScale(ButtonH / exitTex->getSize().y, ButtonH / exitTex->getSize().y);
        if (hoverExit_) {
            drawRoundedShadow(ExitBtnX + 3.f, ExitBtnY + 3.f,
                              btnW + 4.f, ButtonH + 4.f, 14.f,
                              sf::Color(0, 0, 0, 100));
            // 高亮
            exitBtn.setColor(sf::Color(255, 255, 200, 255));
        }
        target.draw(exitBtn);
    }

    // === 抽牌堆图标（左下角 20, 700）===
    const sf::Texture* drawPileTex = assets_.getTexture("draw_pile");
    const sf::Font* statFont = assets_.getFont("default");
    if (drawPileTex) {
        const float scale = PileIconH / drawPileTex->getSize().y;
        const float iconW = drawPileTex->getSize().x * scale;
        sf::Sprite drawPileSprite(*drawPileTex);
        drawPileSprite.setPosition({DrawPileX, DrawPileY});
        drawPileSprite.setScale(scale, scale);
        target.draw(drawPileSprite);

        // 数量标注（右下角，黑色+白色描边）
        if (statFont) {
            const std::string countStr = std::to_string(deck_.drawPile().size());
            sf::Text countText(sf::String::fromUtf8(countStr.begin(), countStr.end()), *statFont, 58);
            countText.setFillColor(sf::Color::Black);
            countText.setOutlineColor(sf::Color::White);
            countText.setOutlineThickness(2.f);
            sf::FloatRect tb = countText.getLocalBounds();
            countText.setOrigin({tb.left + tb.width, tb.top + tb.height});
            countText.setPosition({DrawPileX + iconW + 6.f, DrawPileY + PileIconH - 2.f});
            target.draw(countText);
        }
    }

    // === 弃牌堆图标（右下角，右边界距20px，top=700）===
    const sf::Texture* discardPileTex = assets_.getTexture("discard_pile");
    if (discardPileTex) {
        const float scale = PileIconH / discardPileTex->getSize().y;
        const float iconW = discardPileTex->getSize().x * scale;
        const float discX = DiscardPileRightX - iconW;
        sf::Sprite discardPileSprite(*discardPileTex);
        discardPileSprite.setPosition({discX, DiscardPileY});
        discardPileSprite.setScale(scale, scale);
        target.draw(discardPileSprite);

        // 数量标注（右下角，黑色+白色描边）
        if (statFont) {
            const std::string countStr = std::to_string(deck_.discardPile().size());
            sf::Text countText(sf::String::fromUtf8(countStr.begin(), countStr.end()), *statFont, 58);
            countText.setFillColor(sf::Color::Black);
            countText.setOutlineColor(sf::Color::White);
            countText.setOutlineThickness(2.f);
            sf::FloatRect tb = countText.getLocalBounds();
            countText.setOrigin({tb.left + tb.width, tb.top + tb.height});
            countText.setPosition({discX + iconW + 6.f, DiscardPileY + PileIconH - 2.f});
            target.draw(countText);
        }
    }

}

void BattleScene::updateSpawnPreview() {
    // 预告僵尸已直接放入zombies_[col=4]作为真实实体，
    // 渲染由drawUnits()统一处理（第5列僵尸使用半透明幽灵风格）。
    // 此函数保留为空，不再需要单独维护previewZombies_数组。
}

void BattleScene::drawSpawnPreview(sf::RenderTarget& target) const {
    // 预告僵尸已直接放入zombies_[col=4]作为真实实体，
    // 渲染由drawUnits()统一处理（第5列僵尸使用半透明幽灵风格）。
    // 此函数保留为空，不再需要单独绘制预览。
}

void BattleScene::drawHand(sf::RenderTarget& target) const {
    // === 卡牌栏背景（固定5张宽度，等比缩放，卡牌垂直居中） ===
    constexpr float bgPadX = 49.5f;  // 45 * HandScale
    constexpr float MaxHandSize = 5.f;
    constexpr float handCardsW = CardW * MaxHandSize + CardGap * (MaxHandSize - 1.f);
    constexpr float bgTargetW = handCardsW + bgPadX * 2.f;
    constexpr float bgX = (1280.f - bgTargetW) * 0.5f;

    const sf::Texture* cardBarTex = assets_.getTexture("card_bg");
    if (cardBarTex) {
        const float scale = bgTargetW / cardBarTex->getSize().x;
        const float barH = cardBarTex->getSize().y * scale;
        const float bgY = HandY - (barH - CardH) * 0.5f;  // 卡牌在背景中垂直居中
        sf::Sprite cardBar(*cardBarTex);
        cardBar.setPosition({bgX, bgY});
        cardBar.setScale(scale, scale);
        target.draw(cardBar);
    }

    for (int i = 0; i < static_cast<int>(hand_.size()); ++i) {
        const auto& card = hand_[static_cast<std::size_t>(i)];
        const sf::FloatRect cb = cardBounds(i);
        const bool selected = i == selectedCard_;
        const bool disabled = sun_ < card.cost || card.dissolving;
        const bool ghost = draggingCard_ && i == draggedCard_;
        drawCard(target, card, cb, selected, disabled, ghost, card.dissolveAlpha);
    }
}

void BattleScene::drawHoverTip(sf::RenderTarget& target) const {
    const sf::Font* font = assets_.getFont("default");
    if (!font) return;

    // ===== 手牌悬停提示 =====
    if (hoveredCard_ >= 0 && hoveredCard_ < static_cast<int>(hand_.size()) && !draggingCard_) {
        const auto& card = hand_[static_cast<std::size_t>(hoveredCard_)];
        sf::FloatRect bounds = cardBounds(hoveredCard_);
        CardTooltip::drawCardTooltip(target, *font, card.name, card.description, bounds, LogicalWidth, LogicalHeight);
    }

    // ===== 植物悬停提示（覆盖所有非预览列，植物可能被置换到僵尸区域） =====
    if (hoveredCell_.x >= 0 && hoveredCell_.x < Cols - 1 &&
        hoveredCell_.y >= 0 && hoveredCell_.y < Rows && !draggingCard_)
    {
        const int index = hoveredCell_.y * Cols + hoveredCell_.x;
        const PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
        if (plant.occupied) {
            const float cx = GridX + static_cast<float>(hoveredCell_.x) * CellWidth + CellWidth * 0.5f;
            const float cy = GridY + static_cast<float>(hoveredCell_.y) * CellHeight + CellHeight * 0.5f;
            sf::FloatRect bounds({cx - BoardPlantCardW * 0.5f, cy - BoardPlantCardH * 0.5f, BoardPlantCardW, BoardPlantCardH});
            CardTooltip::drawCardTooltip(target, *font, plant.name, CardTooltip::getCardDescription(plant.cardId), bounds, LogicalWidth, LogicalHeight);
        }
    }

    // ===== 僵尸悬停提示（覆盖所有列，包含第5列预告僵尸） =====
    if (hoveredCell_.x >= 0 && hoveredCell_.x < Cols &&
        hoveredCell_.y >= 0 && hoveredCell_.y < Rows && !draggingCard_)
    {
        const int index = hoveredCell_.y * Cols + hoveredCell_.x;
        const ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
        if (zombie.occupied) {
            const float cx = GridX + static_cast<float>(hoveredCell_.x) * CellWidth + CellWidth * 0.5f;
            const float cy = GridY + static_cast<float>(hoveredCell_.y) * CellHeight + CellHeight * 0.5f;
            sf::FloatRect bounds({cx - BoardPlantCardW * 0.5f, cy - BoardPlantCardH * 0.5f, BoardPlantCardW, BoardPlantCardH});
            CardTooltip::drawCardTooltip(target, *font, zombie.name, zombie.description, bounds, LogicalWidth, LogicalHeight);
        }
    }
}

void BattleScene::drawCard(sf::RenderTarget& target, const HandCard& card, sf::FloatRect bounds,
                           bool selected, bool disabled, bool ghost, float alpha) const {
    if (card.kind == CardKind::Plant) {
        const sf::Texture* texture = plantCardTexture(card.id);
        if (texture) {
            drawTexturedCard(target, *texture, bounds, selected, disabled, ghost, -1, -1, false, alpha);
            return;
        }
    }

    if (card.kind == CardKind::Skill) {
        const sf::Texture* texture = skillCardTexture(card.id);
        if (texture) {
            drawTexturedCard(target, *texture, bounds, selected, disabled, ghost, -1, -1, false, alpha);
            return;
        }
    }

    sf::RectangleShape shape({bounds.width, bounds.height});
    shape.setPosition({bounds.left, bounds.top});
    sf::Color fill = card.color;
    if (disabled) {
        fill = sf::Color(fill.r / 2, fill.g / 2, fill.b / 2, 210);
    }
    if (ghost) {
        fill.a = 90;
    }
    shape.setFillColor(fill);
    shape.setOutlineColor(selected ? sf::Color(255, 230, 92) : sf::Color(224, 210, 144));
    shape.setOutlineThickness(selected ? 4.f : 2.f);
    target.draw(shape);

    const bool compact = bounds.height < 100.f;
    const float bandHeight = compact ? 18.f : 24.f;
    sf::RectangleShape typeBand({bounds.width, bandHeight});
    typeBand.setPosition({bounds.left, bounds.top});
    typeBand.setFillColor(card.kind == CardKind::Plant ? sf::Color(42, 85, 50) : sf::Color(54, 60, 105));
    target.draw(typeBand);
    drawLabel(target, card.kind == CardKind::Plant ? "植物" : "技能",
              {bounds.left + 34.f, bounds.top + 2.f}, compact ? 11 : 14, sf::Color(240, 238, 218));

    const float costRadius = compact ? 12.f : 16.f;
    sf::CircleShape cost(costRadius);
    cost.setPosition({bounds.left + 8.f, bounds.top + bandHeight + 7.f});
    cost.setFillColor(sf::Color(247, 205, 78));
    cost.setOutlineColor(sf::Color(70, 55, 24));
    cost.setOutlineThickness(2.f);
    target.draw(cost);

    drawLabel(target, std::to_string(card.cost),
              {bounds.left + (compact ? 16.f : 19.f), bounds.top + bandHeight + 7.f},
              compact ? 13 : 16,
              sf::Color(49, 39, 21));
    drawLabel(target, card.name, {bounds.left + 38.f, bounds.top + bandHeight + 10.f},
              compact ? 13 : 18,
              sf::Color(245, 241, 216));
    drawLabel(target, card.description,
              {bounds.left + 8.f, bounds.top + bounds.height - (compact ? 20.f : 34.f)},
              compact ? 9 : 13,
              sf::Color(224, 226, 204));
}

void BattleScene::drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
                                   sf::FloatRect bounds, bool selected, bool disabled,
                                   bool ghost, int health, int attack,
                                   bool lightStatNumbers, float alpha,
                                   float hpOffsetX, float hpOffsetY) const {
    sf::Sprite sprite(texture);
    const sf::Vector2u textureSize = texture.getSize();
    sprite.setPosition({bounds.left, bounds.top});
    sprite.setScale(bounds.width / static_cast<float>(textureSize.x),
                    bounds.height / static_cast<float>(textureSize.y));
    if (ghost) {
        sprite.setColor(sf::Color(255, 255, 255, 104));
    }
    if (alpha < 1.0f) {
        sf::Color c = sprite.getColor();
        c.a = static_cast<sf::Uint8>(static_cast<float>(c.a) * alpha);
        sprite.setColor(c);
    }
    target.draw(sprite);

    if (disabled) {
        sf::RectangleShape shade({bounds.width, bounds.height});
        shade.setPosition({bounds.left, bounds.top});
        shade.setFillColor(sf::Color(18, 20, 18, 118));
        target.draw(shade);
    }

    const sf::Font* font = assets_.getFont("stat_number");
    if (!font) font = assets_.getFont("default");
    if (font) {
        const auto drawStatNumber = [&](int value, sf::Vector2f center,
                                        float maxWidthRatio, float maxHeightRatio) {
            if (value < 0) {
                return;
            }
            const std::string text = std::to_string(value);
            const float maxWidth = bounds.width * maxWidthRatio;
            const float maxHeight = bounds.height * maxHeightRatio;
            unsigned size = static_cast<unsigned>(
                std::max(9.f, std::min(21.f, bounds.height * 0.205f)));

            sf::Text label(sf::String::fromUtf8(text.begin(), text.end()), *font, size);
            label.setStyle(sf::Text::Bold);
            sf::FloatRect textBounds = label.getLocalBounds();
            while (size > 8 &&
                   (textBounds.width > maxWidth || textBounds.height > maxHeight)) {
                --size;
                label.setCharacterSize(size);
                textBounds = label.getLocalBounds();
            }

            label.setOrigin({textBounds.left + textBounds.width * 0.5f,
                             textBounds.top + textBounds.height * 0.5f});
            label.setPosition(center);
            label.setFillColor(lightStatNumbers ? sf::Color(246, 238, 232)
                                                : sf::Color(18, 10, 6));
            if (lightStatNumbers) {
                label.setOutlineColor(sf::Color(65, 24, 18, 210));
                label.setOutlineThickness(std::max(1.f, bounds.height * 0.012f));
            }
            target.draw(label);
        };

        drawStatNumber(attack, {bounds.left + bounds.width * 0.188f,
                                bounds.top + bounds.height * 0.842f},
                       0.145f, 0.205f);
        drawStatNumber(health, {bounds.left + bounds.width * 0.875f + hpOffsetX,
                                bounds.top + bounds.height * 0.815f + hpOffsetY},
                       0.14f, 0.195f);
    }

    if (selected) {
        sf::RectangleShape frame({bounds.width, bounds.height});
        frame.setPosition({bounds.left, bounds.top});
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(sf::Color(255, 236, 92));
        frame.setOutlineThickness(4.f);
        target.draw(frame);
    }
}

void BattleScene::drawDragPreview(sf::RenderTarget& target) const {
    if (!draggingCard_ || draggedCard_ < 0 || draggedCard_ >= static_cast<int>(hand_.size())) {
        return;
    }

    const sf::FloatRect bounds(mousePosition_.x - CardW * 0.5f, mousePosition_.y - CardH * 0.5f,
                               CardW, CardH);
    drawCard(target, hand_[static_cast<std::size_t>(draggedCard_)], bounds, true, false, false);
}

void BattleScene::drawLabel(sf::RenderTarget& target, const std::string& text, sf::Vector2f position,
                            unsigned size, sf::Color color, const std::string& fontId) const {
    const sf::Font* font = assets_.getFont(fontId);
    if (!font) {
        return;
    }

    sf::String content = sf::String::fromUtf8(text.begin(), text.end());
    sf::Text label(content, *font, size);
    label.setPosition(position);
    label.setFillColor(color);
    target.draw(label);
}

// ===== 爆炸动画 =====

void BattleScene::startPotatoMineExplosion(int row, int col) {
    const float cellX = GridX + col * CellWidth + CellWidth * 0.5f;
    const float cellY = GridY + row * CellHeight + CellHeight * 0.5f;
    ExplosionAnimation anim;
    anim.position = {cellX, cellY};
    anim.duration = 1.0f;  // 停留1秒
    explosions_.push_back(anim);
}

void BattleScene::startCherryBombExplosion(int row, int col) {
    // 樱桃炸弹：在 3x3 范围内每个格子都播放独立爆炸动画
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            const int r = row + dr;
            const int c = col + dc;
            if (r < 0 || r >= Rows || c < 0 || c >= Cols) continue;
            CherryBombAnim anim;
            anim.position = {
                GridX + c * CellWidth + CellWidth / 2.f,
                GridY + r * CellHeight + CellHeight / 2.f
            };
            anim.elapsed = 0.f;
            anim.duration = 1.1f;  // 11帧 × 0.1秒
            cherryExplosions_.push_back(anim);
        }
    }
}

void BattleScene::updateCherryBombExplosion(float dt) {
    for (auto& anim : cherryExplosions_) {
        anim.elapsed += dt;
    }
    cherryExplosions_.erase(
        std::remove_if(cherryExplosions_.begin(), cherryExplosions_.end(),
                       [](const CherryBombAnim& a) { return a.elapsed >= a.duration; }),
        cherryExplosions_.end());
}

void BattleScene::drawCherryBombExplosions(sf::RenderTarget& target) const {
    if (cherryExplosions_.empty() || boomFrames_.empty()) return;
    const int frameCount = static_cast<int>(boomFrames_.size());
    const float frameDuration = 0.1f;  // 每帧0.1秒
    const float scale = 1.2f;

    for (const auto& anim : cherryExplosions_) {
        // 计算当前帧索引
        int frameIdx = static_cast<int>(anim.elapsed / frameDuration);
        if (frameIdx >= frameCount) frameIdx = frameCount - 1;

        sf::Sprite sprite(boomFrames_[static_cast<std::size_t>(frameIdx)]);
        const sf::Vector2u texSize = boomFrames_[static_cast<std::size_t>(frameIdx)].getSize();
        sprite.setOrigin({texSize.x / 2.f, texSize.y / 2.f});
        sprite.setScale({scale, scale});

        // 渐入渐出
        float alpha = 1.0f;
        const float fadeIn = 0.1f;
        const float fadeOut = 0.2f;
        if (anim.elapsed < fadeIn) {
            alpha = anim.elapsed / fadeIn;
        } else if (anim.elapsed > anim.duration - fadeOut) {
            alpha = (anim.duration - anim.elapsed) / fadeOut;
        }
        sprite.setPosition(anim.position);
        sprite.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)));
        target.draw(sprite);
    }
}

void BattleScene::updateExplosionAnimation(float dt) {
    for (auto& anim : explosions_) {
        anim.elapsed += dt;
    }
    // 移除已结束的
    explosions_.erase(
        std::remove_if(explosions_.begin(), explosions_.end(),
                       [](const ExplosionAnimation& a) { return a.elapsed >= a.duration; }),
        explosions_.end());
}

void BattleScene::drawExplosionAnimations(sf::RenderTarget& target) const {
    if (explosions_.empty()) return;
    sf::Sprite sprite(explosionTexture_);
    const sf::Vector2u texSize = explosionTexture_.getSize();
    const float scale = 1.2f;  // 放大一点
    sprite.setOrigin({texSize.x / 2.f, texSize.y / 2.f});
    sprite.setScale({scale, scale});
    for (const auto& anim : explosions_) {
        // 渐入渐出效果
        float alpha = 1.0f;
        const float fadeIn = 0.1f;
        const float fadeOut = 0.2f;
        if (anim.elapsed < fadeIn) {
            alpha = anim.elapsed / fadeIn;
        } else if (anim.elapsed > anim.duration - fadeOut) {
            alpha = (anim.duration - anim.elapsed) / fadeOut;
        }
        sprite.setPosition(anim.position);
        sprite.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)));
        target.draw(sprite);
    }
}

// =====================================================================
// ===== 碰撞冲刺动画 & 伤害浮字系统 =====
// =====================================================================

// 获取某个格子（线性索引）的屏幕中心坐标
sf::Vector2f BattleScene::cellCenter(int index) const {
    const int row = index / Cols;
    const int col = index % Cols;
    return {
        GridX + static_cast<float>(col) * CellWidth + CellWidth * 0.5f,
        GridY + static_cast<float>(row) * CellHeight + CellHeight * 0.5f
    };
}

// 将一个"僵尸冲向植物"动画加入队列
void BattleScene::queueZombieChargeAttack(int zombieIndex, int plantIndex, int damage) {
    ChargeAnimation anim;
    anim.isZombie = true;
    anim.attackerIndex = zombieIndex;
    anim.targetIndex = plantIndex;
    anim.basePos = cellCenter(zombieIndex);
    anim.targetPos = cellCenter(plantIndex);
    // 回位目标：僵尸原位置前一格（向右，即col+1 = 僵尸原col，因为僵尸从右往左移，这里动画表现是撞完回到原格）
    anim.returnPos = anim.basePos;
    anim.elapsed = 0.f;
    anim.duration = 0.75f;
    anim.damageAmount = damage;
    anim.damageApplied = false;
    chargeAnims_.push_back(anim);
}

// 将一个"植物冲向僵尸"动画加入队列
void BattleScene::queuePlantChargeAttack(int plantIndex, int zombieIndex, int damage) {
    ChargeAnimation anim;
    anim.isZombie = false;
    anim.attackerIndex = plantIndex;
    anim.targetIndex = zombieIndex;
    anim.basePos = cellCenter(plantIndex);
    anim.targetPos = cellCenter(zombieIndex);
    anim.returnPos = anim.basePos;
    anim.elapsed = 0.f;
    anim.duration = 0.75f;
    anim.damageAmount = damage;
    anim.damageApplied = false;
    chargeAnims_.push_back(anim);
}

// 将一个"连击冲刺动画"加入队列（幽灵僵尸赋予连击后的两击动画）
void BattleScene::queueComboChargeAttack(int zombieIndex, int plantIndex, int damage) {
    ComboChargeAnim anim;
    anim.attackerIndex = zombieIndex;
    anim.targetIndex = plantIndex;
    anim.basePos = cellCenter(zombieIndex);
    anim.targetPos = cellCenter(plantIndex);
    anim.elapsed = 0.f;
    anim.duration = 1.5f;
    anim.damageAmount = damage;
    anim.firstDamageApplied = false;
    anim.secondDamageApplied = false;
    comboChargeAnims_.push_back(anim);
}

// 每帧更新所有战斗动画（冲刺+浮字+连击），动画全部结束后推进队列
void BattleScene::updateBattleAnimations(float dt) {
    // （伤害浮字已在 update() 主循环中统一更新）

    // 更新冲刺动画
    bool anyActive = false;
    for (auto& anim : chargeAnims_) {
        if (anim.elapsed >= anim.duration) continue;
        anyActive = true;
        anim.elapsed += dt;

        // 在动画进行到一半时执行伤害计算（撞上去的瞬间）
        const float halfTime = anim.duration * 0.42f;
        if (!anim.damageApplied && anim.elapsed >= halfTime) {
            applyChargeAnimDamage(anim);
        }
    }

    // 更新连击冲刺动画
    for (auto& anim : comboChargeAnims_) {
        if (anim.elapsed >= anim.duration) continue;
        anyActive = true;
        anim.elapsed += dt;

        const float t = anim.elapsed / anim.duration;
        // 第一击在 25% 时触发伤害
        if (!anim.firstDamageApplied && t >= 0.22f) {
            applyComboChargeDamage(anim, 1);
        }
        // 第二击在 60% 时触发伤害
        if (!anim.secondDamageApplied && t >= 0.57f) {
            applyComboChargeDamage(anim, 2);
        }
    }

    // 清除已完成的冲刺动画
    chargeAnims_.erase(
        std::remove_if(chargeAnims_.begin(), chargeAnims_.end(),
                       [](const ChargeAnimation& a) { return a.elapsed >= a.duration; }),
        chargeAnims_.end());

    // 清除已完成的连击动画
    comboChargeAnims_.erase(
        std::remove_if(comboChargeAnims_.begin(), comboChargeAnims_.end(),
                       [](const ComboChargeAnim& a) { return a.elapsed >= a.duration; }),
        comboChargeAnims_.end());

    // 如果所有冲刺动画都完成了，推进战斗队列
    if (!anyActive && battleAnimRunning_) {
        battleAnimRunning_ = false;
        runNextBattleAction();
    }
}

// 执行冲刺动画的伤害结算（动画中途触发）
void BattleScene::applyChargeAnimDamage(ChargeAnimation& anim) {
    anim.damageApplied = true;

    if (anim.isZombie) {
        // 僵尸攻击植物
        const int zombieIdx = anim.attackerIndex;
        const int plantIdx = anim.targetIndex;
        if (!zombies_[static_cast<std::size_t>(zombieIdx)].occupied) return;
        if (!plants_[static_cast<std::size_t>(plantIdx)].occupied) return;

        const int dmg = anim.damageAmount;
        // 在植物卡牌上方显示伤害浮字
        sf::Vector2f plantPos = cellCenter(plantIdx);
        DamageNumber dn;
        dn.text = "-" + std::to_string(dmg);
        dn.position = { plantPos.x - 20.f, plantPos.y - BoardPlantCardH * 0.5f - 36.f };
        dn.color = sf::Color(255, 70, 70);
        dn.elapsed = 0.f;
        dn.duration = 0.75f;
        damageNumbers_.push_back(dn);

        // 土豆雷特殊处理
        PlantUnit& plant = plants_[static_cast<std::size_t>(plantIdx)];
        if (plant.type == PlantType::PotatoMine) {
            if (!plant.mature) {
                // 未成熟：直接死亡，不爆炸
                plant.dissolving = true;
                plant.dissolveAlpha = 1.0f;
                plant.occupied = false;
            } else {
                const int mineDamage = plant.attack;
                const int plantRow = plantIdx / Cols;
                const int plantCol = plantIdx % Cols;
                startPotatoMineExplosion(plantRow, plantCol);
                plant.dissolving = true;
                plant.dissolveAlpha = 1.0f;
                plant.occupied = false;
                damageZombieAt(zombieIdx, mineDamage);
            }
        } else {
            damagePlantAt(plantIdx, dmg);
        }
    } else {
        // 植物攻击僵尸
        const int plantIdx = anim.attackerIndex;
        const int zombieIdx = anim.targetIndex;
        if (!plants_[static_cast<std::size_t>(plantIdx)].occupied) return;

        const int dmg = anim.damageAmount;

        // 实际扣血：检查攻击者是西瓜投手还是豌豆射手
        const PlantUnit& attackerPlant = plants_[static_cast<std::size_t>(plantIdx)];
        if (attackerPlant.type == PlantType::MelonPult) {
            // 西瓜投手：3×3 范围伤害
            const int centerRow = zombieIdx / Cols;
            const int centerCol = zombieIdx % Cols;

            // 先为飞溅范围内所有僵尸创建伤害浮字（必须在扣血之前，否则僵尸死亡后 occupied=false 会导致浮字被跳过）
            for (int row = centerRow - 1; row <= centerRow + 1; ++row) {
                if (row < 0 || row >= Rows) continue;
                for (int col = centerCol - 1; col <= centerCol + 1; ++col) {
                    if (col < 0 || col >= Cols) continue;
                    const int idx = row * Cols + col;
                    if (!zombies_[static_cast<std::size_t>(idx)].occupied) continue;
                    sf::Vector2f pos = cellCenter(idx);
                    DamageNumber dn;
                    dn.text = "-" + std::to_string(dmg);
                    dn.position = { pos.x - 20.f, pos.y - BoardPlantCardH * 0.5f - 36.f };
                    dn.color = sf::Color(100, 220, 255);
                    dn.elapsed = 0.f;
                    dn.duration = 0.75f;
                    damageNumbers_.push_back(dn);
                }
            }

            // 即使目标僵尸已被其他攻击击杀，西瓜仍落在该位置并产生溅射伤害
            damageZombiesInArea(zombieIdx / Cols, zombieIdx % Cols, dmg);

            // 创建圆形飞溅特效（以目标僵尸格为中心）
            SplashEffect splash;
            splash.center = cellCenter(zombieIdx);
            splash.elapsed = 0.f;
            splashEffects_.push_back(splash);
        } else {
            // 豌豆射手：单点伤害（需目标存活）
            if (!zombies_[static_cast<std::size_t>(zombieIdx)].occupied) return;

            sf::Vector2f zombiePos = cellCenter(zombieIdx);
            DamageNumber dn;
            dn.text = "-" + std::to_string(dmg);
            dn.position = { zombiePos.x - 20.f, zombiePos.y - BoardPlantCardH * 0.5f - 36.f };
            dn.color = sf::Color(100, 220, 255);
            dn.elapsed = 0.f;
            dn.duration = 0.75f;
            damageNumbers_.push_back(dn);

            damageZombieAt(zombieIdx, dmg);
        }
    }
}

// Boss受伤后上下换行：在植物攻击结算完成后、回合结束前执行
// 规则：第一行只能到第二行，第三行只能到第二行，第二行随机到第一行或第三行
// 只改变行，不改变列。若目标位置已有僵尸或植物则置换
void BattleScene::bossRowSwap(int zombieIndex) {
    const int row = zombieIndex / Cols;
    const int col = zombieIndex % Cols;

    // 确定候选目标行（所有有效行）
    std::vector<int> candidateRows;
    if (row == 0) {
        candidateRows.push_back(1);
    } else if (row == Rows - 1) {
        candidateRows.push_back(Rows - 2);
    } else {
        if (row - 1 >= 0) candidateRows.push_back(row - 1);
        if (row + 1 < Rows) candidateRows.push_back(row + 1);
    }

    if (candidateRows.empty()) return;

    // 随机打乱候选行顺序，依次尝试直到找到合法目标位置
    std::shuffle(candidateRows.begin(), candidateRows.end(), rng_);

    for (const int targetRow : candidateRows) {
        const int targetIdx = targetRow * Cols + col;

        // 目标格子有僵尸：交换两个僵尸的位置
        if (zombies_[static_cast<std::size_t>(targetIdx)].occupied) {
            ZombieUnit swapZombie = std::move(zombies_[static_cast<std::size_t>(targetIdx)]);
            zombies_[static_cast<std::size_t>(targetIdx)] = std::move(zombies_[static_cast<std::size_t>(zombieIndex)]);
            zombies_[static_cast<std::size_t>(zombieIndex)] = std::move(swapZombie);
            return;
        }

        // 目标格子有植物：置换植物
        if (plants_[static_cast<std::size_t>(targetIdx)].occupied) {
            PlantUnit swapPlant = std::move(plants_[static_cast<std::size_t>(targetIdx)]);
            plants_[static_cast<std::size_t>(targetIdx)] = PlantUnit{};
            plants_[static_cast<std::size_t>(zombieIndex)] = std::move(swapPlant);
            moveZombie(zombieIndex, targetIdx);
            return;
        }

        // 目标格子空：直接移动
        moveZombie(zombieIndex, targetIdx);
        return;
    }

    // 所有候选行均不合法（理论上不会发生），Boss保持原地
}

// 执行连击冲刺动画的伤害结算
void BattleScene::applyComboChargeDamage(ComboChargeAnim& anim, int hitIndex) {
    const int zombieIdx = anim.attackerIndex;
    const int plantIdx = anim.targetIndex;
    if (!zombies_[static_cast<std::size_t>(zombieIdx)].occupied) return;
    if (!plants_[static_cast<std::size_t>(plantIdx)].occupied) return;

    const int dmg = anim.damageAmount;

    // 在植物卡牌上方显示伤害浮字
    sf::Vector2f plantPos = cellCenter(plantIdx);
    DamageNumber dn;
    dn.text = "-" + std::to_string(dmg);
    dn.position = { plantPos.x - 20.f, plantPos.y - BoardPlantCardH * 0.5f - 36.f };
    dn.color = sf::Color(255, 70, 70);
    dn.elapsed = 0.f;
    dn.duration = 0.75f;
    damageNumbers_.push_back(dn);

    // 土豆雷特殊处理
    PlantUnit& plant = plants_[static_cast<std::size_t>(plantIdx)];
    if (plant.type == PlantType::PotatoMine) {
        if (!plant.mature) {
            plant.dissolving = true;
            plant.dissolveAlpha = 1.0f;
            plant.occupied = false;
        } else {
            const int mineDamage = plant.attack;
            const int plantRow = plantIdx / Cols;
            const int plantCol = plantIdx % Cols;
            startPotatoMineExplosion(plantRow, plantCol);
            plant.dissolving = true;
            plant.dissolveAlpha = 1.0f;
            plant.occupied = false;
            damageZombieAt(zombieIdx, mineDamage);
        }
    } else {
        damagePlantAt(plantIdx, dmg);
    }

    if (hitIndex == 1) {
        anim.firstDamageApplied = true;
    } else {
        anim.secondDamageApplied = true;
    }
}

// 绘制所有活跃的冲刺动画（卡牌位移叠加层）
void BattleScene::drawBattleAnimations(sf::RenderTarget& target) const {
    for (const auto& anim : chargeAnims_) {
        if (anim.elapsed >= anim.duration) continue;

        // t: 0→1 冲向目标，1→0 返回（使用 sin 曲线做来回）
        const float progress = anim.elapsed / anim.duration;
        // 前半段冲过去，后半段回来
        float offset;
        if (progress < 0.5f) {
            // 0~0.5 → 0~1 冲过去（缓入缓出）
            float t = progress * 2.f;
            offset = t * t * (3.f - 2.f * t); // smoothstep
        } else {
            // 0.5~1 → 1~0 回来
            float t = (progress - 0.5f) * 2.f;
            offset = 1.f - t * t * (3.f - 2.f * t);
        }
        // 只移动到目标的60%处（撞一下，不完全重叠）
        offset *= 0.62f;

        sf::Vector2f currentPos = anim.basePos + (anim.targetPos - anim.basePos) * offset;

        // 绘制攻击者的卡牌在动画位置
        const float halfW = BoardPlantCardW * 0.5f;
        const float halfH = BoardPlantCardH * 0.5f;
        sf::FloatRect cardRect(currentPos.x - halfW, currentPos.y - halfH,
                               BoardPlantCardW, BoardPlantCardH);

        if (anim.isZombie) {
            const int zombieIdx = anim.attackerIndex;
            if (zombieIdx >= 0 && zombieIdx < static_cast<int>(zombies_.size()) &&
                zombies_[static_cast<std::size_t>(zombieIdx)].occupied) {
                const ZombieUnit& zombie = zombies_[static_cast<std::size_t>(zombieIdx)];
                const sf::Texture* tex = boardZombieTexture(zombie.type);
                if (tex) {
                    sf::Sprite sp(*tex);
                    sp.setPosition({cardRect.left, cardRect.top});
                    sp.setScale(cardRect.width / static_cast<float>(tex->getSize().x),
                                cardRect.height / static_cast<float>(tex->getSize().y));
                    // 轻微红色闪烁表示攻击
                    sp.setColor(sf::Color(255, 200, 200, 230));
                    target.draw(sp);
                }
            }
        } else {
            const int plantIdx = anim.attackerIndex;
            if (plantIdx >= 0 && plantIdx < static_cast<int>(plants_.size()) &&
                plants_[static_cast<std::size_t>(plantIdx)].occupied) {
                const PlantUnit& plant = plants_[static_cast<std::size_t>(plantIdx)];
                const sf::Texture* tex = boardPlantTexture(plant.cardId);
                if (tex) {
                    sf::Sprite sp(*tex);
                    sp.setPosition({cardRect.left, cardRect.top});
                    sp.setScale(cardRect.width / static_cast<float>(tex->getSize().x),
                                cardRect.height / static_cast<float>(tex->getSize().y));
                    // 轻微绿色闪烁表示攻击
                    sp.setColor(sf::Color(200, 255, 200, 230));
                    target.draw(sp);
                }
            }
        }
    }

    // ===== 绘制连击冲刺动画 =====
    for (const auto& anim : comboChargeAnims_) {
        if (anim.elapsed >= anim.duration) continue;

        const float t = std::min(1.f, anim.elapsed / anim.duration);

        // 四阶段动画：
        // 0-28%: 第一次冲向目标（缓入缓出）
        // 28-42%: 后退到30%位置
        // 42-72%: 第二次冲向目标（缓入缓出）
        // 72-100%: 返回原位
        float offset;
        if (t < 0.28f) {
            // 第一次冲刺
            float s = t / 0.28f;
            offset = s * s * (3.f - 2.f * s) * 0.62f;
        } else if (t < 0.42f) {
            // 后退到30%位置
            float s = (t - 0.28f) / 0.14f;
            float retreat = s * s * (3.f - 2.f * s);
            offset = 0.62f - retreat * (0.62f - 0.30f);
        } else if (t < 0.72f) {
            // 第二次冲刺
            float s = (t - 0.42f) / 0.30f;
            float charge = s * s * (3.f - 2.f * s);
            offset = 0.30f + charge * (0.62f - 0.30f);
        } else {
            // 返回原位
            float s = (t - 0.72f) / 0.28f;
            float retreat = s * s * (3.f - 2.f * s);
            offset = 0.62f * (1.f - retreat);
        }

        sf::Vector2f currentPos = anim.basePos + (anim.targetPos - anim.basePos) * offset;

        const float halfW = BoardPlantCardW * 0.5f;
        const float halfH = BoardPlantCardH * 0.5f;
        sf::FloatRect cardRect(currentPos.x - halfW, currentPos.y - halfH,
                               BoardPlantCardW, BoardPlantCardH);

        const int zombieIdx = anim.attackerIndex;
        if (zombieIdx >= 0 && zombieIdx < static_cast<int>(zombies_.size()) &&
            zombies_[static_cast<std::size_t>(zombieIdx)].occupied) {
            const ZombieUnit& zombie = zombies_[static_cast<std::size_t>(zombieIdx)];
            const sf::Texture* tex = boardZombieTexture(zombie.type);
            if (tex) {
                sf::Sprite sp(*tex);
                sp.setPosition({cardRect.left, cardRect.top});
                sp.setScale(cardRect.width / static_cast<float>(tex->getSize().x),
                            cardRect.height / static_cast<float>(tex->getSize().y));
                // 连击用橙色闪烁
                sp.setColor(sf::Color(255, 180, 100, 230));
                target.draw(sp);
            }
        }
    }
}

// 绘制所有活跃的伤害浮字
void BattleScene::drawDamageNumbers(sf::RenderTarget& target) const {
    const sf::Font* font = assets_.getFont("stat_number");
    if (!font) font = assets_.getFont("default");
    if (!font) return;

    for (const auto& dn : damageNumbers_) {
        if (dn.elapsed >= dn.duration) continue;

        const float t = dn.elapsed / dn.duration;
        // 向上浮动
        const float floatOffset = t * 42.f;
        // 淡出（后40%开始淡出）
        float alpha = 1.f;
        if (t > 0.6f) {
            alpha = 1.f - (t - 0.6f) / 0.4f;
        }
        const sf::Uint8 alphaU8 = static_cast<sf::Uint8>(255 * std::max(0.f, alpha));

        sf::Text text(sf::String::fromUtf8(dn.text.begin(), dn.text.end()), *font, 28);
        text.setStyle(sf::Text::Bold);
        text.setFillColor(sf::Color(dn.color.r, dn.color.g, dn.color.b, alphaU8));
        text.setOutlineColor(sf::Color(20, 10, 10, static_cast<sf::Uint8>(200 * alpha)));
        text.setOutlineThickness(2.5f);

        sf::FloatRect tb = text.getLocalBounds();
        text.setOrigin({tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f});
        text.setPosition(dn.position.x + tb.width * 0.5f, dn.position.y - floatOffset);
        target.draw(text);
    }
}

// ===== 仙桃治疗浮字（绿色 +6）=====
void BattleScene::drawHealNumbers(sf::RenderTarget& target) const {
    const sf::Font* font = assets_.getFont("stat_number");
    if (!font) font = assets_.getFont("default");
    if (!font) return;

    for (const auto& hn : healNumbers_) {
        if (hn.elapsed >= hn.duration) continue;

        const float t = hn.elapsed / hn.duration;
        // 向上浮动
        const float floatOffset = t * 48.f;
        // 淡出（后40%开始淡出）
        float alpha = 1.f;
        if (t > 0.6f) {
            alpha = 1.f - (t - 0.6f) / 0.4f;
        }
        const sf::Uint8 alphaU8 = static_cast<sf::Uint8>(255 * std::max(0.f, alpha));

        sf::Text text(sf::String::fromUtf8(hn.text.begin(), hn.text.end()), *font, 28);
        text.setStyle(sf::Text::Bold);
        text.setFillColor(sf::Color(hn.color.r, hn.color.g, hn.color.b, alphaU8));
        text.setOutlineColor(sf::Color(10, 40, 15, static_cast<sf::Uint8>(200 * alpha)));
        text.setOutlineThickness(2.5f);

        sf::FloatRect tb = text.getLocalBounds();
        text.setOrigin({tb.left + tb.width * 0.5f, tb.top + tb.height * 0.5f});
        text.setPosition(hn.position.x, hn.position.y - floatOffset);
        target.draw(text);
    }
}

// 绘制西瓜投手的圆形飞溅特效
void BattleScene::drawSplashEffects(sf::RenderTarget& target) const {
    for (const auto& se : splashEffects_) {
        if (se.elapsed >= se.duration) continue;

        const float t = se.elapsed / se.duration;
        // 半径从 0 扩展到 maxRadius，使用 ease-out 曲线
        const float radius = se.maxRadius * (1.f - (1.f - t) * (1.f - t));
        // 透明度：前 40% 保持，后 60% 淡出
        float alpha = 1.f;
        if (t > 0.4f) {
            alpha = 1.f - (t - 0.4f) / 0.6f;
        }
        const sf::Uint8 alphaU8 = static_cast<sf::Uint8>(200 * std::max(0.f, alpha));

        // 外层飞溅光环（较粗的圆圈）
        sf::CircleShape splashRing(radius);
        splashRing.setOrigin({radius, radius});
        splashRing.setPosition(se.center);
        splashRing.setFillColor(sf::Color::Transparent);
        splashRing.setOutlineColor(sf::Color(100, 220, 255, alphaU8));
        splashRing.setOutlineThickness(4.f);

        // 内层填充（半透明青色）
        sf::CircleShape splashFill(radius);
        splashFill.setOrigin({radius, radius});
        splashFill.setPosition(se.center);
        const sf::Uint8 fillAlpha = static_cast<sf::Uint8>(60 * std::max(0.f, alpha));
        splashFill.setFillColor(sf::Color(80, 200, 240, fillAlpha));

        target.draw(splashFill);
        target.draw(splashRing);
    }
}

// =====================================================================
// ===== 战斗动作队列驱动器 =====
// =====================================================================

// ===== 土豆雷成熟：回合结束后，所有存活的未成熟土豆雷变为成熟 =====
void BattleScene::maturePotatoMines() {
    for (auto& plant : plants_) {
        if (plant.occupied && plant.type == PlantType::PotatoMine && !plant.mature) {
            plant.mature = true;
        }
    }
}

// 执行队列中的下一个战斗动作
void BattleScene::runNextBattleAction() {
    // 如果生命值已归零或标记了待切换，立即停止处理，等待update中切换场景
    if (life_ <= 0 || pendingGameOver_) {
        battleActionQueue_.clear();
        turnPhase_ = TurnPhase::Idle;
        return;
    }

    // 清空当前的冲刺动画（确保已完成）
    chargeAnims_.clear();
    comboChargeAnims_.clear();

    // 如果队列空了，战斗阶段结束
    if (battleActionQueue_.empty()) {
        turnPhase_ = TurnPhase::Idle;

        // 处理幽灵僵尸待处理连击效果（在所有伤害结算和死亡清理完成后）
        processPendingGhostComboBuffs();

        // 执行原来的回合收尾逻辑
        TurnResult result;
        result.sunGained = pendingSunCount_ + BaseSunPerTurn;
        result.zombieActions = 0; // 已通过动画处理
        result.plantShots = 0;    // 已通过动画处理
        result.battleLost = isBattleLost();
        if (!result.battleLost) {
            result.spawn = spawnNextZombie();
            result.cardsDiscarded = discardRemainingHand();
            result.cardsDrawn = drawNewHand();
        }
        if (isBattleWon()) {
            std::cout << "[BATTLE_WIN_TRIGGER]"
                      << " spawned=" << spawnedZombies_ << "/" << totalZombies_
                      << " resolved=" << resolvedZombieCount_ << "/" << totalZombies_
                      << std::endl;
            battleWon_ = true;
            result.battleWon = true;
        }
        clearTurnSelectionState();
        updateTurnMessage(result);
        updateSpawnPreview();
        return;
    }

    BattleAction action = battleActionQueue_.front();
    battleActionQueue_.erase(battleActionQueue_.begin());

    if (action.type == BattleAction::Type::FinalizeTurn) {
        // ===== Boss受伤后位移：在所有植物攻击结算完成后、回合结束前执行 =====
        // 找到场上存活的Boss（跳过第5列预告僵尸），根据本回合是否受击执行移动
        for (int i = 0; i < static_cast<int>(zombies_.size()); ++i) {
            auto& zombie = zombies_[static_cast<std::size_t>(i)];
            if (!zombie.occupied || zombie.type != ZombieType::Boss || zombie.health <= 0) continue;
            if (i % Cols == Cols - 1) continue;  // 跳过第5列预告僵尸

            if (bossDamagedThisTurn_) {
                // 本回合受到伤害：执行上下换行（只改变行，不改变列）
                bossRowSwap(i);
            } else {
                // 本回合未受到伤害：正常向左移动
                const int row = i / Cols;
                const int col = i % Cols;
                if (col > 0) {
                    const int targetIdx = row * Cols + (col - 1);
                    if (!plants_[static_cast<std::size_t>(targetIdx)].occupied &&
                        !zombies_[static_cast<std::size_t>(targetIdx)].occupied) {
                        moveZombie(i, targetIdx);
                    }
                }
            }
            break;  // 每回合只处理一个Boss
        }
        bossDamagedThisTurn_ = false;  // 重置Boss受伤标记

        // ===== 土豆雷成熟：所有未受攻击的未成熟土豆雷在本回合结束后成熟 =====
        maturePotatoMines();

        // 处理幽灵僵尸待处理连击效果（在所有伤害结算和死亡清理完成后）
        processPendingGhostComboBuffs();

        // 执行回合收尾
        turnPhase_ = TurnPhase::Idle;

        // ===== Boss/简笔僵尸：回合计数、周期成长、记录本回合结束血量（跳过第5列预告僵尸）=====
        for (int i = 0; i < static_cast<int>(zombies_.size()); ++i) {
            auto& zombie = zombies_[static_cast<std::size_t>(i)];
            if (!zombie.occupied || zombie.type != ZombieType::Boss) continue;
            if (i % Cols == Cols - 1) continue;  // 第5列预告僵尸不成长
            ++zombie.turnsOnField;
            if (zombie.turnsOnField % 3 == 0) {
                zombie.attack += 5;
            }
            // 记录本回合结束时的血量，用于下回合判断是否受击
            zombie.previousHealth = zombie.health;
        }

        TurnResult result;
        result.sunGained = pendingSunCount_ + BaseSunPerTurn;
        result.zombieActions = 0;
        result.plantShots = 0;
        result.battleLost = isBattleLost();
        if (!result.battleLost) {
            result.spawn = spawnNextZombie();
            result.cardsDiscarded = discardRemainingHand();
            result.cardsDrawn = drawNewHand();
        }
        if (isBattleWon()) {
            std::cout << "[BATTLE_WIN_TRIGGER]"
                      << " spawned=" << spawnedZombies_ << "/" << totalZombies_
                      << " resolved=" << resolvedZombieCount_ << "/" << totalZombies_
                      << std::endl;
            battleWon_ = true;
            result.battleWon = true;
        }
        clearTurnSelectionState();
        updateTurnMessage(result);
        updateSpawnPreview();
        return;
    }

    if (action.type == BattleAction::Type::ZombieAttack) {
        const int row = action.row;
        const int col = action.col;
        const int index = row * Cols + col;

        // 僵尸可能已经死亡
        if (!zombies_[static_cast<std::size_t>(index)].occupied) {
            // 跳过，继续下一个
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];
        if (zombie.lastActionTurn == turn_) {
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }
        zombie.lastActionTurn = turn_;

        // 冻结处理
        if (zombie.frozenControl) {
            zombie.frozenControl = false;
            zombie.extraAttacks = 0;
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        // ===== 第5列预告僵尸：不攻击，直接插入移动动作前进到第4列 =====
        if (col == Cols - 1) {
            zombie.extraAttacks = 0;
            BattleAction moveAction;
            moveAction.type = BattleAction::Type::ZombieMove;
            moveAction.row = row;
            moveAction.col = col;
            battleActionQueue_.insert(battleActionQueue_.begin(), moveAction);
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        // 查找攻击目标（只在射程内）
        const int targetPlant = findNearestPlantInRow(row, col, zombie.range);
        if (targetPlant >= 0 && plants_[static_cast<std::size_t>(targetPlant)].occupied) {
            // 有植物目标
            if (zombie.extraAttacks > 0) {
                // 连击僵尸：播放两次攻击动画
                queueComboChargeAttack(index, targetPlant, zombie.attack);
                zombie.extraAttacks = 0;
            } else {
                // 普通僵尸：播放单次冲刺动画
                queueZombieChargeAttack(index, targetPlant, zombie.attack);
            }
            battleAnimRunning_ = true;

            // 攻击后：若前方无植物阻挡，移动阶段继续前进
            // 把移动动作插到队列头部，等攻击动画结束后执行
            BattleAction moveAction;
            moveAction.type = BattleAction::Type::ZombieMove;
            moveAction.row = row;
            moveAction.col = col;
            battleActionQueue_.insert(battleActionQueue_.begin(), moveAction);
        } else {
            // 无攻击目标：僵尸直接前进（不播放攻击动画）
            // 连击机会如果不使用则作废（只限一回合）
            zombie.extraAttacks = 0;
            BattleAction moveAction;
            moveAction.type = BattleAction::Type::ZombieMove;
            moveAction.row = row;
            moveAction.col = col;
            battleActionQueue_.insert(battleActionQueue_.begin(), moveAction);
            battleAnimRunning_ = false;
            runNextBattleAction();
        }
        return;
    }

    if (action.type == BattleAction::Type::ZombieMove) {
        const int row = action.row;
        int col = action.col;

        // 若僵尸已在第一列，立即触发突破（防线被攻破）
        if (col == 0) {
            const int idx = row * Cols + col;
            if (zombies_[static_cast<std::size_t>(idx)].occupied) {
                resolveZombieBreakthrough(idx);
            }
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        const int index = row * Cols + col;

        if (!zombies_[static_cast<std::size_t>(index)].occupied) {
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        ZombieUnit& zombie = zombies_[static_cast<std::size_t>(index)];

        // ===== Boss/简笔僵尸移动逻辑 =====
        // 第5列预告进场：允许一次向左移动到第4列
        if (zombie.type == ZombieType::Boss && col == Cols - 1) {
            const int targetCol = col - 1;  // 第4列
            const int targetIdx = row * Cols + targetCol;
            const int curIdx = row * Cols + col;

            // ===== 调试日志：Boss预告僵尸尝试移动 =====
            std::cout << "[PREVIEW_TRY_MOVE] id=" << zombie.id
                      << " type=" << zombieTypeName(zombie.type)
                      << " row=" << row
                      << " col=" << col
                      << std::endl;

            // 目标位置被占用（有植物或其他僵尸）：保留原位置，下回合重试
            if (plants_[static_cast<std::size_t>(targetIdx)].occupied ||
                zombies_[static_cast<std::size_t>(targetIdx)].occupied) {
                std::cout << "[PREVIEW_MOVE_BLOCKED] id=" << zombie.id
                          << " type=" << zombieTypeName(zombie.type)
                          << " row=" << row
                          << " col=" << col
                          << std::endl;
                battleAnimRunning_ = false;
                runNextBattleAction();
                return;
            }

            // 目标位置为空：直接移动
            if (moveZombie(curIdx, targetIdx)) {
                // Boss 僵尸进场后，标记为已行动（本回合不再额外移动）
                zombies_[static_cast<std::size_t>(targetIdx)].lastActionTurn = turn_;
                const auto& movedZombie = zombies_[static_cast<std::size_t>(targetIdx)];
                std::cout << "[PREVIEW_MOVE_SUCCESS] id=" << movedZombie.id
                          << " type=" << zombieTypeName(movedZombie.type)
                          << " row=" << row
                          << " col=" << targetCol
                          << std::endl;
            }
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        // Boss在场上（非第5列）：移动决策延后到植物攻击结算后
        // Boss的移动（受伤换行/未受伤左移）在FinalizeTurn开始时统一处理
        if (zombie.type == ZombieType::Boss) {
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        int currentCol = col;
        const int steps = std::max(1, zombie.move);

        // ===== 第5列预告僵尸移动日志：尝试向左移动 =====
        const bool isPreviewMove = (col == Cols - 1);
        if (isPreviewMove) {
            std::cout << "[PREVIEW_TRY_MOVE] id=" << zombie.id
                      << " type=" << zombieTypeName(zombie.type)
                      << " row=" << row
                      << " col=" << col
                      << std::endl;
        }

        // ===== 第5列预告僵尸：确保只移动1步（撑杆僵尸move=2但在预告列只走1步） =====
        const int actualSteps = isPreviewMove ? 1 : steps;

        for (int step = 0; step < actualSteps; ++step) {
            const int curIdx = row * Cols + currentCol;
            if (!zombies_[static_cast<std::size_t>(curIdx)].occupied) break;

            const int targetCol = currentCol - 1;
            if (targetCol < 0) {
                resolveZombieBreakthrough(curIdx);
                battleAnimRunning_ = false;
                runNextBattleAction();
                return;
            }

            const int targetIdx = row * Cols + targetCol;
            if (plants_[static_cast<std::size_t>(targetIdx)].occupied) {
                if (zombie.type == ZombieType::PoleVault) {
                    resolveZombiePlantCollision(curIdx, targetIdx);
                }
                // ===== 第5列预告僵尸被植物阻挡：停留在第5列 =====
                if (isPreviewMove) {
                    std::cout << "[PREVIEW_MOVE_BLOCKED] id=" << zombie.id
                              << " type=" << zombieTypeName(zombie.type)
                              << " row=" << row
                              << " col=" << currentCol
                              << std::endl;
                }
                break;
            }
            if (zombies_[static_cast<std::size_t>(targetIdx)].occupied) {
                // ===== 撑杆僵尸：前方有僵尸时交换位置（Boss不能被交换）=====
                if (zombie.type == ZombieType::PoleVault) {
                    // 检查目标位置是否是Boss，Boss不能被挤到后面
                    const ZombieType targetType = zombies_[static_cast<std::size_t>(targetIdx)].type;
                    if (targetType != ZombieType::Boss) {
                        std::swap(zombies_[static_cast<std::size_t>(curIdx)],
                                  zombies_[static_cast<std::size_t>(targetIdx)]);
                    }
                }
                // ===== 第5列预告僵尸被僵尸阻挡：停留在第5列 =====
                if (isPreviewMove) {
                    std::cout << "[PREVIEW_MOVE_BLOCKED] id=" << zombie.id
                              << " type=" << zombieTypeName(zombie.type)
                              << " row=" << row
                              << " col=" << currentCol
                              << std::endl;
                }
                break;
            }

            if (!moveZombie(curIdx, targetIdx)) break;

            // ===== 第5列预告僵尸成功进入第4列 =====
            if (isPreviewMove) {
                const auto& movedZombie = zombies_[static_cast<std::size_t>(targetIdx)];
                std::cout << "[PREVIEW_MOVE_SUCCESS] id=" << movedZombie.id
                          << " type=" << zombieTypeName(movedZombie.type)
                          << " row=" << row
                          << " col=" << targetCol
                          << std::endl;
            }

            currentCol = targetCol;
        }
        battleAnimRunning_ = false;
        runNextBattleAction();
        return;
    }

    if (action.type == BattleAction::Type::PlantAttack) {
        const int row = action.row;
        const int col = action.col;
        const int index = row * Cols + col;

        // ===== 处理待处理的友方死亡 → 触发复仇菇攻击力提升 =====
        processRevengeBuffs();

        if (!plants_[static_cast<std::size_t>(index)].occupied) {
            battleAnimRunning_ = false;
            runNextBattleAction();
            return;
        }

        const PlantUnit& plant = plants_[static_cast<std::size_t>(index)];
        bool attacked = false;

        if (plant.type == PlantType::PeaShooter) {
            const int targetZombie = findNearestZombieInRow(row, col + 1);
            if (targetZombie >= 0 && zombies_[static_cast<std::size_t>(targetZombie)].occupied) {
                queuePlantChargeAttack(index, targetZombie, plant.attack);
                battleAnimRunning_ = true;
                attacked = true;
            }
        } else if (plant.type == PlantType::RevengeMushroom) {
            // 复仇菇：找同行最近僵尸，最远攻击距离4
            const int targetZombie = findNearestPlantInRow(row, col + 4, 4);
            // findNearestPlantInRow 用于植物查找，这里改用直接扫描
            int bestTarget = -1;
            for (int c = col + 1; c < Cols && c <= col + 4; ++c) {
                const int zi = row * Cols + c;
                if (zombies_[static_cast<std::size_t>(zi)].occupied) {
                    bestTarget = zi;
                    break;
                }
            }
            if (bestTarget >= 0) {
                std::cout << "[REVENGE_ATTACK] damage=" << plant.attack
                          << " targetZombieId=" << zombies_[static_cast<std::size_t>(bestTarget)].id
                          << std::endl;
                queuePlantChargeAttack(index, bestTarget, plant.attack);
                battleAnimRunning_ = true;
                attacked = true;
            }
        } else if (plant.type == PlantType::MelonPult) {
            // 西瓜投手：找同一行最近的僵尸，命中后以该僵尸为中心产生 3×3 范围飞溅伤害
            const int targetZombie = findNearestZombieInRow(row, col + 1);
            if (targetZombie >= 0) {
                queuePlantChargeAttack(index, targetZombie, plant.attack);
                battleAnimRunning_ = true;
                attacked = true;
            }
        } else if (plant.type == PlantType::HeavenlyPeach) {
            // 仙桃：治疗血量比例最低的友方植物（包括自身）6点生命值
            // 找血量比例最低的残血友方植物
            int bestTarget = -1;
            float bestRatio = 1.f;   // 初始设为满血（不治疗满血单位）
            int bestHealth = INT_MAX;
            for (int i = 0; i < static_cast<int>(plants_.size()); ++i) {
                const PlantUnit& p = plants_[static_cast<std::size_t>(i)];
                if (!p.occupied || p.maxHealth <= 0) continue;
                if (p.health >= p.maxHealth) continue;  // 满血跳过
                // 血量比例（越低越优先）
                const float ratio = static_cast<float>(p.health) / static_cast<float>(p.maxHealth);
                if (ratio < bestRatio ||
                    (ratio == bestRatio && p.health < bestHealth)) {
                    bestRatio = ratio;
                    bestHealth = p.health;
                    bestTarget = i;
                }
            }
            if (bestTarget >= 0) {
                PlantUnit& target = plants_[static_cast<std::size_t>(bestTarget)];
                const int healed = std::min(6, target.maxHealth - target.health);
                target.health += healed;
                // 治疗浮字动画
                const int tRow = bestTarget / Cols;
                const int tCol = bestTarget % Cols;
                sf::Vector2f healPos(
                    GridX + static_cast<float>(tCol) * CellWidth + CellWidth * 0.5f,
                    GridY + static_cast<float>(tRow) * CellHeight + CellHeight * 0.25f);
                HealNumber hn;
                hn.position = healPos;
                hn.text = "+" + std::to_string(healed);
                hn.elapsed = 0.f;
                healNumbers_.push_back(hn);
            }
            // 不设 attacked，视为无攻击动作，立即继续
        }

        if (!attacked) {
            battleAnimRunning_ = false;
            runNextBattleAction();
        }
        return;
    }

    // 未知动作，跳过
    battleAnimRunning_ = false;
    runNextBattleAction();
}

void BattleScene::runDeferredBattleSequence() {
    // 保留接口，实际由 runNextBattleAction 驱动
}

// =====================================================================
// ===== 音爆动画 =====
// =====================================================================

void BattleScene::startSonicBoomAnimation(int cardIndex) {
    sonicBoomActive_ = true;
    sonicBoomCardIndex_ = cardIndex;
    sonicBoomAnim_.elapsed = 0.f;
    sonicBoomZombieIndices_.clear();

    // 收集所有僵尸的索引（跳过预览列第5列）
    for (int index = 0; index < static_cast<int>(zombies_.size()); ++index) {
        if (index % Cols == Cols - 1) continue; // 跳过第5列预览列
        if (!zombies_[static_cast<std::size_t>(index)].occupied) continue;
        sonicBoomZombieIndices_.push_back(index);
    }

    // 每个僵尸上方创建伤害浮字（冰冻易伤时伤害翻倍显示）
    for (int idx : sonicBoomZombieIndices_) {
        const bool isVuln = zombies_[static_cast<std::size_t>(idx)].frostVulnerable;
        const int displayDmg = isVuln ? 8 : 4;
        sf::Vector2f zombiePos = cellCenter(idx);
        DamageNumber dn;
        dn.text = "-" + std::to_string(displayDmg);
        dn.position = { zombiePos.x - 20.f, zombiePos.y - BoardPlantCardH * 0.5f - 36.f };
        dn.color = sf::Color(255, 200, 60);
        dn.elapsed = 0.f;
        dn.duration = 1.0f;
        damageNumbers_.push_back(dn);
    }

    turnPhase_ = TurnPhase::AnimatingSonicBoom;
}

void BattleScene::updateSonicBoomAnimation(float dt) {
    if (!sonicBoomActive_) return;

    sonicBoomAnim_.elapsed += dt;

    // 动画结束后结算伤害并恢复
    if (sonicBoomAnim_.elapsed >= sonicBoomAnim_.duration) {
        finalizeSonicBoom();
    }
}

void BattleScene::finalizeSonicBoom() {
    // 实际施加伤害
    damageAllZombies(4, true);

    // 移除卡牌
    if (sonicBoomCardIndex_ >= 0 && sonicBoomCardIndex_ < static_cast<int>(hand_.size())) {
        removeCard(sonicBoomCardIndex_);
    }

    // 重置状态
    sonicBoomActive_ = false;
    sonicBoomCardIndex_ = -1;
    sonicBoomZombieIndices_.clear();
    turnPhase_ = TurnPhase::Idle;
}

float BattleScene::getSonicBoomShakeOffset(float elapsed) const {
    if (!sonicBoomActive_) return 0.f;

    const float totalDuration = sonicBoomAnim_.duration;
    const int shakeCount = sonicBoomAnim_.shakeCount;
    const float amplitude = sonicBoomAnim_.shakeAmplitude;

    // 归一化时间
    const float t = elapsed / totalDuration;
    if (t >= 1.f) return 0.f;

    // 衰减系数：动画后半段振幅逐渐减小
    float decay = 1.f;
    if (t > 0.5f) {
        decay = 1.f - (t - 0.5f) / 0.5f;
    }

    // 正弦波：shakeCount 次完整摇晃
    const float angle = t * shakeCount * 2.f * 3.14159265f;
    return std::sin(angle) * amplitude * decay;
}

// =====================================================================
// ===== 攻击卡抖动动画 =====
// =====================================================================

void BattleScene::startAttackShakeAnimation(int zombieIndex, int cardIndex) {
    attackShakeActive_ = true;
    attackShakeAnim_.zombieIndex = zombieIndex;
    attackShakeAnim_.cardIndex = cardIndex;
    attackShakeAnim_.elapsed = 0.f;

    // 在被攻击僵尸上方创建伤害浮字
    if (zombies_[static_cast<std::size_t>(zombieIndex)].occupied) {
        const bool isVuln = zombies_[static_cast<std::size_t>(zombieIndex)].frostVulnerable;
        const int displayDmg = isVuln ? 4 : 2;
        sf::Vector2f zombiePos = cellCenter(zombieIndex);
        DamageNumber dn;
        dn.text = "-" + std::to_string(displayDmg);
        dn.position = { zombiePos.x - 20.f, zombiePos.y - BoardPlantCardH * 0.5f - 36.f };
        dn.color = sf::Color(255, 200, 60);  // 橙金色，与音爆一致
        dn.elapsed = 0.f;
        dn.duration = 0.75f;
        damageNumbers_.push_back(dn);
    }
}

void BattleScene::updateAttackShakeAnimation(float dt) {
    if (!attackShakeActive_) return;

    attackShakeAnim_.elapsed += dt;

    if (attackShakeAnim_.elapsed >= attackShakeAnim_.duration) {
        finalizeAttackShake();
    }
}

void BattleScene::finalizeAttackShake() {
    // 实际施加伤害
    const int zombieIndex = attackShakeAnim_.zombieIndex;
    if (zombieIndex >= 0 && zombieIndex < static_cast<int>(zombies_.size())) {
        const bool killed = damageZombieAt(zombieIndex, 2, true);
        if (killed) {
            message_ += "目标被消灭。";
        }
    }

    // 移除卡牌
    const int cardIdx = attackShakeAnim_.cardIndex;
    if (cardIdx >= 0 && cardIdx < static_cast<int>(hand_.size())) {
        removeCard(cardIdx);
    }

    // 重置状态
    attackShakeActive_ = false;
    attackShakeAnim_.zombieIndex = -1;
    attackShakeAnim_.cardIndex = -1;
}

float BattleScene::getAttackShakeOffset(float elapsed) const {
    if (!attackShakeActive_) return 0.f;

    const float totalDuration = attackShakeAnim_.duration;
    const int shakeCount = attackShakeAnim_.shakeCount;
    const float amplitude = attackShakeAnim_.shakeAmplitude;

    const float t = elapsed / totalDuration;
    if (t >= 1.f) return 0.f;

    // 衰减系数：动画后半段振幅逐渐减小
    float decay = 1.f;
    if (t > 0.5f) {
        decay = 1.f - (t - 0.5f) / 0.5f;
    }

    // 正弦波：shakeCount 次完整摇晃
    const float angle = t * shakeCount * 2.f * 3.14159265f;
    return std::sin(angle) * amplitude * decay;
}

// ===== 幽灵飘浮动画 =====
void BattleScene::startGhostFloatAnimation(int deadZombieIndex, int targetZombieIndex) {
    ghostFloatAnim_ = GhostFloatAnim{};
    ghostFloatAnim_.targetZombieIndex = targetZombieIndex;
    ghostFloatAnim_.startPos = cellCenter(deadZombieIndex);
    ghostFloatAnim_.endPos = cellCenter(targetZombieIndex);
    ghostFloatAnim_.elapsed = 0.f;
    ghostFloatAnim_.duration = 1.0f;
    ghostFloatAnim_.finished = false;
    ghostFloatActive_ = true;
}

void BattleScene::updateGhostFloatAnimation(float dt) {
    if (!ghostFloatActive_) return;

    ghostFloatAnim_.elapsed += dt;
    if (ghostFloatAnim_.elapsed >= ghostFloatAnim_.duration) {
        ghostFloatAnim_.finished = true;
        ghostFloatActive_ = false;
        // 连击效果已在 handleZombieDeath 中通过预测机制立即赋予，动画仅做视觉表现
    }
}

void BattleScene::drawGhostFloatAnimation(sf::RenderTarget& target) const {
    if (!ghostFloatActive_) return;

    const sf::Texture* tex = assets_.getTexture("ghost_float_sprite");
    if (!tex) return;

    // 进度 0→1
    const float t = std::min(1.f, ghostFloatAnim_.elapsed / ghostFloatAnim_.duration);

    // 缓入缓出插值
    const float eased = t * t * (3.f - 2.f * t);

    // 线性插值位置
    const sf::Vector2f pos = ghostFloatAnim_.startPos + (ghostFloatAnim_.endPos - ghostFloatAnim_.startPos) * eased;

    // 上下浮动效果（正弦波）
    const float floatOffset = std::sin(t * 3.14159265f * 2.f) * 12.f;

    // 渐入渐出透明度：前10%渐入，后20%渐出
    float alpha = 1.f;
    if (t < 0.1f) {
        alpha = t / 0.1f;
    } else if (t > 0.8f) {
        alpha = (1.f - t) / 0.2f;
    }
    // 基础透明度40%（102/255），加上渐入渐出
    const sf::Uint8 alphaU8 = static_cast<sf::Uint8>(102 * std::max(0.f, alpha));

    sf::Sprite sprite(*tex);
    // 保持原始比例，高度缩放到卡牌高度的0.7倍
    const float targetHeight = BoardPlantCardH * 0.7f;
    const float uniformScale = targetHeight / static_cast<float>(tex->getSize().y);
    sprite.setScale({uniformScale, uniformScale});
    sf::FloatRect local = sprite.getLocalBounds();
    sprite.setOrigin({local.left + local.width * 0.5f, local.top + local.height * 0.5f});
    sprite.setPosition({pos.x, pos.y + floatOffset});
    sprite.setColor(sf::Color(255, 255, 255, alphaU8));
    target.draw(sprite);
}

// ===== 牌堆查看面板相关函数 =====

bool BattleScene::isDrawPileIcon(sf::Vector2f point) const {
    const sf::Texture* tex = assets_.getTexture("draw_pile");
    if (!tex) return false;
    const float scale = PileIconH / tex->getSize().y;
    const float iconW = tex->getSize().x * scale;
    return sf::FloatRect(DrawPileX, DrawPileY, iconW, PileIconH).contains(point);
}

bool BattleScene::isDiscardPileIcon(sf::Vector2f point) const {
    const sf::Texture* tex = assets_.getTexture("discard_pile");
    if (!tex) return false;
    const float scale = PileIconH / tex->getSize().y;
    const float iconW = tex->getSize().x * scale;
    const float discX = DiscardPileRightX - iconW;
    return sf::FloatRect(discX, DiscardPileY, iconW, PileIconH).contains(point);
}

bool BattleScene::isPileViewCloseArea(sf::Vector2f point) const {
    // 面板外部区域
    return !sf::FloatRect(PilePanelX, PilePanelY, PilePanelW, PilePanelH).contains(point);
}

void BattleScene::handlePileViewScroll(float delta) {
    const auto& cards = (pileViewType_ == PileViewType::DrawPile) ?
        deck_.drawPile() : deck_.discardPile();
    const int count = static_cast<int>(cards.size());
    if (count == 0) return;

    const int rows = (count + PileCardCols - 1) / PileCardCols;
    const float contentAreaH = PilePanelH - PilePanelPadding * 2;
    const float totalContentH = static_cast<float>(rows) * (PileCardH + PileCardGapY) - PileCardGapY;
    const float maxScroll = std::max(0.f, totalContentH - contentAreaH);

    pileViewScrollOffset_ -= delta * 40.f; // 滚轮速度
    pileViewScrollOffset_ = std::max(0.f, std::min(maxScroll, pileViewScrollOffset_));
}

void BattleScene::drawPileViewPanel(sf::RenderTarget& target) const {
    const auto& cards = (pileViewType_ == PileViewType::DrawPile) ?
        deck_.drawPile() : deck_.discardPile();
    const int count = static_cast<int>(cards.size());

    // 半透明遮罩
    sf::RectangleShape shade({1280.f, 720.f});
    shade.setFillColor(sf::Color(0, 0, 0, 140));
    target.draw(shade);

    // 面板背景（复用 delete_bg 纹理，与MapScene一致）
    const sf::Texture* bgTex = assets_.getTexture("delete_bg");
    if (bgTex) {
        const float bgScale = PilePanelW / 3594.f;
        sf::Sprite bg(*bgTex);
        bg.setPosition({PilePanelX, PilePanelY});
        bg.setScale(bgScale, bgScale);
        target.draw(bg);
    } else {
        // 后备：纯色面板
        sf::RectangleShape panel({PilePanelW, PilePanelH});
        panel.setPosition({PilePanelX, PilePanelY});
        panel.setFillColor(sf::Color(30, 35, 45, 240));
        panel.setOutlineColor(sf::Color(180, 160, 100, 200));
        panel.setOutlineThickness(3.f);
        target.draw(panel);
    }

    if (count == 0) {
        return;
    }

    const sf::Font* font = assets_.getFont("default");

    // 计算卡片网格实际宽度，使其在面板内居中
    const float cardStepX = PileCardW + PileCardGapX;
    const float cardStepY = PileCardH + PileCardGapY;
    const float totalCardAreaW = PileCardCols * PileCardW + (PileCardCols - 1) * PileCardGapX;
    const float cardStartX = PilePanelX + (PilePanelW - totalCardAreaW) / 2.f;

    // 内容区域：卡片从面板顶部padding+20px开始（整体下移20px）
    const float contentAreaX = cardStartX;
    const float contentAreaY = PilePanelY + PilePanelPadding + 20.f;
    const float contentAreaW = totalCardAreaW;
    const float contentAreaH = PilePanelH - PilePanelPadding * 2;

    const sf::View oldView = target.getView();
    sf::View clipView;
    clipView.setViewport(sf::FloatRect(
        contentAreaX / 1280.f,
        contentAreaY / 720.f,
        contentAreaW / 1280.f,
        contentAreaH / 720.f));
    clipView.setCenter({contentAreaX + contentAreaW * 0.5f,
                         contentAreaY + contentAreaH * 0.5f});
    clipView.setSize({contentAreaW, contentAreaH});
    target.setView(clipView);

    for (int i = 0; i < count; ++i) {
        const int col = i % PileCardCols;
        const int row = i / PileCardCols;
        const float cx = contentAreaX + static_cast<float>(col) * cardStepX;
        const float cy = contentAreaY + static_cast<float>(row) * cardStepY - pileViewScrollOffset_;

        // 跳过不可见的卡牌
        if (cy + PileCardH < contentAreaY || cy > contentAreaY + contentAreaH) continue;

        const auto& card = cards[static_cast<std::size_t>(i)];
        const bool hovered = (pileViewHoveredCard_ == i);

        // 使用图片素材绘制卡牌（与MapScene drawChoiceCard一致）
        drawChoiceCard(target, card, {cx, cy, PileCardW, PileCardH}, hovered, false);
    }

    target.setView(oldView);

    // ===== 卡牌悬停提示（在裁剪区域外绘制） =====
    if (pileViewHoveredCard_ >= 0 && pileViewHoveredCard_ < count && font) {
        const auto& card = cards[static_cast<std::size_t>(pileViewHoveredCard_)];
        const std::string desc = CardTooltip::getCardDescription(card.id);

        // 计算悬停卡牌在屏幕上的位置
        const int col = pileViewHoveredCard_ % PileCardCols;
        const int row = pileViewHoveredCard_ / PileCardCols;
        const float cx = contentAreaX + static_cast<float>(col) * cardStepX;
        const float cy = contentAreaY + static_cast<float>(row) * cardStepY - pileViewScrollOffset_;

        sf::FloatRect cardBounds(cx, cy, PileCardW, PileCardH);
        CardTooltip::drawCardTooltip(target, *font, card.name, desc, cardBounds, 1280.f, 720.f);
    }
}

// ===== 卡牌纹理获取（与MapScene一致） =====

const sf::Texture* BattleScene::plantTexture(const std::string& id) const {
    if (id.empty()) return nullptr;
    return assets_.getTexture("plant_card_" + id);
}

const sf::Texture* BattleScene::skillTexture(const std::string& id) const {
    if (id.empty()) return nullptr;
    return assets_.getTexture("skill_card_" + id);
}

void BattleScene::drawChoiceCard(sf::RenderTarget& target, const CardData& card,
                                  sf::FloatRect bounds, bool hovered, bool selected) const {
    if (card.kind == CardKind::Plant) {
        const sf::Texture* texture = plantTexture(card.id);
        if (texture) {
            drawPileCardImage(target, *texture, bounds, -1, hovered, selected);
            return;
        }
    }

    if (card.kind == CardKind::Skill) {
        const sf::Texture* texture = skillTexture(card.id);
        if (texture) {
            drawPileCardImage(target, *texture, bounds, -1, hovered, selected);
            return;
        }
    }

    // Fallback：无纹理时手绘卡牌
    sf::RectangleShape shape({bounds.width, bounds.height});
    shape.setPosition({bounds.left, bounds.top});
    sf::Color fill = sf::Color(66, 74, 128);
    if (selected) fill = sf::Color(100, 110, 170);
    shape.setFillColor(fill);
    sf::Color outline = hovered ? sf::Color(255, 238, 120) : sf::Color(224, 210, 144);
    if (selected) outline = sf::Color(255, 230, 92);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(selected ? 5.f : (hovered ? 4.f : 2.f));
    target.draw(shape);

    sf::RectangleShape band({bounds.width, 28.f});
    band.setPosition({bounds.left, bounds.top});
    band.setFillColor(sf::Color(54, 60, 105));
    target.draw(band);

    drawLabel(target, card.kind == CardKind::Plant ? "植物" : "技能",
              {bounds.left + 18.f, bounds.top + 5.f}, 16, sf::Color(240, 238, 218));
    drawLabel(target, card.name,
              {bounds.left + 22.f, bounds.top + 44.f}, 24, sf::Color(245, 241, 216));
    drawLabel(target, card.description,
              {bounds.left + 22.f, bounds.top + 84.f}, 16, sf::Color(224, 226, 204));
    drawLabel(target, "阳光 " + std::to_string(card.cost),
              {bounds.left + bounds.width - 86.f, bounds.top + 10.f}, 15, sf::Color(252, 221, 97));
}

void BattleScene::drawPileCardImage(sf::RenderTarget& target, const sf::Texture& texture,
                                     sf::FloatRect bounds, int health, bool hovered,
                                     bool selected) const {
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
    if (selected) {
        sprite.setColor(sf::Color(255, 255, 220, 255));
    }
    target.draw(sprite);

    const sf::Font* font = assets_.getFont("default");
    if (font && health >= 0) {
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
    if (hovered || selected) {
        sf::RectangleShape frame({bounds.width, bounds.height});
        frame.setPosition({bounds.left, bounds.top});
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(selected ? sf::Color(255, 236, 92) : sf::Color(255, 238, 120));
        frame.setOutlineThickness(selected ? 5.f : 4.f);
        target.draw(frame);
    }

    // 选中时添加阴影遮罩效果
    if (selected) {
        sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
        glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(255, 230, 100, 100));
        glow.setOutlineThickness(6.f);
        target.draw(glow);
    }
}
