#pragma once

#include "Card.h"

#include <random>
#include <vector>

class DeckManager {
public:
    void setMasterDeck(std::vector<CardData> cards);
    void startBattle(unsigned seed = std::random_device{}());
    std::vector<CardData> draw(int count);
    void discardCard(CardData card);
    void discardHand(const std::vector<CardData>& hand);
    void exhaustCard(CardData card);
    void returnToDrawPile(CardData card);  // 返回抽牌堆（用于魔术把戏）
    std::vector<CardData> drawFirstHand(int total, int minPlants, int maxPlants);

    const std::vector<CardData>& drawPile() const;
    const std::vector<CardData>& discardPile() const;
    const std::vector<CardData>& exhaustPile() const;

private:
    void shuffleDiscardIntoDrawPile();

    std::vector<CardData> masterDeck_;
    std::vector<CardData> drawPile_;
    std::vector<CardData> discardPile_;
    std::vector<CardData> exhaustPile_;
    std::mt19937 rng_;
};
