#ifndef TARGET_H
#define TARGET_H

#include <SFML/Graphics.hpp>

class Target {
public:
    Target(sf::Vector2f pos);
    void draw(sf::RenderWindow& window);
    sf::FloatRect getBounds() const;
    bool isHit(const sf::Vector2f& projectilePos) const;

private:
    sf::CircleShape shape;
};

#endif