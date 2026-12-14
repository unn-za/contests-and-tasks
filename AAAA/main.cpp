#include <SFML/Graphics.hpp>
#include <iostream>
#include <random>
#include <ctime>
#include <algorithm>
#include <SFML/Audio.hpp>
#include <vector>
#include <fstream>
#include <filesystem>


class Button {
public:
    sf::RectangleShape shape;
    sf::Text text;
    bool isVisible;
    sf::Vector2f size;
    sf::Vector2f windowSize;

    Button(const sf::Font& font, const std::string& btnText,
           const sf::Vector2f& position, const sf::Vector2f& btnSize,
           const sf::Vector2f& winSize) {
        size = btnSize;
        windowSize = winSize;

        shape.setSize(size);
        shape.setFillColor(sf::Color(100, 150, 200));
        shape.setOutlineColor(sf::Color::White);
        shape.setOutlineThickness(2);

        shape.setOrigin(size.x / 2, size.y / 2);
        shape.setPosition(position);

        text.setFont(font);
        text.setString(btnText);
        text.setCharacterSize(24);
        text.setFillColor(sf::Color::White);
        text.setStyle(sf::Text::Bold);

        sf::FloatRect textBounds = text.getLocalBounds();
        text.setOrigin(textBounds.left + textBounds.width / 2,
                      textBounds.top + textBounds.height / 2);
        text.setPosition(position);

        isVisible = true;
    }

    void setOpacity(sf::Uint8 alpha) {
        sf::Color fill = shape.getFillColor();
        fill.a = alpha;
        shape.setFillColor(fill);

        sf::Color outline = shape.getOutlineColor();
        outline.a = alpha;
        shape.setOutlineColor(outline);

        sf::Color textColor = text.getFillColor();
        textColor.a = alpha;
        text.setFillColor(textColor);
    }

    void setPosition(const sf::Vector2f& pos) {
        shape.setPosition(pos);
        text.setPosition(pos);
    }

    bool cover(const sf::Vector2f& mousePos) {
        if (!isVisible) return false;
        return shape.getGlobalBounds().contains(mousePos);
    }

    bool click(const sf::Vector2f& mousePos) {
        if (!isVisible) return false;
        return shape.getGlobalBounds().contains(mousePos);
    }

    void move_random() {
        if (!isVisible) return;
        static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
        std::uniform_real_distribution<float> distX(size.x / 2, windowSize.x - size.x / 2);
        std::uniform_real_distribution<float> distY(size.y / 2, windowSize.y - size.y / 2);

        float newX = distX(rng);
        float newY = distY(rng);

        shape.setPosition(newX, newY);
        text.setPosition(newX, newY);
    }

    void draw(sf::RenderWindow& window) {
        if (isVisible) {
            window.draw(shape);
            window.draw(text);
        }
    }
};

// состояния игры — добавил RhythmGame для новой мини-игры
enum class GameState {
    JumpingStart,
    WinScreen,
    MenuButton,
    MainMenu,
    RhythmGame,   // новая игра: жмём стрелочки
    Create
};

struct Note {
    int timeMs;
    std::string arrow;
};

bool saveSong(const std::vector<Note>& song) {
    std::error_code error;
    std::filesystem::create_directories("../songs", error);
    if (error) return false;

    // ищем свободный номер, чтоб не затереть прошлый трек
    int number = 1;
    std::string name = "../songs/song1.txt";

    while (std::filesystem::exists(name, error)) {
        number++;
        name = "../songs/song" + std::to_string(number) + ".txt";
    }

    if (error) return false;

    std::ofstream file(name);

    if (!file) return false;

    for (const Note& note : song) {
        file << note.timeMs << " " << note.arrow << "\n";
    }

    file.close();
    return file.good();
}


// стрелка в виде 7-угольника — проще, чем искать юникод-символы в шрифте
sf::ConvexShape makeArrowShape() {
    sf::ConvexShape a;
    a.setPointCount(7);
    a.setPoint(0, sf::Vector2f(0, -30));    // остриё
    a.setPoint(1, sf::Vector2f(20, -5));    // правое плечо
    a.setPoint(2, sf::Vector2f(7, -5));     // угол головы справа
    a.setPoint(3, sf::Vector2f(7, 25));     // низ справа
    a.setPoint(4, sf::Vector2f(-7, 25));    // низ слева
    a.setPoint(5, sf::Vector2f(-7, -5));    // угол головы слева
    a.setPoint(6, sf::Vector2f(-20, -5));   // левое плечо
    return a;
}

// случайная стрелка из трёх (вверх / влево / вправо)
sf::Keyboard::Key randomArrowKey(std::mt19937& rng) {
    std::uniform_int_distribution<int> d(0, 2);
    int r = d(rng);
    if (r == 0) return sf::Keyboard::Up;
    if (r == 1) return sf::Keyboard::Left;
    return sf::Keyboard::Right;
}


int main() {
    const unsigned int WINDOW_WIDTH = 800;
    const unsigned int WINDOW_HEIGHT = 600;
    sf::RenderWindow window(sf::VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Unzaz puz");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.loadFromFile("arial.ttf")) {
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
            std::cerr << "шрифт ааоаоаоаоаоаоаоао" << std::endl;
            return -1;
        }
    }

    // Загрузка изображения для отображения после нажатия кнопки
    sf::Texture winTexture;
    winTexture.loadFromFile("../squid.png");

    sf::Sprite winSprite;
    winSprite.setTexture(winTexture);

    sf::Vector2u textureSize = winTexture.getSize();
    float scale = std::min(800.0f / textureSize.x, 600.0f / textureSize.y) * 0.8f;
    winSprite.setScale(scale, scale);

    sf::FloatRect spriteBounds = winSprite.getLocalBounds();
    winSprite.setOrigin(spriteBounds.width / 2, spriteBounds.height / 2);
    winSprite.setPosition(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2);

    sf::Vector2f buttonSize(120, 60);
    Button startButton(font, "START",
                       sf::Vector2f(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2),
                       buttonSize,
                       sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));

    Button menuButton(font, "MENU",
                      sf::Vector2f(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2),
                      buttonSize,
                      sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    menuButton.isVisible = false;

    // === кнопка PLAY для главного меню ===
    // ставим под заголовком, скрыта пока не дойдём до MainMenu
    Button playButton(font, "PLAY",
                      sf::Vector2f(WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f + 20.f),
                      buttonSize,
                      sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    playButton.isVisible = false;

    Button createButton(font, "CREATE",
                        sf::Vector2f(WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f + 100.f),
                        buttonSize,
                        sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));

    std::vector<Note> song;
    sf::Clock songClock;

    sf::Text createHint("Press LEFT, UP or RIGHT\nEnter - save    Esc - cancel", font, 26);
    createHint.setPosition(240, 150);

    sf::Text songInfo("", font, 26);
    songInfo.setPosition(240, 300);

    sf::Text gameTitle;
    gameTitle.setFont(font);
    gameTitle.setString("UnPlay");
    gameTitle.setCharacterSize(96);
    gameTitle.setFillColor(sf::Color::White);
    gameTitle.setStyle(sf::Text::Bold);
    sf::FloatRect titleBounds = gameTitle.getLocalBounds();
    gameTitle.setOrigin(titleBounds.left + titleBounds.width / 2,
                        titleBounds.top + titleBounds.height / 2);
    gameTitle.setPosition(WINDOW_WIDTH / 2.f, 110.f);

    sf::Text menuHint;
    menuHint.setFont(font);
    menuHint.setString("Main menu");
    menuHint.setCharacterSize(28);
    menuHint.setFillColor(sf::Color(170, 170, 170));
    sf::FloatRect hintBounds = menuHint.getLocalBounds();
    menuHint.setOrigin(hintBounds.left + hintBounds.width / 2,
                       hintBounds.top + hintBounds.height / 2);
    menuHint.setPosition(WINDOW_WIDTH / 2.f, 190.f);

    sf::Music winMusic;
    if (!winMusic.openFromFile("../R_cali.ogg"))
        std::cerr << "No music found";

    GameState state = GameState::JumpingStart;

    sf::Clock phaseClock;
    bool wasHovered = false;

    const float WIN_SCREEN_DURATION = 7.0f;
    const float FADE_IN_DURATION    = 3.0f;

    const sf::Vector2f CENTER(WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f);

    // ============ ПЕРЕМЕННЫЕ ДЛЯ ИГРЫ СО СТРЕЛКАМИ ============
    std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));

    std::vector<sf::Keyboard::Key> noteQueue;   // [0] текущая, [1] и [2] — следующие
    float currentNoteTime = 0;                  // сколько секунд висит текущая стрелка
    float flashTimer = 0;                       // таймер вспышки
    bool inFlash = false;                       // сейчас показываем результат
    bool flashSuccess = false;                  // правильно нажали или нет
    sf::Clock rhythmClock;
    const float NOTE_TIME_LIMIT = 1.0f;         // 1 секунда на нажатие

    // подсказка внизу экрана
    sf::Text rhythmHint;
    rhythmHint.setFont(font);
    rhythmHint.setString("Press the arrow keys!");
    rhythmHint.setCharacterSize(24);
    rhythmHint.setFillColor(sf::Color(150, 150, 160));
    sf::FloatRect rh = rhythmHint.getLocalBounds();
    rhythmHint.setOrigin(rh.left + rh.width / 2, rh.top + rh.height / 2);
    rhythmHint.setPosition(WINDOW_WIDTH / 2.f, WINDOW_HEIGHT - 60.f);

    // запуск новой игры со стрелками
    auto startRhythmGame = [&]() {
        noteQueue.clear();
        noteQueue.push_back(randomArrowKey(rng));
        noteQueue.push_back(randomArrowKey(rng));
        noteQueue.push_back(randomArrowKey(rng));
        currentNoteTime = 0;
        flashTimer = 0;
        inFlash = false;
        flashSuccess = false;
        rhythmClock.restart();
    };

    while (window.isOpen()) {
        sf::Event event;

        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        // фаза заставки
        if (state == GameState::WinScreen) {
            float elapsed = phaseClock.getElapsedTime().asSeconds();

            if (elapsed < WIN_SCREEN_DURATION) {
                menuButton.isVisible = false;
            }
            else if (elapsed < WIN_SCREEN_DURATION + FADE_IN_DURATION) {
                float t = (elapsed - WIN_SCREEN_DURATION) / FADE_IN_DURATION;
                menuButton.isVisible = true;
                menuButton.setPosition(CENTER);
                menuButton.setOpacity(static_cast<sf::Uint8>(255 * t));
                winSprite.setColor(sf::Color(255, 255, 255,
                                             static_cast<sf::Uint8>(255 * (1.0f - t))));
            }
            else {
                state = GameState::MenuButton;
                menuButton.isVisible = true;
                menuButton.setPosition(CENTER);
                menuButton.setOpacity(255);
                winSprite.setColor(sf::Color(255, 255, 255, 0));
            }
        }

        // прыжок стартовой кнопки
        if (state == GameState::JumpingStart) {
            bool isHovered = startButton.cover(mousePos);
            if (isHovered && !wasHovered) {
                startButton.move_random();
                sf::sleep(sf::milliseconds(50));
            }
            wasHovered = isHovered;
        } else {
            wasHovered = false;
        }

        // === логика игры со стрелками ===
        if (state == GameState::RhythmGame) {
            float dt = rhythmClock.restart().asSeconds();

            if (inFlash) {
                flashTimer -= dt;
                if (flashTimer <= 0) {
                    inFlash = false;
                    // стрелка "сгорела" — сдвигаем очередь, добавляем новую
                    noteQueue.erase(noteQueue.begin());
                    noteQueue.push_back(randomArrowKey(rng));
                    currentNoteTime = 0;
                }
            } else {
                currentNoteTime += dt;
                // не успел нажать за секунду — промах
                if (currentNoteTime > NOTE_TIME_LIMIT) {
                    inFlash = true;
                    flashSuccess = false;
                    flashTimer = 0.3f;
                }
            }
        }

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            // === клавиатура ===
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    // из мини-игры — обратно в меню, иначе закрыть окно
                    if (state == GameState::RhythmGame || state == GameState::Create) {
                        window.setKeyRepeatEnabled(true);
                        state = GameState::MainMenu;
                        playButton.isVisible = true;
                    } else {
                        window.close();
                    }
                }
                else if (state == GameState::Create) {
                    sf::Keyboard::Key k = event.key.code;

                    std::string arrow;

                    if (k == sf::Keyboard::Left) arrow = "LEFT";
                    if (k == sf::Keyboard::Up) arrow = "UP";
                    if (k == sf::Keyboard::Right) arrow = "RIGHT";

                    if (!arrow.empty()) {
                        // считаем время с первой стрелки, а то пока сядешь поудобнее...
                        if (song.empty()) songClock.restart();

                        song.push_back({songClock.getElapsedTime().asMilliseconds(), arrow});

                        songInfo.setString("Notes: " + std::to_string(song.size()) + "    " + arrow);
                    }
                    else if (k == sf::Keyboard::Enter && !song.empty()) {
                        if (saveSong(song)) {
                            window.setKeyRepeatEnabled(true);
                            state = GameState::MainMenu;
                        } else {
                            songInfo.setString("Can't save. Press Enter to retry");
                        }
                    }
                }
                else if (state == GameState::RhythmGame && !inFlash) {
                    sf::Keyboard::Key k = event.key.code;
                    if (k == sf::Keyboard::Up ||
                        k == sf::Keyboard::Left ||
                        k == sf::Keyboard::Right) {
                        // правильно или нет — в любом случае вспышка и сдвиг
                        bool correct = (noteQueue[0] == k);
                        inFlash = true;
                        flashSuccess = correct;
                        flashTimer = 0.1f;
                    }
                }
            }

            // === мышь ===
            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {

                sf::Vector2f clickPos = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

                if (state == GameState::JumpingStart && startButton.click(clickPos)) {
                    startButton.isVisible = false;
                    state = GameState::WinScreen;
                    phaseClock.restart();
                    winSprite.setColor(sf::Color::White);
                    winMusic.stop();
                    winMusic.play();
                    std::cout << "!Z YOU WON Z!" << std::endl;
                }
                else if (state == GameState::MenuButton && menuButton.click(clickPos)) {
                    menuButton.isVisible = false;
                    winSprite.setColor(sf::Color(255, 255, 255, 0));
                    state = GameState::MainMenu;
                    // в главном меню показываем кнопку Play
                    playButton.isVisible = true;
                }
                else if (state == GameState::MainMenu && createButton.click(clickPos)) {
                    song.clear();
                    songInfo.setString("Notes: 0");

                    // зажали стрелку - записалась только одна
                    window.setKeyRepeatEnabled(false);

                    state = GameState::Create;
                }
                else if (state == GameState::MainMenu && playButton.click(clickPos)) {
                    // кликнули Play — запускаем мини-игру
                    playButton.isVisible = false;
                    state = GameState::RhythmGame;
                    startRhythmGame();
                }
            }
        }

        // === рендер ===
        if (state == GameState::MainMenu) {
            window.clear(sf::Color::Black);
            window.draw(gameTitle);
            window.draw(menuHint);
            playButton.draw(window);
            createButton.draw(window);
        }
        else if (state == GameState::Create) {
            window.clear(sf::Color(20, 20, 30));
            window.draw(createHint);
            window.draw(songInfo);
        }
        else if (state == GameState::RhythmGame) {
            window.clear(sf::Color(20, 20, 30));

            // рисуем три стрелки столбиком (текущая → следующая → через одну)
            for (int i = 0; i < 3 && i < (int)noteQueue.size(); i++) {
                sf::ConvexShape arr = makeArrowShape();

                float sc, alpha, y;
                if (i == 0)      { sc = 1.3f;  alpha = 255; y = 350; }  // текущая (в центре)
                else if (i == 1) { sc = 0.9f;  alpha = 160; y = 260; }  // следующая
                else             { sc = 0.65f; alpha = 80;  y = 190; }  // через одну

                // поворот под направление (по умолчанию остриё смотрит вверх)
                sf::Keyboard::Key k = noteQueue[i];
                if (k == sf::Keyboard::Left)       arr.setRotation(-90);
                else if (k == sf::Keyboard::Right) arr.setRotation(90);

                arr.setScale(sc, sc);

                sf::Color col = sf::Color::White;
                if (i == 0 && inFlash) {
                    col = flashSuccess ? sf::Color(80, 220, 100)   // зелёный
                                       : sf::Color(220, 60, 60);   // красный
                }
                col.a = (sf::Uint8)alpha;
                arr.setFillColor(col);
                arr.setOutlineColor(col);
                arr.setOutlineThickness(2);

                arr.setPosition(WINDOW_WIDTH / 2.f, y);
                window.draw(arr);
            }

            window.draw(rhythmHint);
        }
        else {
            window.clear(sf::Color(40, 40, 50));
            if (state == GameState::WinScreen) {
                window.draw(winSprite);
            }
            startButton.draw(window);
            menuButton.draw(window);
        }

        window.display();
    }

    return 0;
}