#pragma once

#include <string>

enum class Team {
    Player,
    Enemy,
};

struct GridPosition {
    int row = 0;
    int col = 0;
};

class Entity {
public:
    Entity(std::string id, Team team, GridPosition position, int health, int attack);

    const std::string& id() const;
    Team team() const;
    GridPosition position() const;
    int health() const;
    int attack() const;
    bool isAlive() const;

    void setPosition(GridPosition position);
    void takeDamage(int amount);
    void heal(int amount);

private:
    std::string id_;
    Team team_;
    GridPosition position_;
    int health_;
    int attack_;
};
