#include "Game.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>

namespace {
constexpr float windowWidth = 800.f;
constexpr float windowHeight = 600.f;
constexpr float groundY = 560.f;
constexpr float minAngle = 0.f;
constexpr float maxAngle = 180.f;
constexpr float angleStep = 5.f;
constexpr float minPower = 150.f;
constexpr float maxPower = 900.f;
constexpr float powerStep = 25.f;
constexpr float trajectoryDisplayDuration = 1.5f;
constexpr float trajectoryPointSpacing = 12.f;
constexpr std::size_t maxHighScores = 5u;
const char* highScoreFile = "highscores.txt";

float wrapAngle(float angle) {
    if (angle > maxAngle) {
        return minAngle;
    }

    if (angle < minAngle) {
        return maxAngle;
    }

    return angle;
}

bool loadGameFont(sf::Font& font) {
    const std::array fontPaths = {
        "/System/Library/Fonts/Geneva.ttf",
        "/System/Library/Fonts/SFNS.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf"
    };

    for (const auto& path : fontPaths) {
        if (font.openFromFile(path)) {
            return true;
        }
    }

    return false;
}

sf::Text makeText(const sf::Font& font, unsigned int size, sf::Vector2f position,
                  const sf::Color& color = sf::Color::White) {
    sf::Text text(font, "", size);
    text.setPosition(position);
    text.setFillColor(color);
    return text;
}

std::string getCurrentDateString() {
    const std::time_t now = std::time(nullptr);
    const std::tm* localTime = std::localtime(&now);

    if (localTime == nullptr) {
        return "unknown";
    }

    std::ostringstream stream;
    stream << std::put_time(localTime, "%Y-%m-%d");
    return stream.str();
}
}

Game::Game()
    : window(sf::VideoMode({static_cast<unsigned int>(windowWidth), static_cast<unsigned int>(windowHeight)}), "Shot"),
      angle(45.f),
      power(350.f),
      isFiring(false),
      trajectoryTimer(0.f),
      targetsHit(0),
      shotsRemaining(0),
      attemptsForCurrentTarget(0),
      score(0),
      elapsedTime(0.f),
      roundWon(false),
      scoreSaved(false),
      state(GameState::Menu),
      difficulty(Difficulty::Easy),
      playerName("Jogador"),
      titleText(font, "", 42),
      subtitleText(font, "", 22),
      angleText(font, "", 22),
      powerText(font, "", 22),
      scoreText(font, "", 22),
      shotsText(font, "", 22),
      targetText(font, "", 22),
      statusText(font, "", 20) {
    loadGameFont(font);

    titleText = makeText(font, 42, {26.f, 18.f}, sf::Color(255, 215, 90));
    subtitleText = makeText(font, 22, {28.f, 78.f}, sf::Color(220, 220, 220));
    angleText = makeText(font, 22, {14.f, 12.f});
    powerText = makeText(font, 22, {14.f, 40.f});
    scoreText = makeText(font, 22, {14.f, 68.f});
    shotsText = makeText(font, 22, {14.f, 96.f});
    targetText = makeText(font, 22, {14.f, 124.f});
    statusText = makeText(font, 20, {14.f, 154.f}, sf::Color(255, 240, 140));

    cannon.setSize({58.f, 10.f});
    cannon.setFillColor(sf::Color(70, 160, 255));
    cannon.setPosition({50.f, groundY - 10.f});
    cannon.setOrigin({0.f, 5.f});

    ground.setSize({windowWidth, 4.f});
    ground.setFillColor(sf::Color(180, 180, 180));
    ground.setPosition({0.f, groundY});

    titleText.setString("SHOT");
    subtitleText.setString("Digite seu nome, escolha a dificuldade e pressione Enter.");

    loadHighScores();
    updateHud();
}

Game::~Game() = default;

void Game::run() {
    while (window.isOpen()) {
        const float deltaTime = clock.restart().asSeconds();
        processEvents();
        update(deltaTime);
        render();
    }
}

void Game::processEvents() {
    while (const std::optional event = window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            window.close();
            continue;
        }

        switch (state) {
        case GameState::Menu:
            handleMenuEvent(*event);
            break;
        case GameState::Playing:
            handlePlayingEvent(*event);
            break;
        case GameState::RoundOver:
            handleRoundOverEvent(*event);
            break;
        }
    }
}

void Game::update(float deltaTime) {
    cannon.setRotation(sf::degrees(-angle));

    if (state == GameState::Playing) {
        updatePlaying(deltaTime);
    }

    if (!isFiring && !trajectoryPoints.empty()) {
        trajectoryTimer -= deltaTime;
        if (trajectoryTimer <= 0.f) {
            trajectoryPoints.clear();
            trajectoryTimer = 0.f;
        }
    }

    updateHud();
}

void Game::render() {
    window.clear(sf::Color(26, 32, 46));

    switch (state) {
    case GameState::Menu:
        renderMenu();
        break;
    case GameState::Playing:
        renderPlaying();
        break;
    case GameState::RoundOver:
        renderRoundOver();
        break;
    }

    window.display();
}

void Game::handleMenuEvent(const sf::Event& event) {
    if (const auto* textEntered = event.getIf<sf::Event::TextEntered>()) {
        if (textEntered->unicode >= 32 && textEntered->unicode <= 126 && playerName.size() < 12u) {
            playerName.push_back(static_cast<char>(textEntered->unicode));
        }
    }

    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPressed->code == sf::Keyboard::Key::Backspace && !playerName.empty()) {
            playerName.pop_back();
        } else if (keyPressed->code == sf::Keyboard::Key::Up) {
            if (difficulty == Difficulty::Medium) {
                difficulty = Difficulty::Easy;
            } else if (difficulty == Difficulty::Hard) {
                difficulty = Difficulty::Medium;
            }
        } else if (keyPressed->code == sf::Keyboard::Key::Down) {
            if (difficulty == Difficulty::Easy) {
                difficulty = Difficulty::Medium;
            } else if (difficulty == Difficulty::Medium) {
                difficulty = Difficulty::Hard;
            }
        } else if (keyPressed->code == sf::Keyboard::Key::Enter) {
            if (playerName.empty()) {
                playerName = "Jogador";
            }
            startNewGame();
        }
    }
}

void Game::handlePlayingEvent(const sf::Event& event) {
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPressed->code == sf::Keyboard::Key::Up) {
            angle = wrapAngle(angle + angleStep);
        } else if (keyPressed->code == sf::Keyboard::Key::Down) {
            angle = wrapAngle(angle - angleStep);
        } else if (keyPressed->code == sf::Keyboard::Key::Right) {
            power = std::min(power + powerStep, maxPower);
        } else if (keyPressed->code == sf::Keyboard::Key::Left) {
            power = std::max(power - powerStep, minPower);
        } else if (keyPressed->code == sf::Keyboard::Key::Space && !isFiring && shotsRemaining > 0) {
            fireProjectile();
        } else if (keyPressed->code == sf::Keyboard::Key::Escape) {
            state = GameState::Menu;
            projectile.reset();
            isFiring = false;
            trajectoryPoints.clear();
        }
    }
}

void Game::handleRoundOverEvent(const sf::Event& event) {
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPressed->code == sf::Keyboard::Key::R) {
            startNewGame();
        } else if (keyPressed->code == sf::Keyboard::Key::M) {
            state = GameState::Menu;
        }
    }
}

void Game::updatePlaying(float deltaTime) {
    elapsedTime += deltaTime;

    if (!activeTarget.has_value()) {
        return;
    }

    if (isFiring && projectile) {
        projectile->update(deltaTime);
        addTrajectoryPoint(projectile->getPosition());

        const sf::Vector2f projectilePosition = projectile->getPosition();
        if (projectilePosition.y >= groundY || projectile->isOutOfBounds()) {
            projectile.reset();
            isFiring = false;
            trajectoryTimer = trajectoryDisplayDuration;
        } else if (activeTarget->isHit(projectilePosition)) {
            projectile.reset();
            isFiring = false;
            trajectoryTimer = trajectoryDisplayDuration;

            const DifficultyConfig config = getDifficultyConfig();
            const int timeBonus = std::max(20, 200 - static_cast<int>(elapsedTime * 12.f));
            const int attemptBonus = std::max(30, 130 - ((attemptsForCurrentTarget - 1) * 30));
            score += (config.scoreMultiplier * 100) + timeBonus + attemptBonus;

            ++targetsHit;
            if (targetsHit >= config.targetCount) {
                finishRound(true);
            } else {
                spawnTarget();
            }
        }
    }

    if (!isFiring && shotsRemaining <= 0 && state == GameState::Playing) {
        finishRound(false);
    }
}

void Game::renderMenu() {
    window.draw(titleText);
    window.draw(subtitleText);

    sf::Text nameLabel = makeText(font, 26, {28.f, 140.f}, sf::Color::White);
    nameLabel.setString("Nome: " + playerName + "_");
    window.draw(nameLabel);

    sf::Text difficultyLabel = makeText(font, 26, {28.f, 190.f}, sf::Color::White);
    difficultyLabel.setString("Dificuldade: " + getDifficultyName());
    window.draw(difficultyLabel);

    const DifficultyConfig config = getDifficultyConfig();
    sf::Text configText = makeText(font, 20, {28.f, 228.f}, sf::Color(200, 220, 255));
    configText.setString(
        "Alvos: " + std::to_string(config.targetCount) +
        " | Tiros: " + std::to_string(config.shotsAvailable) +
        " | Multiplicador: x" + std::to_string(config.scoreMultiplier));
    window.draw(configText);

    sf::Text helpText = makeText(font, 19, {28.f, 272.f}, sf::Color(220, 220, 220));
    helpText.setString("Use Up/Down para dificuldade, Backspace para apagar e Enter para iniciar.");
    window.draw(helpText);

    sf::Text rankingTitle = makeText(font, 24, {28.f, 340.f}, sf::Color(255, 215, 90));
    rankingTitle.setString("Maiores pontuacoes");
    window.draw(rankingTitle);

    if (highScores.empty()) {
        sf::Text emptyText = makeText(font, 18, {28.f, 378.f}, sf::Color(210, 210, 210));
        emptyText.setString("Nenhum recorde salvo ainda.");
        window.draw(emptyText);
        return;
    }

    float y = 378.f;
    for (std::size_t i = 0; i < highScores.size(); ++i) {
        const HighScoreEntry& entry = highScores[i];
        sf::Text row = makeText(font, 18, {28.f, y}, sf::Color(210, 210, 210));
        row.setString(
            std::to_string(i + 1) + ". " + entry.name +
            " - " + std::to_string(entry.score) +
            " pts - " + entry.difficulty +
            " - " + entry.date);
        window.draw(row);
        y += 28.f;
    }
}

void Game::renderPlaying() {
    sf::RectangleShape sky({windowWidth, groundY});
    sky.setFillColor(sf::Color(34, 44, 64));
    window.draw(sky);
    window.draw(ground);
    window.draw(cannon);

    for (const auto& point : trajectoryPoints) {
        window.draw(point);
    }

    if (projectile) {
        projectile->draw(window);
    }

    if (activeTarget.has_value()) {
        activeTarget->draw(window);
    }

    window.draw(angleText);
    window.draw(powerText);
    window.draw(scoreText);
    window.draw(shotsText);
    window.draw(targetText);
    window.draw(statusText);
}

void Game::renderRoundOver() {
    renderPlaying();

    sf::RectangleShape overlay({windowWidth - 120.f, 220.f});
    overlay.setFillColor(sf::Color(18, 22, 30, 230));
    overlay.setOutlineColor(sf::Color(255, 215, 90));
    overlay.setOutlineThickness(2.f);
    overlay.setPosition({60.f, 170.f});
    window.draw(overlay);

    sf::Text endTitle = makeText(font, 34, {88.f, 198.f}, sf::Color(255, 215, 90));
    endTitle.setString(roundWon ? "Rodada concluida!" : "Fim de jogo");
    window.draw(endTitle);

    sf::Text endScore = makeText(font, 24, {88.f, 248.f}, sf::Color::White);
    endScore.setString(
        playerName + " fez " + std::to_string(score) +
        " pontos em " + std::to_string(targetsHit) + " alvos.");
    window.draw(endScore);

    sf::Text endDetails = makeText(font, 20, {88.f, 288.f}, sf::Color(220, 220, 220));
    endDetails.setString("Tempo: " + std::to_string(static_cast<int>(elapsedTime)) +
                         "s | Dificuldade: " + getDifficultyName());
    window.draw(endDetails);

    sf::Text options = makeText(font, 20, {88.f, 334.f}, sf::Color(220, 220, 220));
    options.setString("Pressione R para jogar novamente ou M para voltar ao menu.");
    window.draw(options);
}

void Game::startNewGame() {
    state = GameState::Playing;
    roundWon = false;
    scoreSaved = false;
    score = 0;
    elapsedTime = 0.f;
    targetsHit = 0;
    attemptsForCurrentTarget = 0;
    angle = 45.f;
    power = 350.f;
    projectile.reset();
    isFiring = false;
    trajectoryPoints.clear();
    trajectoryTimer = 0.f;
    shotsRemaining = getDifficultyConfig().shotsAvailable;
    spawnTarget();
}

void Game::finishRound(bool playerWon) {
    roundWon = playerWon;
    state = GameState::RoundOver;
    projectile.reset();
    isFiring = false;
    activeTarget.reset();

    if (!scoreSaved) {
        registerHighScore();
        scoreSaved = true;
    }
}

void Game::spawnTarget() {
    static std::mt19937 generator(std::random_device{}());
    std::uniform_real_distribution<float> xDistribution(440.f, 740.f);
    std::uniform_real_distribution<float> yDistribution(150.f, 470.f);

    activeTarget.emplace(sf::Vector2f(xDistribution(generator), yDistribution(generator)));
    attemptsForCurrentTarget = 0;
}

void Game::fireProjectile() {
    trajectoryPoints.clear();
    trajectoryTimer = 0.f;
    projectile = std::make_unique<Projectile>(getShotStartPosition(), angle, power);
    addTrajectoryPoint(projectile->getPosition());
    isFiring = true;
    ++attemptsForCurrentTarget;
    consumeShot();
}

void Game::consumeShot() {
    --shotsRemaining;
    if (shotsRemaining <= 0 && !isFiring) {
        finishRound(false);
    }
}

void Game::updateHud() {
    if (state == GameState::Menu) {
        titleText.setString("SHOT");
        subtitleText.setString("Digite seu nome, escolha a dificuldade e pressione Enter.");
        return;
    }

    const DifficultyConfig config = getDifficultyConfig();
    angleText.setString("Angulo: " + std::to_string(static_cast<int>(angle)));
    powerText.setString("Forca: " + std::to_string(static_cast<int>(power)));
    scoreText.setString("Pontos: " + std::to_string(score));
    shotsText.setString("Tiros: " + std::to_string(std::max(0, shotsRemaining)));
    targetText.setString(
        "Alvo: " + std::to_string(std::min(targetsHit + 1, config.targetCount)) +
        "/" + std::to_string(config.targetCount));
    statusText.setString(
        "Jogador: " + playerName +
        " | Dificuldade: " + config.label +
        " | Tempo: " + std::to_string(static_cast<int>(elapsedTime)) + "s");
}

void Game::loadHighScores() {
    highScores.clear();

    std::ifstream input(highScoreFile);
    if (!input.is_open()) {
        return;
    }

    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        std::stringstream lineStream(line);
        HighScoreEntry entry;
        std::string scoreValue;

        if (std::getline(lineStream, entry.name, ';') &&
            std::getline(lineStream, scoreValue, ';') &&
            std::getline(lineStream, entry.difficulty, ';') &&
            std::getline(lineStream, entry.date, ';')) {
            entry.score = std::stoi(scoreValue);
            highScores.push_back(entry);
        }
    }

    std::sort(highScores.begin(), highScores.end(),
              [](const HighScoreEntry& left, const HighScoreEntry& right) {
                  return left.score > right.score;
              });

    if (highScores.size() > maxHighScores) {
        highScores.resize(maxHighScores);
    }
}

void Game::saveHighScores() const {
    std::ofstream output(highScoreFile, std::ios::trunc);
    for (const HighScoreEntry& entry : highScores) {
        output << entry.name << ';'
               << entry.score << ';'
               << entry.difficulty << ';'
               << entry.date << '\n';
    }
}

void Game::registerHighScore() {
    HighScoreEntry entry;
    entry.name = playerName.empty() ? "Jogador" : playerName;
    entry.score = score;
    entry.difficulty = getDifficultyName();
    entry.date = getCurrentDateString();

    highScores.push_back(entry);
    std::sort(highScores.begin(), highScores.end(),
              [](const HighScoreEntry& left, const HighScoreEntry& right) {
                  return left.score > right.score;
              });

    if (highScores.size() > maxHighScores) {
        highScores.resize(maxHighScores);
    }

    saveHighScores();
}

sf::Vector2f Game::getShotStartPosition() const {
    const float radians = angle * 3.14159265f / 180.f;
    const float cannonLength = cannon.getSize().x;
    const sf::Vector2f base = cannon.getPosition();

    return {
        base.x + std::cos(radians) * cannonLength,
        base.y - std::sin(radians) * cannonLength
    };
}

void Game::addTrajectoryPoint(const sf::Vector2f& position) {
    if (!trajectoryPoints.empty()) {
        const sf::Vector2f lastPosition = trajectoryPoints.back().getPosition();
        const float dx = position.x - lastPosition.x;
        const float dy = position.y - lastPosition.y;
        const float distance = std::sqrt((dx * dx) + (dy * dy));

        if (distance < trajectoryPointSpacing) {
            return;
        }
    }

    sf::CircleShape point(2.5f);
    point.setFillColor(sf::Color(255, 255, 0, 180));
    point.setOrigin({2.5f, 2.5f});
    point.setPosition(position);
    trajectoryPoints.push_back(point);
}

Game::DifficultyConfig Game::getDifficultyConfig() const {
    switch (difficulty) {
    case Difficulty::Easy:
        return {"Facil", 3, 10, 1};
    case Difficulty::Medium:
        return {"Medio", 5, 7, 2};
    case Difficulty::Hard:
        return {"Dificil", 7, 5, 3};
    }

    return {"Facil", 3, 10, 1};
}

std::string Game::getDifficultyName() const {
    return getDifficultyConfig().label;
}
