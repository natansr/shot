#include "Projectile.h"
#include <cmath>

namespace {
constexpr float powerScale = 2.4f;
}

Projectile::Projectile(sf::Vector2f startPos, float angle, float power)
    : position(startPos), shape(5.f) {
    shape.setFillColor(sf::Color::Red);
    shape.setOrigin({5.f, 5.f});
    shape.setPosition(position);

    // Convert angle to radians
    float rad = angle * 3.14159f / 180.f;
    const float scaledPower = power * powerScale;
    velocity.x = scaledPower * std::cos(rad);
    velocity.y = -scaledPower * std::sin(rad);
}

void Projectile::update(float deltaTime) {
    velocity.y += gravity * deltaTime;
    position += velocity * deltaTime;
    shape.setPosition(position);
}

void Projectile::draw(sf::RenderWindow& window) {
    window.draw(shape);
}

bool Projectile::isOutOfBounds() const {
    return position.y > 600 || position.x > 800 || position.x < 0;
}

sf::Vector2f Projectile::getPosition() const {
    return position;
}
