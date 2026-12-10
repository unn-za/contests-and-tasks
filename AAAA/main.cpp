#include <SFML/Graphics.hpp>
#include <iostream>
#include <random>
#include <ctime>
#include <algorithm>
#include <SFML/Audio.hpp>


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

        // origin смещается в центр для удобного позиционирования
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

    // плавное появление: 0 = невидимо, 255 = полностью видно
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

    // удобно двигать кнопку и текст вместе одной командой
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
        //static для однократной инициализации генератора
        static std::mt19937 rng(static_cast<unsigned>(std::time(nullptr)));
        // границы с учётом half-size чтобы кнопка не выходила за края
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

// состояния игры — так проще понимать что сейчас на экране
enum class GameState {
    JumpingStart,  // стартовая кнопка прыгает от мыши
    WinScreen,     // показываем сквида, потом кроссфейд в кнопку menu
    MenuButton,    // кнопка menu по центру, не прыгает, ждём клика
    MainMenu       // чёрный фон и заголовок UnPlay
};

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
    // стартовая кнопка — которая прыгает от мыши
    Button startButton(font, "START",
                       sf::Vector2f(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2),
                       buttonSize,
                       sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));

    // отдельная кнопка меню — появляется после сквида, ведёт в главное меню
    Button menuButton(font, "MENU",
                      sf::Vector2f(WINDOW_WIDTH / 2, WINDOW_HEIGHT / 2),
                      buttonSize,
                      sf::Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
    menuButton.isVisible = false;

    // заголовок UnPlay для главного меню
    sf::Text gameTitle;
    gameTitle.setFont(font);
    gameTitle.setString("UnPlay");
    gameTitle.setCharacterSize(96);
    gameTitle.setFillColor(sf::Color::White);
    gameTitle.setStyle(sf::Text::Bold);
    sf::FloatRect titleBounds = gameTitle.getLocalBounds();
    gameTitle.setOrigin(titleBounds.left + titleBounds.width / 2,
                        titleBounds.top + titleBounds.height / 2);
    // сверху по центру
    gameTitle.setPosition(WINDOW_WIDTH / 2.f, 110.f);

    // подпись под заголовком, чтобы меню не выглядело пустым
    sf::Text menuHint;
    menuHint.setFont(font);
    menuHint.setString("Main menu");
    menuHint.setCharacterSize(28);
    menuHint.setFillColor(sf::Color(170, 170, 170));
    sf::FloatRect hintBounds = menuHint.getLocalBounds();
    menuHint.setOrigin(hintBounds.left + hintBounds.width / 2,
                       hintBounds.top + hintBounds.height / 2);
    menuHint.setPosition(WINDOW_WIDTH / 2.f, 190.f);

    //добавляю музыку для заставки
    sf::Music winMusic;
    if (!winMusic.openFromFile("../R_cali.ogg"))
        std::cerr << "No music found";

    // начальное состояние — прыгающая кнопка старта
    GameState state = GameState::JumpingStart;

    // часы нужны чтобы отсчитывать секунды от клика по кнопке старта
    sf::Clock phaseClock;
    bool wasHovered = false;

    // сколько секунд показываем только сквида
    const float WIN_SCREEN_DURATION = 7.0f;
    // сколько секунд после этого кнопка menu проявляется
    const float FADE_IN_DURATION    = 3.0f;

    // центр окна — сюда поставим кнопку menu после заставки
    const sf::Vector2f CENTER(WINDOW_WIDTH / 2.f, WINDOW_HEIGHT / 2.f);

    while (window.isOpen()) {
        sf::Event event;

        //mapPixelToCoords для корректного преобразования при измененном view
        sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));

        // фаза заставки: считаем время и разруливаем переходы
        if (state == GameState::WinScreen) {
            float elapsed = phaseClock.getElapsedTime().asSeconds();

            if (elapsed < WIN_SCREEN_DURATION) {
                // первая фаза: только спрайт, кнопки нет
                menuButton.isVisible = false;
            }
            else if (elapsed < WIN_SCREEN_DURATION + FADE_IN_DURATION) {
                // вторая фаза: t от 0 до 1, сквид растворяется, menu проявляется
                float t = (elapsed - WIN_SCREEN_DURATION) / FADE_IN_DURATION;
                menuButton.isVisible = true;
                menuButton.setPosition(CENTER);
                // кнопка проявляется — альфа 0..255
                menuButton.setOpacity(static_cast<sf::Uint8>(255 * t));
                // спрайт растворяется — альфа 255..0
                winSprite.setColor(sf::Color(255, 255, 255,
                                             static_cast<sf::Uint8>(255 * (1.0f - t))));
            }
            else {
                // третья фаза: кнопка menu по центру, полностью видна, не прыгает
                state = GameState::MenuButton;
                menuButton.isVisible = true;
                menuButton.setPosition(CENTER);
                menuButton.setOpacity(255);
                winSprite.setColor(sf::Color(255, 255, 255, 0));
            }
        }

        // прыжок работает только на стартовой кнопке
        if (state == GameState::JumpingStart) {
            bool isHovered = startButton.cover(mousePos);
            // реагируем только на момент начала наведения, а не постоянное нахождение
            if (isHovered && !wasHovered) {
                startButton.move_random();
                // добавил задержку тк были баги при резких движениях мыши
                sf::sleep(sf::milliseconds(50));
            }
            wasHovered = isHovered;
        } else {
            wasHovered = false;
        }

        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::MouseButtonPressed &&
                event.mouseButton.button == sf::Mouse::Left) {

                // используем координаты из события для точности
                sf::Vector2f clickPos = window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y));

                // клик по стартовой — запускаем заставку со сквидом
                if (state == GameState::JumpingStart && startButton.click(clickPos)) {
                    startButton.isVisible = false;
                    state = GameState::WinScreen;
                    phaseClock.restart();
                    winSprite.setColor(sf::Color::White);
                    winMusic.stop();
                    winMusic.play();
                    std::cout << "!Z YOU WON Z!" << std::endl;
                }
                // клик по menu — переходим в главное меню
                else if (state == GameState::MenuButton && menuButton.click(clickPos)) {
                    menuButton.isVisible = false;
                    winSprite.setColor(sf::Color(255, 255, 255, 0));
                    state = GameState::MainMenu;
                }
            }

            if (event.type == sf::Event::KeyPressed &&
                event.key.code == sf::Keyboard::Escape) {
                window.close();
            }
        }

        // рисуем в зависимости от состояния
        if (state == GameState::MainMenu) {
            // чёрный фон и заголовок UnPlay сверху
            window.clear(sf::Color::Black);
            window.draw(gameTitle);
            window.draw(menuHint);
        }
        else {
            window.clear(sf::Color(40, 40, 50));
            // сквид виден только во время заставки и кроссфейда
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