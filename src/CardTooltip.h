#pragma once

#include <SFML/Graphics.hpp>
#include <algorithm>
#include <fstream>
#include <string>
#include <vector>

/**
 * @brief 统一的卡牌悬停介绍工具
 *
 * 所有卡牌界面的鼠标悬停介绍都应调用本命名空间中的函数，
 * 确保同一张卡牌在任何界面中显示的介绍内容完全一致，
 * 且介绍框宽度跟随卡牌显示宽度自动适配。
 */
namespace CardTooltip {

// ===== 统一常量 =====
constexpr float PaddingLeft   = 14.f;   // 左内边距
constexpr float PaddingRight  = 14.f;   // 右内边距
constexpr float PaddingTop    = 10.f;   // 上内边距
constexpr float PaddingBottom = 10.f;   // 下内边距
constexpr float LineSpacing   = 4.f;    // 名称与描述之间的间距 / 描述行间距
constexpr unsigned NameSize   = 18;     // 名称字体大小
constexpr unsigned DescSize   = 14;     // 描述字体大小
constexpr float MinTipWidth   = 80.f;   // 最小提示框宽度

// ===== 统一卡牌描述（同一卡牌ID在任何界面返回相同描述） =====
inline std::string getCardDescription(const std::string& cardId) {
    // 植物卡
    if (cardId == "pea_shooter")  return "最远攻击距离5。";
    if (cardId == "sunflower")    return "种植后，每一回合产生一个阳光。";
    if (cardId == "wall_nut")     return "防御。";
    if (cardId == "potato_mine")  return "1回合后成长，获得薯爆，死亡时对攻击者造成20点伤害。使用后消耗。";
    if (cardId == "cherry_bomb")  return "可以种植于任意区域，种植后立刻对周围3*3敌人造成25伤害。使用后消耗。";
    if (cardId == "melon_pult")   return "西瓜投手：最远攻击距离 5。每回合攻击本行最近的僵尸，并对目标周围 3×3 范围内的敌人造成 3 点伤害。";
    if (cardId == "gold_bloom")   return "立刻获得3阳光，之后死亡。";
    if (cardId == "ice_shroom")   return "冻结本行所有僵尸1回合；被冻僵尸受到技能卡牌伤害翻倍直至该僵尸死亡。使用后消耗。";
    // 技能卡
    if (cardId == "attack")        return "对敌人造成2点伤害。";
    if (cardId == "defend")       return "添加4层防护甲。";
    if (cardId == "sun_shovel")   return "杀死一个植物，获得3阳光。使用后消耗。";
    if (cardId == "group_up")     return "选择一个植物，使其他植物获得该植物的一半护盾值。";
    if (cardId == "sonic_boom")   return "对所有敌人造成4伤害。使用后消耗。";
    if (cardId == "overload")     return "使一个植物的护盾值变为原来的2倍。";
    if (cardId == "blood_debt")   return "献祭一个植物，对全场敌人造成该植物一半血量的伤害。使用后消耗。";
    if (cardId == "mobile_roots") return "给一个植物加上活动根须，可以任意换位置。使用后消耗。";
    if (cardId == "sun_gain")     return "获得2阳光";
    if (cardId == "magic_change") return "选择2个敌方单位交换位置。若没有使用，在每回合结束时不被丢弃，放入抽牌堆。使用后消耗。";
    if (cardId == "sunshine_producer") return "使一个友方单位获得生产者能力，至其死亡前，每回合可以获得一个阳光。使用后消耗。";
    if (cardId == "forward") return "使一个友方单位前进一格并获得9层护盾。若前方有敌方单位，则不移动，仅获得护盾。使用后消耗。";
    // 植物卡
    if (cardId == "heavenly_peach") return "每回合治疗生命值比例最低的友方植物 6 点生命值，不超过其最大生命值。使用后消耗。";
    if (cardId == "revenge")       return "最远攻击距离4。部署后，每有一个友方单位死亡，攻击力+3。";
    return "";
}

// ===== 像素级自动换行函数 =====
inline std::vector<std::string> wrapTextByPixelWidth(
    const std::string& text,
    const sf::Font& font,
    unsigned int fontSize,
    float maxTextWidth)
{
    std::vector<std::string> lines;
    std::string currentLine;

    for (size_t i = 0; i < text.length(); ) {
        // 解析 UTF-8 字符
        int skip = 1;
        unsigned char b = static_cast<unsigned char>(text[i]);
        if (b >= 0x80) {
            if ((b & 0xE0) == 0xC0) skip = 2;
            else if ((b & 0xF0) == 0xE0) skip = 3;
            else if ((b & 0xF8) == 0xF0) skip = 4;
        }
        if (i + static_cast<size_t>(skip) > text.length()) skip = 1;

        std::string ch = text.substr(i, skip);

        // 手动换行符
        if (ch == "\n" || ch == "\r") {
            lines.push_back(currentLine);
            currentLine.clear();
            i += skip;
            continue;
        }

        // 测试加入该字符后的行宽
        std::string testLine = currentLine + ch;
        sf::String testUtf = sf::String::fromUtf8(testLine.begin(), testLine.end());
        sf::Text testText(testUtf, font, fontSize);
        float testWidth = testText.getLocalBounds().width;

        if (testWidth > maxTextWidth && !currentLine.empty()) {
            lines.push_back(currentLine);
            currentLine = ch;
        } else {
            currentLine = testLine;
        }
        i += skip;
    }

    if (!currentLine.empty()) {
        lines.push_back(currentLine);
    }

    // 安全网：逐行检查，如果仍有超宽的行，强制按单个字符拆分
    std::vector<std::string> safeLines;
    for (const auto& line : lines) {
        sf::String lineUtf = sf::String::fromUtf8(line.begin(), line.end());
        sf::Text lineText(lineUtf, font, fontSize);
        if (lineText.getLocalBounds().width <= maxTextWidth) {
            safeLines.push_back(line);
        } else {
            std::string forcedLine;
            for (size_t j = 0; j < line.length(); ) {
                int skip2 = 1;
                unsigned char b2 = static_cast<unsigned char>(line[j]);
                if (b2 >= 0x80) {
                    if ((b2 & 0xE0) == 0xC0) skip2 = 2;
                    else if ((b2 & 0xF0) == 0xE0) skip2 = 3;
                    else if ((b2 & 0xF8) == 0xF0) skip2 = 4;
                }
                if (j + static_cast<size_t>(skip2) > line.length()) skip2 = 1;

                std::string ch2 = line.substr(j, skip2);
                std::string testLine2 = forcedLine + ch2;
                sf::String testUtf2 = sf::String::fromUtf8(testLine2.begin(), testLine2.end());
                sf::Text testText2(testUtf2, font, fontSize);
                if (testText2.getLocalBounds().width > maxTextWidth && !forcedLine.empty()) {
                    safeLines.push_back(forcedLine);
                    forcedLine = ch2;
                } else {
                    forcedLine = testLine2;
                }
                j += skip2;
            }
            if (!forcedLine.empty()) {
                safeLines.push_back(forcedLine);
            }
        }
    }

    if (safeLines.empty()) {
        safeLines.push_back("");
    }
    return safeLines;
}

// ===== 统一绘制悬停介绍框 =====
inline void drawCardTooltip(
    sf::RenderTarget& target,
    const sf::Font& font,
    const std::string& cardName,
    const std::string& cardDescription,
    const sf::FloatRect& cardBounds,
    float logicalWidth,
    float logicalHeight)
{
    // 1. 框宽 = 卡牌宽度
    float tipW = cardBounds.width;
    {
        std::ofstream dbg("cardtooltip_debug.txt", std::ios::app);
        dbg << "[CardTooltip] cardBounds.width=" << cardBounds.width
            << " tipW=" << tipW << " name=" << cardName << "\n";
    }

    // 2. 可用文字宽度
    float maxTextWidth = tipW - PaddingLeft - PaddingRight;
    if (maxTextWidth < 20.f) maxTextWidth = 20.f;

    // 3. 换行处理
    std::vector<std::string> descLines = wrapTextByPixelWidth(
        cardDescription, font, DescSize, maxTextWidth);

    // 4. 测量名称高度
    sf::String nameUtf = sf::String::fromUtf8(cardName.begin(), cardName.end());
    sf::Text nameText(nameUtf, font, NameSize);
    float nameH = nameText.getLocalBounds().height;

    // 5. 计算行高
    sf::Text sampleText(sf::String::fromUtf8("A", std::next("A")), font, DescSize);
    float lineH = sampleText.getLocalBounds().height + LineSpacing;

    // 6. 计算提示框高度（自适应行数）
    float descH = static_cast<float>(descLines.size()) * lineH;
    float tipH = PaddingTop + nameH + LineSpacing + descH + PaddingBottom;
    tipH = std::max(tipH, 36.f);

    // 7. 定位提示框（默认卡牌下方）
    float tipX = cardBounds.left;
    float tipY = cardBounds.top + cardBounds.height + 5.f;

    // 8. 边界保护
    if (tipX + tipW > logicalWidth - 5.f) {
        tipX = logicalWidth - tipW - 5.f;
    }
    if (tipX < 5.f) tipX = 5.f;
    if (tipY + tipH > logicalHeight - 5.f) {
        tipY = cardBounds.top - tipH - 5.f;
    }
    if (tipY < 5.f) tipY = 5.f;

    // 9. 绘制黑色背景框
    sf::RectangleShape tipBg({tipW, tipH});
    tipBg.setPosition({tipX, tipY});
    tipBg.setFillColor(sf::Color(20, 24, 28, 220));
    tipBg.setOutlineColor(sf::Color(244, 226, 150, 180));
    tipBg.setOutlineThickness(2.f);
    target.draw(tipBg);

    // 10. 绘制名称（黄色）
    nameText.setPosition({tipX + PaddingLeft, tipY + PaddingTop});
    nameText.setFillColor(sf::Color(252, 221, 97));
    target.draw(nameText);

    // 11. 逐行绘制描述（浅色）
    float descStartY = tipY + PaddingTop + nameH + LineSpacing;
    for (std::size_t i = 0; i < descLines.size(); ++i) {
        if (descLines[i].empty()) continue;
        sf::String lineUtf = sf::String::fromUtf8(descLines[i].begin(), descLines[i].end());
        sf::Text lineText(lineUtf, font, DescSize);
        lineText.setPosition({tipX + PaddingLeft, descStartY + static_cast<float>(i) * lineH});
        lineText.setFillColor(sf::Color(224, 226, 204));
        target.draw(lineText);
    }
}

} // namespace CardTooltip
