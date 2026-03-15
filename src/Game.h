#ifndef GAME_H
#define GAME_H

#include <SFML/Graphics.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Projectile.h"
#include "Target.h"

class Game {
public:
    Game();
    ~Game();
    void run();

private:
    enum class Difficulty {
        Easy,
        Medium,
        Hard
    };

    enum class GameState {
        Menu,
        Playing,
        RoundOver
    };

    struct DifficultyConfig {
        std::string label;
        int targetCount;
        int shotsAvailable;
        int scoreMultiplier;
    };

    struct HighScoreEntry {
        std::string name;
        int score;
        std::string difficulty;
        std::string date;
    };

    void processEvents();
    void update(float deltaTime);
    void render();

    void handleMenuEvent(const sf::Event& event);
    void handlePlayingEvent(const sf::Event& event);
    void handleRoundOverEvent(const sf::Event& event);

    void updatePlaying(float deltaTime);
    void renderMenu();
    void renderPlaying();
    void renderRoundOver();

    void startNewGame();
    void finishRound(bool playerWon);
    void spawnTarget();
    void fireProjectile();
    void consumeShot();
    void updateHud();
    void loadHighScores();
    void saveHighScores() const;
    void registerHighScore();

    sf::Vector2f getShotStartPosition() const;
    void addTrajectoryPoint(const sf::Vector2f& position);
    DifficultyConfig getDifficultyConfig() const;
    std::string getDifficultyName() const;

    sf::RenderWindow window;
    sf::Clock clock;

    sf::RectangleShape cannon;
    sf::RectangleShape ground;

    float angle;
    float power;

    std::unique_ptr<Projectile> projectile;
    bool isFiring;
    std::vector<sf::CircleShape> trajectoryPoints;
    float trajectoryTimer;

    std::optional<Target> activeTarget;
    int targetsHit;
    int shotsRemaining;
    int attemptsForCurrentTarget;
    int score;
    float elapsedTime;
    bool roundWon;
    bool scoreSaved;

    GameState state;
    Difficulty difficulty;
    std::string playerName;
    std::vector<HighScoreEntry> highScores;

    sf::Font font;
    sf::Text titleText;
    sf::Text subtitleText;
    sf::Text angleText;
    sf::Text powerText;
    sf::Text scoreText;
    sf::Text shotsText;
    sf::Text targetText;
    sf::Text statusText;
};

#endif
