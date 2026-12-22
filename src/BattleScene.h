#pragma once

#include "AssetManager.h"
#include "Card.h"
#include "DeckManager.h"
#include "GameState.h"
#include "Scene.h"
#include "SceneManager.h"

#include <SFML/Graphics.hpp>

#include <random>
#include <string>
#include <vector>

class BattleScene : public Scene {
public:
    // ===== 新增：战斗节点类型枚举 =====
    enum class BattleType {
        Normal,   // 普通敌人：8个僵尸（普通、豌豆、幽灵）
        Hard,     // 困难敌人：3个精英 + 5个普通 = 8个
        Boss,     // Boss：1个Boss + 10个其他
    };

    // ===== 修改：构造函数增加GameState引用和战斗类型 =====
    BattleScene(AssetManager& assets, SceneManager& scenes, GameState& gameState, BattleType battleType);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window) override;
    void update(sf::Time delta) override;
    void render(sf::RenderTarget& target) const override;

private:
    enum class PlantType {
        None,
        PeaShooter,
        Sunflower,
        WallNut,
        PotatoMine,
        CherryBomb,
        MelonPult,
        GoldBloom,
        IceShroom,
        HeavenlyPeach,
        RevengeMushroom,
    };

    enum class ZombieType {
        None,
        Normal,
        Pea,
        Ghost,
        PoleVault,
        Bucket,
        Boss,
    };

    enum class TurnPhase { Idle, AnimatingSunflowers, AnimatingCard, AnimatingBattle, AnimatingSonicBoom };

    struct ExplosionAnimation {
        sf::Vector2f position;
        float elapsed = 0.f;
        float duration = 1.0f;  // 显示时长（秒）
    };

    // ===== 西瓜投手飞溅特效 =====
    struct SplashEffect {
        sf::Vector2f center;       // 飞溅圆心（屏幕坐标）
        float elapsed = 0.f;
        float duration = 0.55f;    // 显示时长
        float maxRadius = 75.f;    // 最大扩散半径
    };

    // ===== 伤害浮字动画 =====
    struct DamageNumber {
        sf::Vector2f position;   // 起始屏幕坐标（卡牌上方）
        std::string text;        // 显示文本，如"-3"
        float elapsed = 0.f;
        float duration = 0.75f;  // 显示时长
        sf::Color color = sf::Color(255, 80, 80);
    };

    // ===== 治疗浮字动画（绿色 +6）=====
    struct HealNumber {
        sf::Vector2f position;   // 起始屏幕坐标
        std::string text;        // 显示文本，如"+6"
        float elapsed = 0.f;
        float duration = 0.9f;
        sf::Color color = sf::Color(80, 220, 100);
    };

    // ===== 碰撞冲刺动画（僵尸/植物卡牌位移动画） =====
    struct ChargeAnimation {
        bool isZombie = true;   // true=僵尸冲向植物, false=植物冲向僵尸
        int attackerIndex = -1; // 攻击者在 plants_/zombies_ 中的索引
        int targetIndex = -1;   // 目标在 plants_/zombies_ 中的索引
        sf::Vector2f basePos;   // 攻击者的原始屏幕坐标
        sf::Vector2f targetPos; // 目标的屏幕坐标
        sf::Vector2f returnPos; // 回位目标（原位前一格）
        float elapsed = 0.f;
        float duration = 0.75f; // 完整来回动画时长（0.38s冲+0.37s回）
        int damageAmount = 0;   // 伤害数值（用于触发伤害计算）
        bool damageApplied = 0; // 是否已经执行了伤害计算
    };

    // ===== 连击冲刺动画（幽灵僵尸赋予连击后的两次攻击动画）=====
    struct ComboChargeAnim {
        int attackerIndex = -1;      // 僵尸索引
        int targetIndex = -1;        // 植物索引
        sf::Vector2f basePos;        // 僵尸原始位置
        sf::Vector2f targetPos;      // 植物位置
        float elapsed = 0.f;
        float duration = 1.5f;       // 总动画时长（两击）
        int damageAmount = 0;        // 每次攻击伤害
        bool firstDamageApplied = false;
        bool secondDamageApplied = false;
    };

    // 樱桃炸弹多帧爆炸动画
    struct CherryBombAnim {
        sf::Vector2f position;
        float elapsed = 0.f;
        float duration = 1.1f;  // 11帧 × 0.1秒/帧
    };

    // ===== 音爆动画 =====
    struct SonicBoomAnim {
        float elapsed = 0.f;
        float duration = 1.2f;       // 总动画时长
        int shakeCount = 3;          // 摇晃次数
        float shakeAmplitude = 10.f; // 摇晃像素幅度
    };

    // ===== 攻击卡抖动动画 =====
    struct AttackShakeAnim {
        int zombieIndex = -1;         // 被攻击的僵尸索引
        int cardIndex = -1;           // 动画结束后要移除的卡牌索引
        float elapsed = 0.f;
        float duration = 0.5f;        // 总动画时长
        int shakeCount = 4;           // 摇晃次数
        float shakeAmplitude = 8.f;   // 摇晃像素幅度
    };

    // ===== 幽灵飘浮动画（幽灵僵尸死亡后飘到被赋予连击的僵尸位置）=====
    struct GhostFloatAnim {
        int targetZombieIndex = -1;   // 被赋予连击的僵尸索引
        sf::Vector2f startPos;        // 幽灵僵尸死亡位置
        sf::Vector2f endPos;          // 目标僵尸位置
        float elapsed = 0.f;
        float duration = 1.0f;        // 飘浮动画总时长
        bool finished = false;        // 动画是否结束
    };

    struct SunAnimation {
        sf::Vector2f startPos;
        sf::Vector2f endPos;
        float delay = 0.f;       // 每个向日葵动画的延迟启动时间
        float elapsed = 0.f;     // 动画实际开始后的流逝时间
        float duration = 1.2f;   // 动画总时长
        float arcHeight = 40.f;  // 抛物线弧高度（越大弧越高）
        float arcOffsetX = 0.f;  // 水平偏移量（用于路径差异化）
        int currentFrame = 0;
        float frameTimer = 0.f;
        bool started = false;
        bool collected = false;
    };

    struct HandCard {
        std::string id;
        std::string name;
        std::string shortName;
        std::string description;
        CardKind kind = CardKind::Plant;
        int cost = 0;
        int health = 0;
        bool exhaust = false;
        bool dissolving = false;   // 正在消散中（渐隐动画）
        float dissolveAlpha = 1.0f; // 当前透明度（1=不透明, 0=完全消失）
        sf::Color color;
    };

    struct PlantUnit {
        bool occupied = false;
        PlantType type = PlantType::None;
        std::string cardId;
        std::string name;
        std::string shortName;
        int maxHealth = 0;
        int health = 0;
        int attack = 0;
        int armor = 0;
        int age = 0;
        bool consumable = false;  // 消耗型植物（死亡后不进弃牌堆）
        bool mobileRoots = false; // 活动根须标记：可在全局自由移动
        bool sunProducer = false;  // 光合改造标记：每回合产生一个阳光
        bool healer = false;       // 仙桃标记：每回合治疗血量比例最低的友方植物6点生命
        bool mature = true;       // 土豆雷成熟状态（默认true，其他植物不受影响）
        bool dissolving = false;   // 正在消散中（渐隐动画）
        float dissolveAlpha = 1.0f; // 当前透明度
        CardData sourceCard;      // 死亡时用于放回牌堆的卡牌数据
        sf::Color color = sf::Color::White;
    };

    struct ZombieUnit {
        int id = 0;              // 唯一标识符，用于调试日志
        bool occupied = false;
        ZombieType type = ZombieType::None;
        std::string name;
        std::string shortName;
        std::string description;
        int maxHealth = 0;
        int health = 0;
        int armor = 0;
        int attack = 0;
        int range = 1;
        int move = 1;
        bool frozenControl = false;     // 冻结控制：本回合不能移动/攻击（一次性）
        bool frostVulnerable = false;   // 冰冻易伤：受到技能伤害加倍，持续到死亡
        bool everFrozen = false;        // 曾被冻结：coding贴图持续到死亡
        int extraAttacks = 0;
        int lastActionTurn = 0;
        bool hitThisTurn = false;       // 受击后换行标记（Boss/简笔僵尸）
        int turnsOnField = 0;           // 在场存活回合计数（Boss/简笔僵尸成长）
        int previousHealth = -1;        // 上一回合结束时的血量（-1表示未记录，Boss用于判断是否受击）
        bool dissolving = false;   // 正在消散中（渐隐动画）
        float dissolveAlpha = 1.0f; // 当前透明度
        bool countedAsResolved = false;  // 是否已计入resolvedZombieCount（避免重复统计）
        sf::Color color = sf::Color::White;
    };

    struct PlantTurnResult {
        int baseSun = 0;
        int sunflowerBonus = 0;
        int sunGained = 0;
    };

    struct SpawnResult {
        ZombieType type = ZombieType::None;
        int preferredRow = -1;
        int row = -1;
        int col = -1;
        bool spawned = false;
        bool blocked = false;
    };

    struct TurnResult {
        int sunGained = 0;
        int zombieActions = 0;
        int plantShots = 0;
        int cardsDiscarded = 0;
        int cardsDrawn = 0;
        SpawnResult spawn;
        bool battleLost = false;
        bool battleWon = false;  // ===== 新增：战斗胜利 =====
    };

    struct PendingCardAction {
        int sunToGrant = 0;
        int cardIndex = -1;         // 要移除的卡牌索引
        std::string message;        // 动画完成后显示的消息
    };

    sf::Vector2i cellAt(sf::Vector2f point) const;
    int cardAt(sf::Vector2f point) const;
    sf::FloatRect cardBounds(int index) const;
    bool isEndTurnButton(sf::Vector2f point) const;
    bool isExitButton(sf::Vector2f point) const;
    bool playCardOnCell(int cardIndex, sf::Vector2i cell);
    bool canTargetCell(const HandCard& card, sf::Vector2i cell) const;
    bool isPlayerCell(sf::Vector2i cell) const;
    bool isEnemyCell(sf::Vector2i cell) const;
    bool isPreviewCell(sf::Vector2i cell) const;
    int cellIndex(sf::Vector2i cell) const;
    void removeCard(int cardIndex);

    HandCard createHandCard(const CardData& card) const;
    CardData createCardData(const HandCard& card) const;
    PlantUnit createPlant(const HandCard& card) const;
    ZombieUnit createZombie(ZombieType type);
    void initializeDeck();
    void drawOpeningHand();
    int drawNewHand();
    int discardRemainingHand();
    void moveCardToDeckPile(const HandCard& card);
    ZombieType nextZombieType() const;
    ZombieType zombieTypeAtCursor(int cursor) const;
    void buildSpawnSequence();  // 预生成僵尸生成序列（确保精英随机分散）
    SpawnResult spawnZombie(ZombieType type, int preferredRow);
    SpawnResult spawnNextZombie();
    void advanceTurn();
    void updateSpawnPreview();
    int resolvePlantGrowth();
    void startSunAnimationPhase();
    void startCardSunAnimation(sf::Vector2f startPos, int count, int sunToGrant, int cardIndex, const std::string& message);
    void updateSunAnimation(float dt);
    void finalizeTurn();
    void drawSunAnimations(sf::RenderTarget& target) const;
    PlantTurnResult resolvePlantGrowthAndIncome();
    int resolveZombieActions();
    int resolvePlantActions();
    bool resolveZombieActionAt(int row, int col);
    bool tryZombieRangedAttack(int row, int col);
    bool resolveZombieAdvance(int row, int col);
    void resolveZombieBreakthrough(int index);
    bool resolveZombiePlantCollision(int zombieIndex, int plantIndex);
    bool moveZombie(int fromIndex, int toIndex);
    bool resolvePeaShooterAttackAt(int row, int col);
    bool resolveMelonPultAttackAt(int row, int col);
    int damageZombiesInArea(int centerRow, int centerCol, int amount, bool skillDamage = false);
    int damageAllZombies(int amount, bool skillDamage = false);
    void freezeZombiesInRow(int row, int turns);
    void clearTurnSelectionState();
    void updateTurnMessage(const TurnResult& result);
    bool isBattleLost() const;
    bool isBattleWon() const;  // ===== 新增：战斗胜利判断 =====
    bool canBattleWin() const;   // 完整胜利条件检查（含预备列+待生成+resolved）
    int countAliveZombieIncludingPreview() const; // 统计含第5列的所有存活僵尸
    int countAlivePreviewZombies() const;         // 统计第5列存活僵尸
    bool hasPendingSpawnZombie() const;           // 是否还有待生成僵尸
    static bool isEliteZombieType(ZombieType type);  // 判断是否为精英僵尸
    static bool isNormalZombieType(ZombieType type); // 判断是否为普通僵尸(Normal/Pea/Ghost)
    std::string zombieTypeName(ZombieType type) const;
    int findNearestZombieInRow(int row, int minCol) const;
    int findNearestPlantInRow(int row, int fromCol, int range) const;
    bool damagePlantAt(int index, int amount);
    bool damageZombieAt(int index, int amount, bool skillDamage = false);
    void handleZombieDeath(int index, ZombieUnit deadZombie);
    int grantArmorToOtherPlants(int sourceIndex, int armor);
    bool movePlantUnit(int fromIndex, int toIndex);

    int countSunflowers() const;
    int countSunProducers() const;  // 光合改造植物数量
    int countPeaShooters() const;
    int countZombies() const;
    std::string nextZombieName() const;
    const sf::Texture* plantCardTexture(const std::string& cardId) const;
    const sf::Texture* skillCardTexture(const std::string& cardId) const;
    const sf::Texture* zombieCardTexture(ZombieType type) const;
    const sf::Texture* previewZombieCardTexture(ZombieType type) const;
    const sf::Texture* boardPlantTexture(const std::string& cardId) const;
    const sf::Texture* boardZombieTexture(ZombieType type) const;
    const sf::Texture* frozenZombieTexture(ZombieType type) const;

    void drawBackground(sf::RenderTarget& target) const;
    void drawGrid(sf::RenderTarget& target) const;
    void drawUnits(sf::RenderTarget& target) const;
    void drawPlant(sf::RenderTarget& target, const PlantUnit& plant, sf::Vector2f center, float alpha = 1.0f) const;
    void drawPlantStats(sf::RenderTarget& target, const PlantUnit& plant, sf::Vector2f topLeft) const;
    void drawZombie(sf::RenderTarget& target, const ZombieUnit& zombie, sf::Vector2f center, float alpha = 1.0f) const;
    void drawZombieStats(sf::RenderTarget& target, const ZombieUnit& zombie, sf::Vector2f topLeft) const;
    void drawHud(sf::RenderTarget& target) const;
    void drawSpawnPreview(sf::RenderTarget& target) const;
    void drawHand(sf::RenderTarget& target) const;
    void drawHoverTip(sf::RenderTarget& target) const;
    void drawCard(sf::RenderTarget& target, const HandCard& card, sf::FloatRect bounds,
                  bool selected, bool disabled, bool ghost, float alpha = 1.0f) const;
    void drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
                          sf::FloatRect bounds, bool selected, bool disabled,
                          bool ghost, int health, int attack = -1,
                          bool lightStatNumbers = false, float alpha = 1.0f,
                          float hpOffsetX = 0.f, float hpOffsetY = 0.f) const;
    void drawDragPreview(sf::RenderTarget& target) const;
    void drawLabel(sf::RenderTarget& target, const std::string& text, sf::Vector2f position,
                   unsigned size, sf::Color color, const std::string& fontId = "default") const;

    // 爆炸动画相关方法
    void startPotatoMineExplosion(int row, int col);
    void startCherryBombExplosion(int row, int col);
    void updateExplosionAnimation(float dt);
    void updateCherryBombExplosion(float dt);
    void drawExplosionAnimations(sf::RenderTarget& target) const;
    void drawCherryBombExplosions(sf::RenderTarget& target) const;

    // ===== 音爆动画相关方法 =====
    void startSonicBoomAnimation(int cardIndex);
    void updateSonicBoomAnimation(float dt);
    void finalizeSonicBoom();
    float getSonicBoomShakeOffset(float elapsed) const;

    // ===== 攻击卡抖动动画相关方法 =====
    void startAttackShakeAnimation(int zombieIndex, int cardIndex);
    void updateAttackShakeAnimation(float dt);
    void finalizeAttackShake();
    float getAttackShakeOffset(float elapsed) const;

    // ===== 幽灵飘浮动画相关方法 =====
    void startGhostFloatAnimation(int deadZombieIndex, int targetZombieIndex);
    void updateGhostFloatAnimation(float dt);
    void drawGhostFloatAnimation(sf::RenderTarget& target) const;

    // ===== 碰撞冲刺动画相关方法 =====
    void queueZombieChargeAttack(int zombieIndex, int plantIndex, int damage);
    void queuePlantChargeAttack(int plantIndex, int zombieIndex, int damage);
    void queueComboChargeAttack(int zombieIndex, int plantIndex, int damage);
    void updateBattleAnimations(float dt);
    void drawBattleAnimations(sf::RenderTarget& target) const;
    void drawDamageNumbers(sf::RenderTarget& target) const;
    void drawHealNumbers(sf::RenderTarget& target) const;
    void drawSplashEffects(sf::RenderTarget& target) const;
    void applyChargeAnimDamage(ChargeAnimation& anim);
    void applyComboChargeDamage(ComboChargeAnim& anim, int hitIndex);
    void bossRowSwap(int zombieIndex);  // Boss回合结束换行
    void processPendingGhostComboBuffs();  // 处理幽灵僵尸待处理连击效果
    void processRevengeBuffs();           // 处理复仇菇攻击力提升
    std::vector<int> predictSurvivingZombies(int deadGhostIndex);  // 预测本回合结束后仍存活的僵尸
    void simulateDamageToZombie(std::vector<ZombieUnit>& simZombies, int index, int amount);  // 在模拟副本上扣血
    sf::Vector2f cellCenter(int index) const;
    void runDeferredBattleSequence();
    void runNextBattleAction();
    void maturePotatoMines();

    AssetManager& assets_;
    SceneManager& scenes_;
    GameState& gameState_; // ===== 新增：全局状态引用 =====
    DeckManager deck_;
    sf::Vector2i hoveredCell_;
    sf::Vector2i selectedCell_;
    sf::Vector2f mousePosition_;
    bool hoverEndTurn_;
    bool hoverExit_;
    bool draggingCard_;
    int selectedCard_;
    int draggedCard_;
    int hoveredCard_;
    sf::Vector2i pendingRootSource_;
    sf::Vector2i pendingFreeMove_;    // 自由移动：选中的待移动植物格（-1,-1表示未选中）
    sf::Vector2i pendingMagicChange_; // 魔术把戏：第一个选中的僵尸位置（-1,-1表示未选中）
    int turn_;
    int sun_;
    int life_;
    int spawnedZombies_;
    int defeatedZombies_;
    int escapedZombies_;
    int spawnCursor_;
    int nextZombieId_ = 1;       // 僵尸唯一ID分配器
    // ===== 新增：战斗胜利相关 =====
    BattleType battleType_;     // 战斗类型
    int totalZombies_;          // 应生成的总僵尸数量（包含额外精英僵尸）
    mutable int extraEliteZombiesToSpawn_; // 还需在流程中生成的额外精英僵尸数（坏事件A）
    mutable int hardEliteToSpawn_;      // 困难节点还需生成的精英僵尸数（随机分散）
    std::vector<ZombieType> spawnSequence_; // 预生成的僵尸生成序列（用于确保精英随机分散）
    // ===== 僵尸生成数量细分控制 =====
    int resolvedZombieCount_ = 0;   // 已处理完的僵尸总数（击杀+突破）
    int spawnedEliteZombieCount_ = 0;  // 已生成的精英僵尸数（困难/Boss节点）
    int spawnedNormalZombieCount_ = 0; // 已生成的普通僵尸数（困难节点区分用）
    bool bossSpawned_ = false;        // Boss已生成标记
    int spawnedBossOtherZombieCount_ = 0; // Boss节点已生成的其他僵尸数（不含Boss）
    bool battleWon_;            // 战斗胜利标志
    float victoryTimer_;         // 胜利后自动返回地图的计时器
    float gameOverTimer_;        // 失败后自动跳转游戏结束场景的计时器
    bool pendingGameOver_ = false;  // 标记：需要在update中安全切换到GameOverScene
    // ===== 新增：僵尸生成时机相关 =====
    int turnsSinceLastSpawn_;    // 距离上次生成僵尸的回合数
    int spawnInterval_;         // 当前生成间隔（1-2回合）
    int zombiesToSpawn_;        // 本轮需要生成的僵尸数量（1-3只）
    int nextSpawnRow_;          // 下一只僵尸预定生成的行号（与预览列保持一致）
    int pendingFreezeRow_ = -1;  // 寒冰菇延迟冻结：存储待冻结的行号，回合结算时执行
    ZombieUnit nextSpawnUnit_;  // 下一只僵尸的完整实体缓存（预览与生成共用同一份）
    // ===== 新增：回合阶段 =====
    TurnPhase turnPhase_ = TurnPhase::Idle;
    // ===== 新增：阳光动画 =====
    const std::vector<sf::Texture>* sunAnimTextures_ = nullptr;  // 指向AssetManager中的阳光动画帧
    std::vector<SunAnimation> sunAnims_;         // 当前播放的阳光动画列表（并行）
    int pendingSunCount_ = 0;                     // 动画开始时的向日葵数量（用于消息）
    PendingCardAction pendingAction_;              // 卡牌动画完成后的待处理动作
    // ===== 爆炸动画 =====
    sf::Texture explosionTexture_;
    sf::Texture potatoMineReadyTexture_;  // 土豆雷未成熟素材
    std::vector<ExplosionAnimation> explosions_;
    // ===== 樱桃炸弹爆炸动画 =====
    std::vector<sf::Texture> boomFrames_;           // Boom/1~11.png
    std::vector<CherryBombAnim> cherryExplosions_;   // 活跃的樱桃炸弹动画
    // ===== 碰撞冲刺动画 =====
    std::vector<ChargeAnimation> chargeAnims_;      // 当前活跃的冲刺动画列表
    std::vector<ComboChargeAnim> comboChargeAnims_; // 当前活跃的连击冲刺动画列表
    std::vector<DamageNumber> damageNumbers_;       // 当前活跃的伤害浮字列表
    std::vector<HealNumber>   healNumbers_;          // 当前活跃的治疗浮字列表
    std::vector<SplashEffect> splashEffects_;       // 当前活跃的西瓜飞溅特效列表
    // ===== 音爆动画 =====
    SonicBoomAnim sonicBoomAnim_;                    // 音爆摇晃动画状态
    bool sonicBoomActive_ = false;                   // 音爆动画是否激活
    int sonicBoomCardIndex_ = -1;                    // 动画结束后要移除的卡牌索引
    std::vector<int> sonicBoomZombieIndices_;        // 参与摇晃的僵尸索引列表
    // ===== 攻击卡抖动动画 =====
    AttackShakeAnim attackShakeAnim_;                 // 攻击卡抖动动画状态
    bool attackShakeActive_ = false;                 // 攻击卡抖动动画是否激活
    // ===== 幽灵飘浮动画 =====
    GhostFloatAnim ghostFloatAnim_;                   // 幽灵飘浮动画状态
    bool ghostFloatActive_ = false;                   // 幽灵飘浮动画是否激活
    // ===== 战斗动画序列（延迟执行的战斗动作队列） =====
    struct BattleAction {
        enum class Type { ZombieAttack, PlantAttack, ZombieMove, FinalizeTurn } type;
        int row = -1;
        int col = -1;
    };
    std::vector<BattleAction> battleActionQueue_;   // 待执行的战斗动作队列
    bool battleAnimRunning_ = false;                // 是否有动画正在播放
    std::string message_;
    std::vector<HandCard> hand_;
    std::vector<PlantUnit> plants_;
    std::vector<ZombieUnit> zombies_;
    std::vector<ZombieUnit> previewZombies_; // 第5列预览僵尸（不参与战斗）
    // ===== 幽灵僵尸连击效果暂存 =====
    int pendingGhostComboBuffCount_ = 0;  // 待处理的幽灵僵尸连击效果数量
    // ===== 复仇菇死亡计数暂存 =====
    int pendingFriendlyDeaths_ = 0;       // 待处理的友方死亡数量

    // ===== Boss受伤标记：本回合是否受到过伤害 =====
    bool bossDamagedThisTurn_ = false;  // 当Boss在植物攻击阶段受到伤害时设为true，回合结束前触发一次位移

    // ===== 随机数生成器 =====
    mutable std::mt19937 rng_{std::random_device{}()};

    // ===== 牌堆查看面板 =====
    enum class PileViewType { None, DrawPile, DiscardPile };
    PileViewType pileViewType_ = PileViewType::None;  // 当前查看的牌堆类型
    float pileViewScrollOffset_ = 0.f;                 // 滚动偏移
    int pileViewHoveredCard_ = -1;                     // 悬停的卡牌索引

    bool isDrawPileIcon(sf::Vector2f point) const;
    bool isDiscardPileIcon(sf::Vector2f point) const;
    bool isPileViewCloseArea(sf::Vector2f point) const;
    void drawPileViewPanel(sf::RenderTarget& target) const;
    void handlePileViewScroll(float delta);

    // ===== 卡牌纹理获取（与MapScene一致） =====
    const sf::Texture* plantTexture(const std::string& id) const;
    const sf::Texture* skillTexture(const std::string& id) const;
    void drawChoiceCard(sf::RenderTarget& target, const CardData& card,
                        sf::FloatRect bounds, bool hovered, bool selected) const;
    void drawPileCardImage(sf::RenderTarget& target, const sf::Texture& texture,
                          sf::FloatRect bounds, int health, bool hovered, bool selected) const;
};
