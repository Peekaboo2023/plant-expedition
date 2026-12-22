#include "DeckManager.h"

#include <algorithm>
#include <random>
#include <utility>

void DeckManager::setMasterDeck(std::vector<CardData> cards) {
    masterDeck_ = std::move(cards);
}

void DeckManager::startBattle(unsigned seed) {
    rng_.seed(seed);
    drawPile_ = masterDeck_;
    discardPile_.clear();
    exhaustPile_.clear();
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
}

std::vector<CardData> DeckManager::draw(int count) {
    std::vector<CardData> result;
    while (count > 0) {
        if (drawPile_.empty()) {
            shuffleDiscardIntoDrawPile();
            if (drawPile_.empty()) {
                break;
            }
        }

        result.push_back(drawPile_.back());
        drawPile_.pop_back();
        --count;
    }

    return result;
}

void DeckManager::discardCard(CardData card) {
    discardPile_.push_back(std::move(card));
}

void DeckManager::discardHand(const std::vector<CardData>& hand) {
    discardPile_.insert(discardPile_.end(), hand.begin(), hand.end());
}

void DeckManager::exhaustCard(CardData card) {
    exhaustPile_.push_back(std::move(card));
}

void DeckManager::returnToDrawPile(CardData card) {
    drawPile_.push_back(std::move(card));
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
}

const std::vector<CardData>& DeckManager::drawPile() const {
    return drawPile_;
}

const std::vector<CardData>& DeckManager::discardPile() const {
    return discardPile_;
}

const std::vector<CardData>& DeckManager::exhaustPile() const {
    return exhaustPile_;
}

void DeckManager::shuffleDiscardIntoDrawPile() {
    drawPile_ = std::move(discardPile_);
    discardPile_.clear();
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);
}

std::vector<CardData> DeckManager::drawFirstHand(int total, int minPlants, int maxPlants) {
    // 将整个抽牌堆取出
    std::vector<CardData> allCards = std::move(drawPile_);
    drawPile_.clear();

    // 分类：植物和非植物
    std::vector<CardData> plants, nonPlants;
    for (auto& card : allCards) {
        if (card.kind == CardKind::Plant) {
            plants.push_back(std::move(card));
        } else {
            nonPlants.push_back(std::move(card));
        }
    }

    // 重新洗牌
    std::shuffle(plants.begin(), plants.end(), rng_);
    std::shuffle(nonPlants.begin(), nonPlants.end(), rng_);

    // 随机决定植物数量
    std::uniform_int_distribution<int> dist(minPlants, maxPlants);
    int plantCount = dist(rng_);
    plantCount = std::min(plantCount, static_cast<int>(plants.size()));
    plantCount = std::min(plantCount, total);
    int nonPlantCount = std::min(total - plantCount, static_cast<int>(nonPlants.size()));

    // 如果植物不够，用非植物补齐到total
    if (plantCount + nonPlantCount < total) {
        nonPlantCount = std::min(total - plantCount, static_cast<int>(nonPlants.size()));
    }

    std::vector<CardData> result;
    result.reserve(plantCount + nonPlantCount);

    for (int i = 0; i < plantCount; ++i) {
        result.push_back(std::move(plants.back()));
        plants.pop_back();
    }
    for (int i = 0; i < nonPlantCount; ++i) {
        result.push_back(std::move(nonPlants.back()));
        nonPlants.pop_back();
    }

    // 剩余卡牌放回抽牌堆并洗牌
    drawPile_.reserve(plants.size() + nonPlants.size());
    for (auto& card : plants) drawPile_.push_back(std::move(card));
    for (auto& card : nonPlants) drawPile_.push_back(std::move(card));
    std::shuffle(drawPile_.begin(), drawPile_.end(), rng_);

    return result;
}
