#include "BattleRewardScene.h"
#include "CardTooltip.h"

#include "MapScene.h"

#include <algorithm>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace {
constexpr float LogicalWidth = 1280.f;
constexpr float LogicalHeight = 720.f;
constexpr float ChoiceW = 175.f;
constexpr float ChoiceH = 97.f;
constexpr float ChoiceGap = 18.f;
constexpr float ChoiceY = 276.f;

constexpr float ConfirmButtonH = 56.f;
constexpr float ConfirmButtonW = ConfirmButtonH * (504.f / 195.f);

} // namespace

// ===== 布局计算（运行时根据choiceCount_决定）=====
static float cardsTotalW(int choiceCount) {
    return static_cast<float>(choiceCount) * ChoiceW +
           static_cast<float>(choiceCount - 1) * ChoiceGap;
}
static float choiceX(int choiceCount) {
    return (LogicalWidth - cardsTotalW(choiceCount)) * 0.5f;
}
static float confirmButtonX() {
    return (LogicalWidth - ConfirmButtonW) * 0.5f;
}
static constexpr float ConfirmButtonY = 403.f;

// ===== 完整植物池 =====
std::vector<CardData> createPlantPool() {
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

// ===== 完整技能池 =====
std::vector<CardData> createSkillPool() {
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

// ===== 统计玩家已有的卡牌ID集合 =====
std::unordered_set<std::string> playerOwnedIds(const std::vector<CardData>& deck) {
    std::unordered_set<std::string> ids;
    for (const auto& card : deck) {
        ids.insert(card.id);
    }
    return ids;
}

// ===== 从池中随机挑选 n 张玩家没有的卡（永不从已拥有卡牌中补足）=====
std::vector<CardData> pickUnownedCards(std::vector<CardData> pool,
                                       const std::unordered_set<std::string>& owned,
                                       int n) {
    // 过滤掉已拥有的
    std::vector<CardData> filtered;
    for (auto& card : pool) {
        if (owned.find(card.id) == owned.end()) {
            filtered.push_back(std::move(card));
        }
    }
    // 洗牌
    std::shuffle(filtered.begin(), filtered.end(), std::mt19937(std::random_device{}()));
    // 取前n张（不足n张就只显示可用数量）
    if (static_cast<int>(filtered.size()) > n) {
        filtered.resize(static_cast<std::size_t>(n));
    }
    return filtered;
}

// ===== 从植物池和技能池混合池中挑选 n 张玩家没有的卡 =====
std::vector<CardData> pickUnownedMixed(const std::unordered_set<std::string>& owned, int n) {
    // 合并植物池和技能池
    std::vector<CardData> mixed;
    {
        auto plants = createPlantPool();
        for (auto& card : plants) {
            if (owned.find(card.id) == owned.end()) {
                mixed.push_back(std::move(card));
            }
        }
    }
    {
        auto skills = createSkillPool();
        for (auto& card : skills) {
            if (owned.find(card.id) == owned.end()) {
                mixed.push_back(std::move(card));
            }
        }
    }
    std::shuffle(mixed.begin(), mixed.end(), std::mt19937(std::random_device{}()));
    if (static_cast<int>(mixed.size()) > n) {
        mixed.resize(static_cast<std::size_t>(n));
    }
    return mixed;
}

BattleRewardScene::BattleRewardScene(AssetManager& assets, SceneManager& scenes,
                                     GameState& gameState, BattleType battleType)
    : assets_(assets),
      scenes_(scenes),
      gameState_(gameState),
      battleType_(battleType),
      choiceCount_(battleType == BattleType::Hard ? 3 : 2),
      phase_(RewardPhase::Plant),
      hoveredChoice_(-1),
      selectedChoice_(-1),
      hoverConfirm_(false) {
    assets_.loadTexture("draft_background", "assets/events/draft_background.png");
    assets_.loadTexture("confirm_button", "assets/events/confirm.png");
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
    preparePlantChoices();
}

void BattleRewardScene::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
    if (event.type == sf::Event::MouseMoved) {
        const sf::Vector2f mouse = window.mapPixelToCoords({event.mouseMove.x, event.mouseMove.y});
        hoveredChoice_ = choiceAt(mouse);
        hoverConfirm_ = isConfirmButton(mouse);
        return;
    }

    if (event.type == sf::Event::MouseButtonReleased &&
        event.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f mouse =
            window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        const int idx = choiceAt(mouse);
        if (idx >= 0) {
            selectedChoice_ = idx;
            return;
        }
        if (hoverConfirm_ && selectedChoice_ >= 0) {
            chooseCard(selectedChoice_);
            return;
        }
    }

    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Enter &&
        selectedChoice_ >= 0) {
        chooseCard(selectedChoice_);
    }
}

void BattleRewardScene::update(sf::Time) {
}

void BattleRewardScene::render(sf::RenderTarget& target) const {
    const sf::Texture* backgroundTexture = assets_.getTexture("draft_background");
    if (backgroundTexture) {
        sf::Sprite background(*backgroundTexture);
        const sf::Vector2u textureSize = backgroundTexture->getSize();
        background.setScale(LogicalWidth / static_cast<float>(textureSize.x),
                            LogicalHeight / static_cast<float>(textureSize.y));
        target.draw(background);
    } else {
        sf::RectangleShape background({LogicalWidth, LogicalHeight});
        background.setFillColor(sf::Color(38, 50, 48));
        target.draw(background);
    }

    sf::RectangleShape shade({LogicalWidth, LogicalHeight});
    shade.setFillColor(sf::Color(14, 18, 16, 126));
    target.draw(shade);

    // ===== 阶段标题 =====
    std::string titleText;
    std::string cardTypeLabel;
    const bool isHard = (battleType_ == BattleType::Hard);
    const int numChoices = choiceCount_;
    const std::string numStr = (numChoices == 3) ? "三" : "二";
    // 一个中文字符在 UTF-8 中占 3 字节，布局公式按每字节 6px 计算宽度，
    // 因此一个中文字符宽度 ≈ 3 * 6 = 18px
    constexpr float kCharUnitPx = 18.f;
    float titleOffsetX = 0.f;  // 阶段标题额外右移量（像素）

    if (phase_ == RewardPhase::Plant) {
        titleText = "战斗胜利！选择一张植物卡加入卡组";
        cardTypeLabel = "植物";
        titleOffsetX = 5.5f * kCharUnitPx;  // 右移 5.5 字符 ≈ 99px
    } else if (phase_ == RewardPhase::Skill) {
        titleText = "选择一张技能卡加入卡组";
        cardTypeLabel = "技能";
        titleOffsetX = 4.0f * kCharUnitPx;  // 右移 4 字符 ≈ 72px
    } else {
        titleText = "选择一张混合卡牌加入卡组";
        cardTypeLabel = "混合";
        titleOffsetX = 70.f;  // 混合标题右移 70px
    }
    {
        const float baseTitleX = LogicalWidth * 0.5f - static_cast<float>(titleText.size()) * 6.f;
        const float finalX = baseTitleX + titleOffsetX;
        // 调试日志：写入文件确认绘制坐标
        {
            std::ofstream dbg("reward_title_debug.txt", std::ios::app);
            dbg << "[REWARD_TITLE] phase="
                << (phase_ == RewardPhase::Plant ? "Plant" : phase_ == RewardPhase::Skill ? "Skill" : "Mixed")
                << " text=\"" << titleText << "\""
                << " baseX=" << baseTitleX
                << " offsetX=" << titleOffsetX
                << " finalX=" << finalX
                << std::endl;
        }
        drawLabel(target, titleText, {finalX, 190.f}, 24, sf::Color(238, 232, 212));
    }

    // ===== 阶段指示器 =====
    const sf::Color activeColor(252, 221, 97);
    const sf::Color inactiveColor(130, 120, 100);
    const sf::Color arrowColor(180, 170, 150);

    if (isHard) {
        // 困难：① 植物 → ② 技能 → ③ 混合
        drawLabel(target, "① 植物",
                  {LogicalWidth * 0.5f - 128.f, 218.f}, 18,
                  phase_ == RewardPhase::Plant ? activeColor : inactiveColor);
        drawLabel(target, "→",
                  {LogicalWidth * 0.5f - 54.f, 218.f}, 18, arrowColor);
        drawLabel(target, "② 技能",
                  {LogicalWidth * 0.5f - 26.f, 218.f}, 18,
                  phase_ == RewardPhase::Skill ? activeColor : inactiveColor);
        drawLabel(target, "→",
                  {LogicalWidth * 0.5f + 48.f, 218.f}, 18, arrowColor);
        drawLabel(target, "③ 混合",
                  {LogicalWidth * 0.5f + 72.f, 218.f}, 18,
                  phase_ == RewardPhase::Mixed ? activeColor : inactiveColor);
    } else {
        // 普通：① 植物 → ② 技能
        drawLabel(target, "① 植物",
                  {LogicalWidth * 0.5f - 72.f, 218.f}, 18,
                  phase_ == RewardPhase::Plant ? activeColor : inactiveColor);
        drawLabel(target, "→",
                  {LogicalWidth * 0.5f + 8.f, 218.f}, 18, arrowColor);
        drawLabel(target, "② 技能",
                  {LogicalWidth * 0.5f + 36.f, 218.f}, 18,
                  phase_ == RewardPhase::Skill ? activeColor : inactiveColor);
    }

    // ===== 无卡牌可选提示 =====
    if (choices_.empty()) {
        drawLabel(target, "当前无可获得卡牌",
                  {LogicalWidth * 0.5f - 80.f, ChoiceY + 30.f}, 22,
                  sf::Color(200, 180, 140));
        drawConfirmButton(target);
        drawHoverTip(target);
        return;
    }

    // ===== 绘制选择卡牌 =====
    for (int i = 0; i < static_cast<int>(choices_.size()); ++i) {
        drawChoiceCard(target, choices_[static_cast<std::size_t>(i)], choiceBounds(i),
                       hoveredChoice_ == i, selectedChoice_ == i);
    }

    drawConfirmButton(target);
    drawHoverTip(target);
}

int BattleRewardScene::choiceAt(sf::Vector2f point) const {
    for (int i = static_cast<int>(choices_.size()) - 1; i >= 0; --i) {
        if (choiceBounds(i).contains(point)) {
            return i;
        }
    }
    return -1;
}

sf::FloatRect BattleRewardScene::choiceBounds(int index) const {
    return {choiceX(choiceCount_) + static_cast<float>(index) * (ChoiceW + ChoiceGap),
            ChoiceY, ChoiceW, ChoiceH};
}

void BattleRewardScene::chooseCard(int index) {
    if (index < 0 || index >= static_cast<int>(choices_.size())) {
        return;
    }

    const bool isHard = (battleType_ == BattleType::Hard);

    if (phase_ == RewardPhase::Plant) {
        // 保存选中的植物卡
        chosenPlantCard_ = choices_[static_cast<std::size_t>(index)];
        // 进入技能选择阶段
        phase_ = RewardPhase::Skill;
        hoveredChoice_ = -1;
        selectedChoice_ = -1;
        prepareSkillChoices();
    } else if (phase_ == RewardPhase::Skill) {
        // 保存选中的技能卡
        chosenSkillCard_ = choices_[static_cast<std::size_t>(index)];
        if (isHard) {
            // 困难：进入混合选择阶段
            phase_ = RewardPhase::Mixed;
            hoveredChoice_ = -1;
            selectedChoice_ = -1;
            prepareMixedChoices();
        } else {
            // 普通：两张都选好了，完成奖励
            finishReward();
        }
    } else {
        // 混合阶段：完成奖励
        finishReward();
    }
}

void BattleRewardScene::preparePlantChoices() {
    std::vector<CardData> deck;
    if (scenes_.hasPlayerDeck()) {
        deck = scenes_.playerDeck();
    }
    const auto owned = playerOwnedIds(deck);
    choices_ = pickUnownedCards(createPlantPool(), owned, choiceCount_);

    // 若所有植物都已拥有，则choices_为空，render中显示"当前无可获得卡牌"
    // NOT falling back to owned cards - this is intentional
}

void BattleRewardScene::prepareSkillChoices() {
    std::vector<CardData> deck;
    if (scenes_.hasPlayerDeck()) {
        deck = scenes_.playerDeck();
    }
    // 将阶段1选中的植物卡也加入"已有"，防止同一次战斗中技能阶段抽到同名卡（理论上不会，但安全起见）
    auto owned = playerOwnedIds(deck);
    if (!chosenPlantCard_.id.empty()) {
        owned.insert(chosenPlantCard_.id);
    }
    choices_ = pickUnownedCards(createSkillPool(), owned, choiceCount_);
}

void BattleRewardScene::prepareMixedChoices() {
    std::vector<CardData> deck;
    if (scenes_.hasPlayerDeck()) {
        deck = scenes_.playerDeck();
    }
    // 排除已拥有 + 本场已选中的卡牌
    auto owned = playerOwnedIds(deck);
    if (!chosenPlantCard_.id.empty()) {
        owned.insert(chosenPlantCard_.id);
    }
    if (!chosenSkillCard_.id.empty()) {
        owned.insert(chosenSkillCard_.id);
    }
    choices_ = pickUnownedMixed(owned, choiceCount_);
}

void BattleRewardScene::finishReward() {
    std::vector<CardData> deck;
    if (scenes_.hasPlayerDeck()) {
        deck = scenes_.playerDeck();
    }

    // 加入植物卡（阶段1选择）
    if (!chosenPlantCard_.id.empty()) {
        deck.push_back(chosenPlantCard_);
    }

    // 加入技能卡（阶段2选择）
    if (!chosenSkillCard_.id.empty()) {
        deck.push_back(chosenSkillCard_);
    } else if (phase_ == RewardPhase::Skill && selectedChoice_ >= 0 &&
               selectedChoice_ < static_cast<int>(choices_.size())) {
        // 普通敌人：阶段2直接完成，chosenSkillCard_未设置，从choices_获取
        deck.push_back(choices_[static_cast<std::size_t>(selectedChoice_)]);
    }

    // 加入混合卡牌（阶段3选择，仅困难）
    if (phase_ == RewardPhase::Mixed && selectedChoice_ >= 0 &&
        selectedChoice_ < static_cast<int>(choices_.size())) {
        deck.push_back(choices_[static_cast<std::size_t>(selectedChoice_)]);
    }

    scenes_.setPlayerDeck(std::move(deck));
    scenes_.change(std::make_unique<MapScene>(assets_, scenes_, gameState_));
}

int BattleRewardScene::plantHealth(const std::string& id) const {
    if (id == "pea_shooter") return 10;
    if (id == "sunflower") return 15;
    if (id == "wall_nut") return 30;
    if (id == "melon_pult") return 16;
    if (id == "heavenly_peach") return 15;
    if (id == "potato_mine" || id == "cherry_bomb" || id == "gold_bloom" ||
        id == "ice_shroom") return 1;
    return 0;
}

const sf::Texture* BattleRewardScene::plantTexture(const std::string& id) const {
    if (id.empty()) return nullptr;
    return assets_.getTexture("plant_card_" + id);
}

const sf::Texture* BattleRewardScene::skillTexture(const std::string& id) const {
    if (id.empty()) return nullptr;
    return assets_.getTexture("skill_card_" + id);
}

void BattleRewardScene::drawChoiceCard(sf::RenderTarget& target, const CardData& card,
                                       sf::FloatRect bounds, bool hovered, bool selected) const {
    if (card.kind == CardKind::Plant) {
        const sf::Texture* texture = plantTexture(card.id);
        if (texture) {
            drawTexturedCard(target, *texture, bounds, -1, hovered, selected);
            return;
        }
    }

    if (card.kind == CardKind::Skill) {
        const sf::Texture* texture = skillTexture(card.id);
        if (texture) {
            drawTexturedCard(target, *texture, bounds, -1, hovered, selected);
            return;
        }
    }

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
    drawLabel(target, card.name, {bounds.left + 22.f, bounds.top + 44.f}, 24,
              sf::Color(245, 241, 216));
    drawLabel(target, card.description, {bounds.left + 22.f, bounds.top + 84.f}, 16,
              sf::Color(224, 226, 204));
    drawLabel(target, "阳光 " + std::to_string(card.cost),
              {bounds.left + bounds.width - 86.f, bounds.top + 10.f}, 15,
              sf::Color(252, 221, 97));

    if (selected) {
        sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
        glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(255, 230, 100, 100));
        glow.setOutlineThickness(6.f);
        target.draw(glow);
    }
}

void BattleRewardScene::drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
                                         sf::FloatRect bounds, int health, bool hovered,
                                         bool selected) const {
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

    if (selected) sprite.setColor(sf::Color(255, 255, 220, 255));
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

    if (hovered || selected) {
        sf::RectangleShape frame({bounds.width, bounds.height});
        frame.setPosition({bounds.left, bounds.top});
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(selected ? sf::Color(255, 236, 92) : sf::Color(255, 238, 120));
        frame.setOutlineThickness(selected ? 5.f : 4.f);
        target.draw(frame);
    }

    if (selected) {
        sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
        glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(255, 230, 100, 100));
        glow.setOutlineThickness(6.f);
        target.draw(glow);
    }
}

bool BattleRewardScene::isConfirmButton(sf::Vector2f point) const {
    return sf::FloatRect(confirmButtonX(), ConfirmButtonY, ConfirmButtonW, ConfirmButtonH)
        .contains(point);
}

void BattleRewardScene::drawConfirmButton(sf::RenderTarget& target) const {
    const float btnX = confirmButtonX();
    const sf::Texture* confirmTexture = assets_.getTexture("confirm_button");
    if (confirmTexture) {
        sf::Sprite confirm(*confirmTexture);
        confirm.setPosition({btnX, ConfirmButtonY});
        const float scaleX = ConfirmButtonW / static_cast<float>(confirmTexture->getSize().x);
        const float scaleY = ConfirmButtonH / static_cast<float>(confirmTexture->getSize().y);
        confirm.setScale(scaleX, scaleY);
        if (selectedChoice_ < 0) {
            confirm.setColor(sf::Color(255, 255, 255, 120));
        } else if (hoverConfirm_) {
            confirm.setColor(sf::Color(255, 255, 220, 255));
        }
        target.draw(confirm);
        return;
    }

    const sf::Font* font = assets_.getFont("default");
    sf::RectangleShape confirm({ConfirmButtonW, ConfirmButtonH});
    confirm.setPosition({btnX, ConfirmButtonY});
    confirm.setFillColor(selectedChoice_ < 0 ? sf::Color(100, 100, 100, 150)
                                             : (hoverConfirm_ ? sf::Color(140, 200, 90)
                                                              : sf::Color(110, 170, 70)));
    confirm.setOutlineColor(sf::Color(200, 230, 160));
    confirm.setOutlineThickness(3.f);
    target.draw(confirm);
    if (font) {
        // 确认按钮文本：根据阶段显示
        std::string confirmText;
        if (choices_.empty()) {
            // 无卡牌可选时显示跳过
            confirmText = (phase_ == RewardPhase::Mixed || 
                          (battleType_ == BattleType::Normal && phase_ == RewardPhase::Skill))
                              ? "完成奖励" : "跳过";
        } else if (phase_ == RewardPhase::Plant) {
            confirmText = "确认选择";
        } else if (phase_ == RewardPhase::Skill && battleType_ == BattleType::Hard) {
            confirmText = "确认选择";
        } else {
            confirmText = "完成奖励";
        }
        sf::String text = sf::String::fromUtf8(confirmText.begin(), confirmText.end());
        sf::Text label(text, *font, 20);
        sf::FloatRect lb = label.getLocalBounds();
        label.setOrigin({lb.left + lb.width * 0.5f, lb.top + lb.height * 0.5f});
        label.setPosition({btnX + ConfirmButtonW * 0.5f,
                           ConfirmButtonY + ConfirmButtonH * 0.5f});
        label.setFillColor(selectedChoice_ < 0 ? sf::Color(180, 180, 180) : sf::Color(245, 241, 216));
        target.draw(label);
    }
}

void BattleRewardScene::drawHoverTip(sf::RenderTarget& target) const {
    if (hoveredChoice_ < 0 || hoveredChoice_ >= static_cast<int>(choices_.size())) {
        return;
    }
    const sf::Font* font = assets_.getFont("default");
    if (!font) return;

    const auto& card = choices_[static_cast<std::size_t>(hoveredChoice_)];
    sf::FloatRect cardBounds = choiceBounds(hoveredChoice_);
    CardTooltip::drawCardTooltip(target, *font, card.name, card.description,
                                 cardBounds, LogicalWidth, LogicalHeight);
}

void BattleRewardScene::drawLabel(sf::RenderTarget& target, const std::string& text,
                                  sf::Vector2f position, unsigned size, sf::Color color) const {
    const sf::Font* font = assets_.getFont("default");
    if (!font) return;

    sf::String content = sf::String::fromUtf8(text.begin(), text.end());
    sf::Text label(content, *font, size);
    label.setPosition(position);
    label.setFillColor(color);
    target.draw(label);
}
