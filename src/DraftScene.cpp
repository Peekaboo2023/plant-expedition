#include "DraftScene.h"
#include "CardTooltip.h"

#include "MapScene.h"

#include <algorithm>
#include <memory>
#include <random>
#include <string>
#include <unordered_set>

namespace {
constexpr int ChoiceCount = 3;
constexpr float LogicalWidth = 1280.f;
constexpr float LogicalHeight = 720.f;
constexpr float ChoiceW = 260.f;
constexpr float ChoiceH = 144.f;
constexpr float ChoiceGap = 28.f;
constexpr float ChoiceX = 222.f;
constexpr float ChoiceY = 250.f;

// ===== 确认按钮常量（与MapScene统一，按原图504x195比例） =====
constexpr float ConfirmButtonH = 56.f;
constexpr float ConfirmButtonW = ConfirmButtonH * (504.f / 195.f);
constexpr float ConfirmButtonX = (LogicalWidth - ConfirmButtonW) * 0.5f;
constexpr float ConfirmButtonY = 460.f;

std::vector<CardData> createBaseDeck() {
    return {
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"sunflower", "向日葵", CardTooltip::getCardDescription("sunflower"), CardKind::Plant, 1, false},
        {"mobile_roots", "活动根须", CardTooltip::getCardDescription("mobile_roots"), CardKind::Skill, 1, true},
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack", "攻击", CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend", "防御", CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
    };
}

std::vector<CardData> createPlantPool() {
    return {
        {"pea_shooter", "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"sunflower", "向日葵", CardTooltip::getCardDescription("sunflower"), CardKind::Plant, 1, false},
        {"wall_nut", "坚果墙", CardTooltip::getCardDescription("wall_nut"), CardKind::Plant, 1, false},
        {"potato_mine", "土豆雷", CardTooltip::getCardDescription("potato_mine"), CardKind::Plant, 1, true},
        {"cherry_bomb", "樱桃炸弹", CardTooltip::getCardDescription("cherry_bomb"), CardKind::Plant, 3, true},
        {"melon_pult", "西瓜投手", CardTooltip::getCardDescription("melon_pult"), CardKind::Plant, 4, true},
        {"gold_bloom", "黄金蓓蕾", CardTooltip::getCardDescription("gold_bloom"), CardKind::Plant, 0, false},
        {"ice_shroom", "寒冰菇", CardTooltip::getCardDescription("ice_shroom"), CardKind::Plant, 4, true},
        {"heavenly_peach", "仙桃", CardTooltip::getCardDescription("heavenly_peach"), CardKind::Plant, 2, true},
        {"revenge", "复仇菇", CardTooltip::getCardDescription("revenge"), CardKind::Plant, 2, true},
    };
}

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

std::vector<CardData> chooseRandomCards(std::vector<CardData> pool) {
    std::shuffle(pool.begin(), pool.end(), std::mt19937(std::random_device{}()));
    if (pool.size() > ChoiceCount) {
        pool.resize(ChoiceCount);
    }
    return pool;
}
} // namespace

// ===== 修改：构造函数增加GameState引用 =====
DraftScene::DraftScene(AssetManager& assets, SceneManager& scenes, GameState& gameState)
    : assets_(assets),
      scenes_(scenes),
      gameState_(gameState),
      step_(Step::PlantChoice),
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
    // 技能卡纹理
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
    prepareChoices();
}

void DraftScene::handleEvent(const sf::Event& event, const sf::RenderWindow& window) {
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
        // 点击卡牌：选中但不立即确认
        const int idx = choiceAt(mouse);
        if (idx >= 0) {
            selectedChoice_ = idx;
            return;
        }
        // 点击确认按钮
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

void DraftScene::update(sf::Time) {
}

void DraftScene::render(sf::RenderTarget& target) const {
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

    drawLabel(target, step_ == Step::PlantChoice ? "选择一张植物牌加入初始牌组"
                                                 : "选择一张技能牌加入初始牌组",
              {LogicalWidth * 0.5f - 162.f, 180.f}, 24, sf::Color(238, 232, 212));

    for (int i = 0; i < static_cast<int>(choices_.size()); ++i) {
        drawChoiceCard(target, choices_[static_cast<std::size_t>(i)], choiceBounds(i),
                       hoveredChoice_ == i, selectedChoice_ == i);
    }

    drawConfirmButton(target);
    drawHoverTip(target);
}

int DraftScene::choiceAt(sf::Vector2f point) const {
    for (int i = static_cast<int>(choices_.size()) - 1; i >= 0; --i) {
        if (choiceBounds(i).contains(point)) {
            return i;
        }
    }
    return -1;
}

sf::FloatRect DraftScene::choiceBounds(int index) const {
    return {ChoiceX + static_cast<float>(index) * (ChoiceW + ChoiceGap),
            ChoiceY, ChoiceW, ChoiceH};
}

void DraftScene::chooseCard(int index) {
    if (index < 0 || index >= static_cast<int>(choices_.size())) {
        return;
    }

    draftedCards_.push_back(choices_[static_cast<std::size_t>(index)]);
    if (step_ == Step::PlantChoice) {
        step_ = Step::SkillChoice;
        hoveredChoice_ = -1;
        selectedChoice_ = -1;
        hoverConfirm_ = false;
        prepareChoices();
        return;
    }

    finishDraft();
}

void DraftScene::prepareChoices() {
    auto pool = step_ == Step::PlantChoice ? createPlantPool() : createSkillPool();

    // 排除初始牌组中已有的卡牌
    const auto baseDeck = createBaseDeck();
    std::unordered_set<std::string> existingIds;
    for (const auto& card : baseDeck) {
        existingIds.insert(card.id);
    }

    // 过滤掉已有的卡牌
    std::vector<CardData> filteredPool;
    for (auto& card : pool) {
        if (existingIds.find(card.id) == existingIds.end()) {
            filteredPool.push_back(std::move(card));
        }
    }

    // 植物选择阶段排除樱桃炸弹（太强，初始卡牌抽取中不应出现）
    if (step_ == Step::PlantChoice) {
        filteredPool.erase(
            std::remove_if(filteredPool.begin(), filteredPool.end(),
                           [](const CardData& card) { return card.id == "cherry_bomb"; }),
            filteredPool.end());
    }

    choices_ = chooseRandomCards(std::move(filteredPool));
}

void DraftScene::finishDraft() {
    std::vector<CardData> deck = createBaseDeck();
    deck.insert(deck.end(), draftedCards_.begin(), draftedCards_.end());
    scenes_.setPlayerDeck(std::move(deck));
    // ===== 修改：传递GameState引用 =====
    scenes_.change(std::make_unique<MapScene>(assets_, scenes_, gameState_));
}

int DraftScene::plantHealth(const std::string& id) const {
    if (id == "pea_shooter") {
        return 10;
    }
    if (id == "sunflower") {
        return 15;
    }
    if (id == "wall_nut") {
        return 30;
    }
    if (id == "melon_pult") {
        return 16;
    }
    if (id == "heavenly_peach") {
        return 15;
    }
    if (id == "potato_mine" || id == "cherry_bomb" || id == "gold_bloom" ||
        id == "ice_shroom") {
        return 1;
    }
    return 0;
}

const sf::Texture* DraftScene::plantTexture(const std::string& id) const {
    if (id.empty()) {
        return nullptr;
    }
    return assets_.getTexture("plant_card_" + id);
}

const sf::Texture* DraftScene::skillTexture(const std::string& id) const {
    if (id.empty()) {
        return nullptr;
    }
    return assets_.getTexture("skill_card_" + id);
}

void DraftScene::drawChoiceCard(sf::RenderTarget& target, const CardData& card,
                                sf::FloatRect bounds, bool hovered, bool selected) const {
    if (card.kind == CardKind::Plant) {
        const sf::Texture* texture = plantTexture(card.id);
        if (texture) {
            drawTexturedCard(target, *texture, bounds, plantHealth(card.id), hovered, selected);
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

    // Fallback：无纹理时手绘卡牌
    sf::RectangleShape shape({bounds.width, bounds.height});
    shape.setPosition({bounds.left, bounds.top});
    sf::Color fill = sf::Color(66, 74, 128);
    if (selected) {
        fill = sf::Color(100, 110, 170);
    }
    shape.setFillColor(fill);
    sf::Color outline = hovered ? sf::Color(255, 238, 120) : sf::Color(224, 210, 144);
    if (selected) {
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

    // 选中时添加外发光
    if (selected) {
        sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
        glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(255, 230, 100, 100));
        glow.setOutlineThickness(6.f);
        target.draw(glow);
    }
}

void DraftScene::drawTexturedCard(sf::RenderTarget& target, const sf::Texture& texture,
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

    // 悬停/选中边框
    if (hovered || selected) {
        sf::RectangleShape frame({bounds.width, bounds.height});
        frame.setPosition({bounds.left, bounds.top});
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineColor(selected ? sf::Color(255, 236, 92) : sf::Color(255, 238, 120));
        frame.setOutlineThickness(selected ? 5.f : 4.f);
        target.draw(frame);
    }

    // 选中时添加外发光
    if (selected) {
        sf::RectangleShape glow({bounds.width + 12.f, bounds.height + 12.f});
        glow.setPosition({bounds.left - 6.f, bounds.top - 6.f});
        glow.setFillColor(sf::Color::Transparent);
        glow.setOutlineColor(sf::Color(255, 230, 100, 100));
        glow.setOutlineThickness(6.f);
        target.draw(glow);
    }
}

bool DraftScene::isConfirmButton(sf::Vector2f point) const {
    return sf::FloatRect(ConfirmButtonX, ConfirmButtonY, ConfirmButtonW, ConfirmButtonH)
        .contains(point);
}

void DraftScene::drawConfirmButton(sf::RenderTarget& target) const {
    const sf::Texture* confirmTexture = assets_.getTexture("confirm_button");
    if (confirmTexture) {
        sf::Sprite confirm(*confirmTexture);
        confirm.setPosition({ConfirmButtonX, ConfirmButtonY});
        const float scaleX = ConfirmButtonW / static_cast<float>(confirmTexture->getSize().x);
        const float scaleY = ConfirmButtonH / static_cast<float>(confirmTexture->getSize().y);
        confirm.setScale(scaleX, scaleY);
        // 未选中时半透明，悬停时高亮
        if (selectedChoice_ < 0) {
            confirm.setColor(sf::Color(255, 255, 255, 120));
        } else if (hoverConfirm_) {
            confirm.setColor(sf::Color(255, 255, 220, 255));
        }
        target.draw(confirm);
        return;
    }

    // Fallback：无纹理时手绘
    const sf::Font* font = assets_.getFont("default");
    sf::RectangleShape confirm({ConfirmButtonW, ConfirmButtonH});
    confirm.setPosition({ConfirmButtonX, ConfirmButtonY});
    confirm.setFillColor(selectedChoice_ < 0 ? sf::Color(100, 100, 100, 150)
                                             : (hoverConfirm_ ? sf::Color(140, 200, 90)
                                                              : sf::Color(110, 170, 70)));
    confirm.setOutlineColor(sf::Color(200, 230, 160));
    confirm.setOutlineThickness(3.f);
    target.draw(confirm);
    if (font) {
        std::string confirmText = "确认";
        sf::String text = sf::String::fromUtf8(confirmText.begin(), confirmText.end());
        sf::Text label(text, *font, 20);
        sf::FloatRect lb = label.getLocalBounds();
        label.setOrigin({lb.left + lb.width * 0.5f, lb.top + lb.height * 0.5f});
        label.setPosition({ConfirmButtonX + ConfirmButtonW * 0.5f,
                           ConfirmButtonY + ConfirmButtonH * 0.5f});
        label.setFillColor(selectedChoice_ < 0 ? sf::Color(180, 180, 180) : sf::Color(245, 241, 216));
        target.draw(label);
    }
}

void DraftScene::drawHoverTip(sf::RenderTarget& target) const {
    if (hoveredChoice_ < 0 || hoveredChoice_ >= static_cast<int>(choices_.size())) {
        return;
    }
    const sf::Font* font = assets_.getFont("default");
    if (!font) return;

    const auto& card = choices_[static_cast<std::size_t>(hoveredChoice_)];
    const sf::FloatRect cb = choiceBounds(hoveredChoice_);

    CardTooltip::drawCardTooltip(target, *font, card.name, card.description,
                                 cb, LogicalWidth, LogicalHeight);
}

void DraftScene::drawLabel(sf::RenderTarget& target, const std::string& text,
                           sf::Vector2f position, unsigned size, sf::Color color) const {
    const sf::Font* font = assets_.getFont("default");
    if (!font) {
        return;
    }

    sf::String content = sf::String::fromUtf8(text.begin(), text.end());
    sf::Text label(content, *font, size);
    label.setPosition(position);
    label.setFillColor(color);
    target.draw(label);
}
