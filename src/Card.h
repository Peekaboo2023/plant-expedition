#pragma once

#include <string>

enum class CardKind {
    Plant,
    Skill,
    Zombie,
};

struct CardData {
    std::string id;
    std::string name;
    std::string description;
    CardKind kind = CardKind::Plant;
    int cost = 0;
    bool exhaust = false;
};
