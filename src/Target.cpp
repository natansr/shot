#include "Target.h"

Target::Target(sf::Vector2f pos) : shape(20.f) {
    shape.setFillColor(sf::Color::Green);
    shape.setOrigin({20.f, 20.f});
    shape.setPosition(pos);
}

void Target::draw(sf::RenderWindow& window) {
    window.draw(shape);
}

sf::FloatRect Target::getBounds() const {
    return shape.getGlobalBounds();
}

bool Target::isHit(const sf::Vector2f& projectilePos) const {
    return shape.getGlobalBounds().contains(projectilePos);
}
