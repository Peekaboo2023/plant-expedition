#include "Entity.h"

#include <algorithm>
#include <utility>

Entity::Entity(std::string id, Team team, GridPosition position, int health, int attack)
    : id_(std::move(id)), team_(team), position_(position), health_(health), attack_(attack) {
}

const std::string& Entity::id() const {
    return id_;
}

Team Entity::team() const {
    return team_;
}

GridPosition Entity::position() const {
    return position_;
}

int Entity::health() const {
    return health_;
}

int Entity::attack() const {
    return attack_;
}

bool Entity::isAlive() const {
    return health_ > 0;
}

void Entity::setPosition(GridPosition position) {
    position_ = position;
}

void Entity::takeDamage(int amount) {
    health_ = std::max(0, health_ - amount);
}

void Entity::heal(int amount) {
    health_ += amount;
}
