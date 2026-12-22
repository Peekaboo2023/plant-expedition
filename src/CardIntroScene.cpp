#include "CardIntroScene.h"
#include "CardTooltip.h"

#include "DraftScene.h"

#include <memory>

namespace {
constexpr float LogicalWidth = 1280.f;
constexpr float LogicalHeight = 720.f;

// 6张卡牌一排放置
constexpr int CardsPerPage = 6;
constexpr float CardW = 185.f;
constexpr float CardH = 103.f;
constexpr float CardGap = 14.f;
constexpr float CardRowWidth = CardsPerPage * CardW + (CardsPerPage - 1) * CardGap; // ~1180
constexpr float CardStartX = (LogicalWidth - CardRowWidth) * 0.5f;                     // ~50
constexpr float CardY = 310.f;

// 单卡页面（最后一页）居中
constexpr float SingleCardX = (LogicalWidth - CardW) * 0.5f;

std::vector<CardData> createBaseDeck() {
    return {
        {"pea_shooter",  "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"pea_shooter",  "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"pea_shooter",  "豌豆射手", CardTooltip::getCardDescription("pea_shooter"), CardKind::Plant, 1, false},
        {"sunflower",    "向日葵",   CardTooltip::getCardDescription("sunflower"), CardKind::Plant, 1, false},
        {"attack",       "攻击",     CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack",       "攻击",     CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack",       "攻击",     CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"attack",       "攻击",     CardTooltip::getCardDescription("attack"), CardKind::Skill, 1, false},
        {"defend",       "防御",     CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend",       "防御",     CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend",       "防御",     CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"defend",       "防御",     CardTooltip::getCardDescription("defend"), CardKind::Skill, 1, false},
        {"mobile_roots", "活动根须", CardTooltip::getCardDescription("mobile_roots"), CardKind::Skill, 1, true},
    };
}

int totalPages() {
    const int total = static_cast<int>(createBaseDeck().size());
    return (total + CardsPerPage - 1) / CardsPerPage;
}
} // namespace

CardIntroScene::CardIntroScene(AssetManager &assets, SceneManager &scenes, GameState &gameState)
    : assets_(assets), scenes_(scenes), gameState_(gameState),
      currentPage_(0), hoveredCard_(-1), allCards_(createBaseDeck())
{
    assets_.loadTexture("card_intro_bg", "assets/events/card_intro_bg.png");
    // 加载植物卡牌纹理（手牌版，无血量数字）
    assets_.loadTexture("plant_card_pea_shooter", "assets/cards/plants/pea_shooter.png");
    assets_.loadTexture("plant_card_sunflower", "assets/cards/plants/sunflower.png");
    assets_.loadTexture("plant_card_wall_nut", "assets/cards/plants/wall_nut.png");
    assets_.loadTexture("plant_card_potato_mine", "assets/cards/plants/potato_mine.png");
    assets_.loadTexture("plant_card_cherry_bomb", "assets/cards/plants/cherry_bomb.png");
    assets_.loadTexture("plant_card_melon_pult", "assets/cards/plants/melon_pult.png");
    assets_.loadTexture("plant_card_gold_bloom", "assets/cards/plants/gold_bloom.png");
    assets_.loadTexture("plant_card_ice_shroom", "assets/cards/plants/ice_shroom.png");
    assets_.loadTexture("plant_card_revenge", "assets/cards/plants/revenger.png");
    // 加载技能卡牌纹理
    assets_.loadTexture("skill_card_attack", "assets/cards/skills/attack.png");
    assets_.loadTexture("skill_card_defend", "assets/cards/skills/defend.png");
    assets_.loadTexture("skill_card_mobile_roots", "assets/cards/skills/mobile_roots.png");
}

void CardIntroScene::handleEvent(const sf::Event &event, const sf::RenderWindow &window)
{
    if (event.type == sf::Event::MouseMoved)
    {
        const sf::Vector2f mouse =
            window.mapPixelToCoords({event.mouseMove.x, event.mouseMove.y});
        hoveredCard_ = cardAt(mouse);
        return;
    }

    if (event.type == sf::Event::MouseButtonReleased &&
        event.mouseButton.button == sf::Mouse::Left)
    {
        const sf::Vector2f mouse =
            window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y});
        const int clicked = cardAt(mouse);
        // 点击卡牌或点击任意区域都前进（除了最后一页的"选卡"按钮）
        if (currentPage_ < totalPages() - 1)
        {
            goToNextPage();
        }
        else
        {
            // 最后一页：点击任意位置进入选卡
            scenes_.change(std::make_unique<DraftScene>(assets_, scenes_, gameState_));
        }
        return;
    }

    if (event.type == sf::Event::KeyPressed)
    {
        if (event.key.code == sf::Keyboard::Space || event.key.code == sf::Keyboard::Enter)
        {
            if (currentPage_ < totalPages() - 1)
                goToNextPage();
            else
                scenes_.change(std::make_unique<DraftScene>(assets_, scenes_, gameState_));
            return;
        }
        if (event.key.code == sf::Keyboard::Escape)
        {
            // Esc 直接跳到选卡
            scenes_.change(std::make_unique<DraftScene>(assets_, scenes_, gameState_));
            return;
        }
    }
}

void CardIntroScene::update(sf::Time) {}

void CardIntroScene::render(sf::RenderTarget &target) const
{
    // 背景
    const sf::Texture *bgTex = assets_.getTexture("card_intro_bg");
    if (bgTex)
    {
        sf::Sprite bg(*bgTex);
        const sf::Vector2u texSize = bgTex->getSize();
        bg.setScale(LogicalWidth / static_cast<float>(texSize.x),
                    LogicalHeight / static_cast<float>(texSize.y));
        target.draw(bg);
    }
    else
    {
        sf::RectangleShape fallback({LogicalWidth, LogicalHeight});
        fallback.setFillColor(sf::Color(40, 48, 36));
        target.draw(fallback);
    }

    // 半透明遮罩，让文字清晰
    sf::RectangleShape shade({LogicalWidth, LogicalHeight});
    shade.setFillColor(sf::Color(0, 0, 0, 80));
    target.draw(shade);

    // 标题文字
    drawLabel(target, "有僵尸要来吃你的脑子，为了保护你，我给你准备了初始卡牌，准备战斗吧！",
              {LogicalWidth * 0.5f - 405.f, 200.f}, 24, sf::Color::White);

    // 页码指示
    const int pages = totalPages();
    const int startIdx = currentPage_ * CardsPerPage;
    const int endIdx = std::min(startIdx + CardsPerPage, static_cast<int>(allCards_.size()));
    const int countThisPage = endIdx - startIdx;

    if (countThisPage == 1)
    {
        // 单卡页面（最后一页）
        const auto &card = allCards_[static_cast<std::size_t>(startIdx)];
        const bool hovered = (hoveredCard_ == startIdx);
        drawChoiceCard(target, card, {SingleCardX, CardY, CardW, CardH}, hovered);

        // 提示文字
        drawLabel(target, "你还可以挑选 2 张卡牌！",
                  {LogicalWidth * 0.5f - 132.f, CardY + CardH + 40.f}, 24,
                  sf::Color(252, 221, 97));
        drawLabel(target, "点击任意位置进入选卡",
                  {LogicalWidth * 0.5f - 97.f, CardY + CardH + 75.f}, 18,
                  sf::Color(200, 190, 160));
    }
    else
    {
        // 6张卡牌一排
        for (int i = startIdx; i < endIdx; ++i)
        {
            const auto &card = allCards_[static_cast<std::size_t>(i)];
            const int localIdx = i - startIdx;
            const float x = CardStartX + static_cast<float>(localIdx) * (CardW + CardGap);
            const bool hovered = (hoveredCard_ == i);
            drawChoiceCard(target, card, {x, CardY, CardW, CardH}, hovered);
        }

        // 页码提示
        drawLabel(target,
                  "第 " + std::to_string(currentPage_ + 1) + " / " + std::to_string(pages) + " 页",
                  {LogicalWidth * 0.5f - 50.f, CardY + CardH + 30.f}, 18,
                  sf::Color(200, 190, 160));
        drawLabel(target, "点击任意位置翻页",
                  {LogicalWidth * 0.5f - 72.f, CardY + CardH + 58.f}, 16,
                  sf::Color(160, 150, 130));
    }

    // 悬停提示（在所有卡牌上方绘制）
    drawHoverTip(target);
}

void CardIntroScene::goToNextPage()
{
    ++currentPage_;
    hoveredCard_ = -1;
}

int CardIntroScene::cardAt(sf::Vector2f point) const
{
    const int startIdx = currentPage_ * CardsPerPage;
    const int endIdx = std::min(startIdx + CardsPerPage, static_cast<int>(allCards_.size()));

    for (int i = startIdx; i < endIdx; ++i)
    {
        const auto bounds = cardBounds(i);
        if (bounds.contains(point))
            return i;
    }
    return -1;
}

sf::FloatRect CardIntroScene::cardBounds(int index) const
{
    const int startIdx = currentPage_ * CardsPerPage;
    const int localIdx = index - startIdx;
    const int countThisPage = std::min(startIdx + CardsPerPage,
                                       static_cast<int>(allCards_.size())) - startIdx;

    if (countThisPage == 1)
    {
        return {SingleCardX, CardY, CardW, CardH};
    }

    const float x = CardStartX + static_cast<float>(localIdx) * (CardW + CardGap);
    return {x, CardY, CardW, CardH};
}

const sf::Texture *CardIntroScene::plantTexture(const std::string &id) const
{
    if (id.empty()) return nullptr;
    return assets_.getTexture("plant_card_" + id);
}

const sf::Texture *CardIntroScene::skillTexture(const std::string &id) const
{
    if (id.empty()) return nullptr;
    return assets_.getTexture("skill_card_" + id);
}

int CardIntroScene::plantHealth(const std::string &id) const
{
    if (id == "pea_shooter") return 10;
    if (id == "sunflower")  return 15;
    if (id == "wall_nut")   return 30;
    if (id == "potato_mine") return 1;
    if (id == "cherry_bomb") return 1;
    if (id == "melon_pult")  return 10;
    if (id == "gold_bloom")  return 1;
    if (id == "ice_shroom")  return 1;
    return 0;
}

void CardIntroScene::drawTexturedCard(sf::RenderTarget &target, const sf::Texture &texture,
                                       sf::FloatRect bounds, bool hovered) const
{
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
    target.draw(sprite);

    // 悬停边框
    if (hovered)
    {
        sf::RectangleShape outline({bounds.width + 4.f, bounds.height + 4.f});
        outline.setPosition({bounds.left - 2.f, bounds.top - 2.f});
        outline.setFillColor(sf::Color::Transparent);
        outline.setOutlineColor(sf::Color(255, 238, 120));
        outline.setOutlineThickness(3.f);
        target.draw(outline);
    }
}

void CardIntroScene::drawChoiceCard(sf::RenderTarget &target, const CardData &card,
                                     sf::FloatRect bounds, bool hovered) const
{
    if (card.kind == CardKind::Plant)
    {
        const sf::Texture *texture = plantTexture(card.id);
        if (texture)
        {
            drawTexturedCard(target, *texture, bounds, hovered);
            return;
        }
    }

    if (card.kind == CardKind::Skill)
    {
        const sf::Texture *texture = skillTexture(card.id);
        if (texture)
        {
            drawTexturedCard(target, *texture, bounds, hovered);
            return;
        }
    }

    // Fallback
    sf::RectangleShape shape({bounds.width, bounds.height});
    shape.setPosition({bounds.left, bounds.top});
    shape.setFillColor(sf::Color(66, 74, 128));
    shape.setOutlineColor(hovered ? sf::Color(255, 238, 120) : sf::Color(224, 210, 144));
    shape.setOutlineThickness(hovered ? 4.f : 2.f);
    target.draw(shape);

    drawLabel(target, card.name, {bounds.left + 22.f, bounds.top + 44.f}, 24,
              sf::Color(245, 241, 216));
}

void CardIntroScene::drawHoverTip(sf::RenderTarget &target) const
{
    if (hoveredCard_ < 0 || hoveredCard_ >= static_cast<int>(allCards_.size()))
        return;

    const sf::Font *font = assets_.getFont("default");
    if (!font) return;

    const auto &card = allCards_[static_cast<std::size_t>(hoveredCard_)];
    const sf::FloatRect cb = cardBounds(hoveredCard_);

    CardTooltip::drawCardTooltip(target, *font, card.name, card.description,
                                 cb, LogicalWidth, LogicalHeight);
}

void CardIntroScene::drawLabel(sf::RenderTarget &target, const std::string &text,
                                sf::Vector2f position, unsigned size, sf::Color color) const
{
    const sf::Font *font = assets_.getFont("default");
    if (!font) return;

    sf::String content = sf::String::fromUtf8(text.begin(), text.end());
    sf::Text label(content, *font, size);
    label.setPosition(position);
    label.setFillColor(color);
    target.draw(label);
}
