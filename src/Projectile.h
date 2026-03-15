#ifndef PROJECTILE_H
#define PROJECTILE_H

#include <SFML/Graphics.hpp>

class Projectile {
public:
    Projectile(sf::Vector2f startPos, float angle, float power);
    void update(float deltaTime);
    void draw(sf::RenderWindow& window);
    bool isOutOfBounds() const;
    sf::Vector2f getPosition() const;

private:
    sf::CircleShape shape;
    sf::Vector2f position;
    sf::Vector2f velocity;
    const float gravity = 700.f;
};

#endif
