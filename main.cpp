#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <cstdlib>
#include <vector>
#include <iostream>

constexpr int FIELD_CELL_TYPE_NONE = 0;
constexpr int FIELD_CELL_TYPE_APPLE = -1;
constexpr int FIELD_CELL_TYPE_WALL = -2;

constexpr int SNAKE_DIRECTRION_UP = 0;
constexpr int SNAKE_DIRECTRION_RIGHT = 1;
constexpr int SNAKE_DIRECTRION_DOWN = 2;
constexpr int SNAKE_DIRECTRION_LEFT = 3;
constexpr int LIVES = 3;
constexpr int MENU_MAIN = 0;
constexpr int MENU_SETTINGS = 1;


constexpr const char* MENU_ITEM_START = "Start new game";
constexpr const char* MENU_ITEM_RESUME = "Resume game";
constexpr const char* MENU_ITEM_SETTINGS = "Settings";
constexpr const char* MENU_ITEM_QUIT = "Quit";
constexpr const char* MENU_ITEM_BACK = "Back to main menu";
constexpr const char* MENU_ITEM_VOLUME = "Volume";


struct game_field
{
    float cell = 35;
    int field[25][35]; // 35 - X,25 - Y
};
struct Game_State
{
    float score_bar_height = 60;
    int snake_x = 0;
    int snake_y = 0;
    int snake_length = 0;
    int snake_direction = SNAKE_DIRECTRION_RIGHT;
    int score = 0;
};

Game_State now_game_state;

game_field now_field;

std::vector<Game_State> game_last_states;
int lives = 0;
bool game_started = false;
bool game_over = false;
bool game_paused = true;
int current_menu = MENU_MAIN;
int current_main_menu_item_index = 0;
int current_settings_menu_item_index = 0;
int game_over_timeout = 0;
bool rollback = false;
int settings_volume = 50;
unsigned int window_width = 35 * now_field.cell;
unsigned int window_height = 25 * now_field.cell + now_game_state.score_bar_height;


sf::Texture snake_texture{ "images/snake.png" };
sf::Sprite snake{ snake_texture };

sf::Texture head_texture{ "images/head.png" };
sf::Sprite head{ head_texture };

sf::Texture none_texture{ "images/none.png" };
sf::Sprite none{ none_texture };

sf::Texture apple_texture{ "images/apple.png" };
sf::Sprite apple{ apple_texture };

sf::Texture wall_texture{ "images/wall.png" };
sf::Sprite wall{ wall_texture };

sf::Texture life_texture{ "images/life.png" };
sf::Sprite life{ life_texture };

sf::SoundBuffer sb_menu_navigate{ "sounds/menu-navigate-02.wav" };
sf::Sound sound_menu_navigate{ sb_menu_navigate };

sf::SoundBuffer sb_game_start{ "sounds/jingle-achievement-01.wav" };
sf::Sound sound_game_start{ sb_game_start };

sf::SoundBuffer sb_ate_apple{ "sounds/collect-point-01.wav" };
sf::Sound sound_ate_apple{ sb_ate_apple };

sf::SoundBuffer sb_died_against_the_wall{ "sounds/explosion-02.wav" };
sf::Sound sound_died_against_the_wall{ sb_died_against_the_wall };

sf::SoundBuffer sb_ate_himself{ "sounds/explosion-00.wav" };
sf::Sound sound_ate_himself{ sb_ate_himself };

sf::Font font_score{ "fonts/ShockMintFund-YzA8v.ttf" };
sf::Text text_score{ font_score,"",36};

sf::Font font_title{ "fonts/BigfatScript-2OvA8.otf" };
sf::Text text_title{ font_title,"Snake", 40 };

sf::Font font_game_over{ "fonts/BigOldBoldy-dEjR.ttf" };
sf::Text text_game_over{ font_game_over,"GAME OVER",120 };

sf::Font font_menu{ "fonts/BigOldBoldy-dEjR.ttf" };
std::vector<std::unique_ptr<sf::Text>> text_main_menu_items;
std::vector<std::string> main_menu_items = { MENU_ITEM_START, MENU_ITEM_SETTINGS, MENU_ITEM_QUIT };
std::vector<std::unique_ptr<sf::Text>> text_settings_menu_items;
std::vector<std::string> settings_menu_items = { MENU_ITEM_BACK, MENU_ITEM_VOLUME };


void draw_score_bar(sf::RenderWindow& window)
{
    window.draw(text_title);

    text_score.setString("Score: " + std::to_string(now_game_state.score));
    text_score.setPosition({ window_width - text_score.getLocalBounds().size.x - 20, 10 });
    window.draw(text_score);

    for (int i = 0; i < lives; i++) 
    {
        life.setPosition({ static_cast<float>((window_width - LIVES * 48) / 2 + i * 48), static_cast<float>((now_game_state.score_bar_height - 48) / 2 )});
        window.draw(life);
    }
}


int get_random_empty_cell()
{
    int empty_cell_count = 0;
    for (int j = 0; j < 25; j++) 
    {
        for (int i = 0; i < 35; i++) 
        {
            if (now_field.field[j][i] == FIELD_CELL_TYPE_NONE)
            {
                empty_cell_count++;
            }
        }
    }
    int target_empty_cell_index = std::rand() % empty_cell_count;
    int empty_cell_index = 0;
    for (int j = 0; j < 25; j++) 
    {
        for (int i = 0; i < 35; i++) 
        {
            if (now_field.field[j][i] == FIELD_CELL_TYPE_NONE)
            {
                if (empty_cell_index == target_empty_cell_index) 
                {
                    return j * 35 + i;
                }
                empty_cell_index++;
            }
        }
    }
    return -1;
}

void add_apple()
{
    int apple_pos = get_random_empty_cell();
    if (apple_pos != -1) 
    {
        now_field.field[apple_pos / 35][apple_pos % 35] = FIELD_CELL_TYPE_APPLE;
    }
}


void clear_field()
{
    for (int j = 0; j < 25; j++) 
    {
        for (int i = 0; i < 35; i++) 
        {
            now_field.field[j][i] = FIELD_CELL_TYPE_NONE;
        }
    }
    for (int i = 0; i < now_game_state.snake_length; i++)
    {
        now_field.field[now_game_state.snake_y][now_game_state.snake_x - i] = now_game_state.snake_length - i;
    }
    for (int i = 0; i < 35; i++)
    {
        if (i < 5 || 35 - i - 1 < 5) 
        {
            now_field.field[0][i] = FIELD_CELL_TYPE_WALL;
            now_field.field[25 - 1][i] = FIELD_CELL_TYPE_WALL;
        }
    }
    for (int i = 1; i < 25 - 1; i++) 
    {
        if (i < 5 || 25 - i - 1 < 5) 
        {
            now_field.field[i][0] = FIELD_CELL_TYPE_WALL;
            now_field.field[i][35 - 1] = FIELD_CELL_TYPE_WALL;
        }
    }
    add_apple();
}

void draw_field(sf::RenderWindow& window)
{
    for (int j = 0; j < 25; j++) 
    {
        for (int i = 0; i < 35; i++) 
        {
            switch (now_field.field[j][i])
            {
            case FIELD_CELL_TYPE_NONE:
                none.setPosition({ i * now_field.cell, j * now_field.cell + now_game_state.score_bar_height });
                window.draw(none);
                break;
            case FIELD_CELL_TYPE_APPLE:
                apple.setPosition({ i * now_field.cell, j * now_field.cell + now_game_state.score_bar_height });
                window.draw(apple);
                break;
            case FIELD_CELL_TYPE_WALL:
                wall.setPosition({ i * now_field.cell, j * now_field.cell + now_game_state.score_bar_height });
                window.draw(wall);
                break;
            default:
                if (now_field.field[j][i] == now_game_state.snake_length)
                {
                    float offset_x = head.getLocalBounds().size.x / 2;
                    float offset_y = head.getLocalBounds().size.y / 2;
                    head.setPosition({ i * now_field.cell + offset_x, j * now_field.cell + now_game_state.score_bar_height + offset_y });
                    head.setOrigin({ offset_x, offset_y });
                    switch (now_game_state.snake_direction)
                    {
                    case SNAKE_DIRECTRION_UP:
                        head.setRotation(sf::degrees(0.f));
                        break;
                    case SNAKE_DIRECTRION_RIGHT:
                        head.setRotation(sf::degrees(90.f));
                        break;
                    case SNAKE_DIRECTRION_DOWN:
                        head.setRotation(sf::degrees(180.f));
                        break;
                    case SNAKE_DIRECTRION_LEFT:
                        head.setRotation(sf::degrees(-90.f));
                        break;
                    }
                    window.draw(head);
                }
                else 
                {
                    snake.setPosition({i * now_field.cell, j *  now_field.cell + now_game_state.score_bar_height});
                    window.draw(snake);
                }
            }
        }
    }
}


void draw_main_menu(sf::RenderWindow& window)
{
    float const menu_padding_horizontal = 40;
    float const menu_padding_vertical = 30;
    float const menu_item_interval = 20;

    float menu_item_max_width = 0;
    float current_menu_item_offset_y = 0;
    for (int i = 0; i < text_main_menu_items.size(); i++) 
    {
        if (main_menu_items.at(i) == MENU_ITEM_START) 
        {
            if (!game_over && game_started) 
            {
                text_main_menu_items.at(i)->setString(MENU_ITEM_RESUME);
            }
            else 
            {
                text_main_menu_items.at(i)->setString(MENU_ITEM_START);
            }
        }
        text_main_menu_items.at(i)->setPosition({ 0, current_menu_item_offset_y });
        text_main_menu_items.at(i)->setFillColor(current_main_menu_item_index == i ? sf::Color(224, 224, 224) : sf::Color(128, 128, 128));
        current_menu_item_offset_y += text_main_menu_items.at(i)->getLocalBounds().size.y + menu_item_interval;
        menu_item_max_width = std::max(menu_item_max_width, text_main_menu_items.at(i)->getLocalBounds().size.x);
    }

    float const menu_width = menu_item_max_width + menu_padding_horizontal * 2;
    float const menu_height = current_menu_item_offset_y - menu_item_interval + menu_padding_vertical * 2;

    float const menu_position_x = (window_width - menu_width) / 2;
    float const menu_position_y = (window_height - menu_height) / 2;

    sf::RectangleShape menu_rect(sf::Vector2f(menu_width, menu_height));
    menu_rect.setPosition({ menu_position_x, menu_position_y });
    menu_rect.setFillColor(sf::Color(0, 0, 0, 224));
    window.draw(menu_rect);

    for (int i = 0; i < text_main_menu_items.size(); i++) 
    {
        text_main_menu_items.at(i)->move({ menu_position_x + menu_padding_horizontal, menu_position_y + menu_padding_vertical });
        window.draw(*text_main_menu_items.at(i));
    }
}

void draw_settings_menu(sf::RenderWindow& window)
{
    float  menu_padding_horizontal = 40;
    float  menu_padding_vertical = 30;
    float  menu_item_interval = 20;

    float menu_item_max_width = 0;
    float current_menu_item_offset_y = 0;
    for (int i = 0; i < text_settings_menu_items.size(); i++) 
    {
        if (settings_menu_items.at(i) == MENU_ITEM_VOLUME) 
        {
            text_settings_menu_items.at(i)->setString(settings_menu_items.at(i) + ": " + std::to_string(settings_volume));
        }
        text_settings_menu_items.at(i)->setPosition({ 0, current_menu_item_offset_y });
        text_settings_menu_items.at(i)->setFillColor(current_settings_menu_item_index == i ? sf::Color(224, 224, 224) : sf::Color(128, 128, 128));
        current_menu_item_offset_y += text_settings_menu_items.at(i)->getLocalBounds().size.y + menu_item_interval;
        menu_item_max_width = std::max(menu_item_max_width, text_settings_menu_items.at(i)->getLocalBounds().size.x);
    }

    float  menu_width = menu_item_max_width + menu_padding_horizontal * 2;
    float  menu_height = current_menu_item_offset_y - menu_item_interval + menu_padding_vertical * 2;

    float  menu_position_x = (window_width - menu_width) / 2;
    float  menu_position_y = (window_height - menu_height) / 2;

    sf::RectangleShape menu_rect(sf::Vector2f(menu_width, menu_height));
    menu_rect.setPosition({ menu_position_x, menu_position_y });
    menu_rect.setFillColor(sf::Color(0, 0, 0, 224));
    window.draw(menu_rect);

    for (int i = 0; i < text_settings_menu_items.size(); i++) 
    {
        text_settings_menu_items.at(i)->move({ menu_position_x + menu_padding_horizontal, menu_position_y + menu_padding_vertical });
        window.draw(*text_settings_menu_items.at(i));
    }
}


void start_game()
{
    now_game_state.snake_x = 35 / 2;
    now_game_state.snake_y = 25 / 2;
    now_game_state.snake_length = 4;
    now_game_state.snake_direction = SNAKE_DIRECTRION_RIGHT;
    now_game_state.score = 0;
    game_started = true;
    game_over = false;
    game_paused = false;
    lives = LIVES;
    clear_field();
    sound_game_start.play();
}

void finish_game()
{
    game_over = true;
    game_paused = true;
    game_over_timeout = 20;
    current_main_menu_item_index = 0;
}

void snake_died()
{
    lives--;
    if (lives > 0) 
    {
        rollback = true;
    }
    else 
    {
        finish_game();
    }
}

void grow_snake()
{
    for (int j = 0; j < 25; j++) 
    {
        for (int i = 0; i < 35; i++) 
        {
            if (now_field.field[j][i] > FIELD_CELL_TYPE_NONE)
            {
                now_field.field[j][i]++;
            }
        }
    }
}


void set_volume()
{
    sound_menu_navigate.setVolume(settings_volume);
    sound_game_start.setVolume(settings_volume);
    sound_ate_apple.setVolume(settings_volume);
    sound_died_against_the_wall.setVolume(settings_volume);
    sound_ate_himself.setVolume(settings_volume);
}


void make_move()
{
    game_last_states.push_back(now_game_state);
    if (game_last_states.size() > 10) 
    {
        game_last_states.erase(game_last_states.begin());
    }
    switch (now_game_state.snake_direction)
    {
    case SNAKE_DIRECTRION_UP:
        now_game_state.snake_y--;
        if (now_game_state.snake_y < 0)
        {
            now_game_state.snake_y = 25 - 1;
        }
        break;
    case SNAKE_DIRECTRION_RIGHT:
        now_game_state.snake_x++;
        if (now_game_state.snake_x > 35 - 1)
        {
            now_game_state.snake_x = 0;
        }
        break;
    case SNAKE_DIRECTRION_DOWN:
        now_game_state.snake_y++;
        if (now_game_state.snake_y > 25 - 1)
        {
            now_game_state.snake_y = 0;
        }
        break;
    case SNAKE_DIRECTRION_LEFT:
        now_game_state.snake_x--;
        if (now_game_state.snake_x < 0)
        {
            now_game_state.snake_x = 35 - 1;
        }
        break;
    }

    if (now_field.field[now_game_state.snake_y][now_game_state.snake_x] != FIELD_CELL_TYPE_NONE)
    {
        switch (now_field.field[now_game_state.snake_y][now_game_state.snake_x])
        {
        case FIELD_CELL_TYPE_APPLE:
            sound_ate_apple.play();
            now_game_state.snake_length++;
            now_game_state.score++;
            grow_snake();
            add_apple();
            break;
        case FIELD_CELL_TYPE_WALL:
            sound_died_against_the_wall.play();
            snake_died();
            break;
        default:
            if (now_field.field[now_game_state.snake_y][now_game_state.snake_x] > 1)
            {
                sound_ate_himself.play();
                snake_died();
            }
        }
    }

    if (!game_over && !rollback) 
    {
        for (int j = 0; j < 25; j++) 
        {
            for (int i = 0; i < 35; i++) 
            {
                if (now_field.field[j][i] > FIELD_CELL_TYPE_NONE)
                {
                    now_field.field[j][i]--;
                }
            }
        }
        now_field.field[now_game_state.snake_y][now_game_state.snake_x] = now_game_state.snake_length;
    }
}


void init_game()
{
    std::srand(time(NULL));
    clear_field();


    set_volume();

    text_score.setFillColor(sf::Color::Black);

    text_title.setFillColor(sf::Color::Black);
    text_title.setPosition({ 20, 0 });

    text_game_over.setFillColor(sf::Color::Red);
    text_game_over.setPosition({(window_width - text_game_over.getLocalBounds().size.x) / 2, (window_height - text_game_over.getLocalBounds().size.y + now_game_state.score_bar_height) / 2});


    text_main_menu_items.reserve(main_menu_items.size()); 
    for (const auto& item : main_menu_items)
    {
        text_main_menu_items.push_back(std::make_unique<sf::Text>(font_menu, item, 40));
        //text_main_menu_items.back()->setString(main_menu_items.at(j));
        //j++;
        //text_main_menu_items.back()->setCharacterSize(40);
        /*text_main_menu_items.back().setFont(font_menu);*/
    }

    //for (int i = 0; i < main_menu_items.size(); i++) 
    //{
    //    text_main_menu_items.emplace_back(sf::Font{});
    //    
    //    
    //    
    //}


    text_settings_menu_items.reserve(settings_menu_items.size());
    for (const auto& item : settings_menu_items)
    {
        text_settings_menu_items.push_back(std::make_unique<sf::Text>(font_menu, item, 40));
        //text_settings_menu_items.back()->setString(settings_menu_items.at(i));
        //i++;
        //text_settings_menu_items.back()->setCharacterSize(40);
    }
    //for (int i = 0; i < settings_menu_items.size(); i++) 
    //{
    //    text_settings_menu_items.emplace_back(sf::Font{}); // равно sf::Text{font};
    //    text_settings_menu_items.back().setString(settings_menu_items.at(i));
    //    text_settings_menu_items.back().setFont(font_menu);
    //    
    //}
}

// масштаб = scale
// поменять границы поля на свое.
// sf::Vector2f - для хранения x,y точек. Только положение.
// массив же int field хранит каждую ячейку поля




int main()
{
    init_game();
    sf::Image icon_window;
    if (!icon_window.loadFromFile("images/icon_snake.jpg"))
    {
        return 1;
    }
    

    sf::RenderWindow window(sf::VideoMode({ window_width, window_height }), "Snake");
    window.setIcon(icon_window);

    std::vector<int> snake_direction_queue;

    while (window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (game_paused) 
                {
                    if (game_over_timeout == 0) 
                    {
                        if (current_menu == MENU_MAIN) 
                        {
                            switch (keyPressed->code)
                            {
                            case sf::Keyboard::Key::Up:
                                sound_menu_navigate.play();
                                current_main_menu_item_index--;
                                if (current_main_menu_item_index < 0) 
                                {
                                    current_main_menu_item_index = text_main_menu_items.size() - 1;
                                }
                                break;
                            case sf::Keyboard::Key::Down:
                                sound_menu_navigate.play();
                                current_main_menu_item_index++;
                                if (current_main_menu_item_index > text_main_menu_items.size() - 1) 
                                {
                                    current_main_menu_item_index = 0;
                                }
                                break;
                            case sf::Keyboard::Key::Enter:
                                sound_menu_navigate.play();
                                if (main_menu_items.at(current_main_menu_item_index) == MENU_ITEM_START) 
                                {
                                    if (!game_over && game_started) 
                                    {
                                        game_paused = false;
                                    }
                                    else 
                                    {
                                        start_game();
                                    }
                                }
                                if (main_menu_items.at(current_main_menu_item_index) == MENU_ITEM_SETTINGS) 
                                {
                                    current_menu = MENU_SETTINGS;
                                    current_settings_menu_item_index = 0;
                                }
                                if (main_menu_items.at(current_main_menu_item_index) == MENU_ITEM_QUIT) 
                                {
                                    window.close();
                                }
                                break;
                            case sf::Keyboard::Key::Escape:
                                sound_menu_navigate.play();
                                if (!game_over && game_started) 
                                {
                                    game_paused = false;
                                }
                                break;
                            }
                        }
                        else if (current_menu == MENU_SETTINGS) 
                        {
                            switch (keyPressed->code)
                            {
                            case sf::Keyboard::Key::Up:
                                sound_menu_navigate.play();
                                current_settings_menu_item_index--;
                                if (current_settings_menu_item_index < 0) 
                                {
                                    current_settings_menu_item_index = text_settings_menu_items.size() - 1;
                                }
                                break;
                            case sf::Keyboard::Key::Down:
                                sound_menu_navigate.play();
                                current_settings_menu_item_index++;
                                if (current_settings_menu_item_index > text_settings_menu_items.size() - 1) 
                                {
                                    current_settings_menu_item_index = 0;
                                }
                                break;
                            case sf::Keyboard::Key::Left:
                                if (settings_menu_items.at(current_settings_menu_item_index) == MENU_ITEM_VOLUME) 
                                {
                                    if (settings_volume > 0) 
                                    {
                                        settings_volume -= 5;
                                        set_volume();
                                        sound_menu_navigate.play();
                                    }
                                }
                                break;
                            case sf::Keyboard::Key::Right:
                                if (settings_menu_items.at(current_settings_menu_item_index) == MENU_ITEM_VOLUME) 
                                {
                                    if (settings_volume < 100) 
                                    {
                                        settings_volume += 5;
                                        set_volume();
                                        sound_menu_navigate.play();
                                    }
                                }
                                break;
                            case sf::Keyboard::Key::Enter:
                                sound_menu_navigate.play();
                                if (settings_menu_items.at(current_settings_menu_item_index) == MENU_ITEM_BACK) 
                                {
                                    current_menu = MENU_MAIN;
                                }
                                break;
                            case sf::Keyboard::Key::Escape:
                                sound_menu_navigate.play();
                                current_menu = MENU_MAIN;
                                break;
                            }
                        }
                    }
                    else 
                    {
                        game_over_timeout = 0;
                    }
                }
                else 
                {
                    int snake_direction_last = snake_direction_queue.empty() ? now_game_state.snake_direction : snake_direction_queue.at(0);
                    switch (keyPressed->code)
                    {
                    case sf::Keyboard::Key::Up:
                        if (snake_direction_last != SNAKE_DIRECTRION_UP && snake_direction_last != SNAKE_DIRECTRION_DOWN)
                        {
                            if (snake_direction_queue.size() < 2) 
                            {
                                snake_direction_queue.insert(snake_direction_queue.begin(), SNAKE_DIRECTRION_UP);
                            }
                        }
                        break;
                    case sf::Keyboard::Key::Right:
                        if (snake_direction_last != SNAKE_DIRECTRION_RIGHT && snake_direction_last != SNAKE_DIRECTRION_LEFT)
                        {
                            if (snake_direction_queue.size() < 2) 
                            {
                                snake_direction_queue.insert(snake_direction_queue.begin(), SNAKE_DIRECTRION_RIGHT);
                            }
                        }
                        break;
                    case sf::Keyboard::Key::Down:
                        if (snake_direction_last != SNAKE_DIRECTRION_DOWN && snake_direction_last != SNAKE_DIRECTRION_UP)
                        {
                            if (snake_direction_queue.size() < 2) 
                            {
                                snake_direction_queue.insert(snake_direction_queue.begin(), SNAKE_DIRECTRION_DOWN);
                            }
                        }
                        break;
                    case sf::Keyboard::Key::Left:
                        if (snake_direction_last != SNAKE_DIRECTRION_LEFT && snake_direction_last != SNAKE_DIRECTRION_RIGHT)
                        {
                            if (snake_direction_queue.size() < 2) 
                            {
                                snake_direction_queue.insert(snake_direction_queue.begin(), SNAKE_DIRECTRION_LEFT);
                            }
                        }
                        break;
                    case sf::Keyboard::Key::Escape:
                        game_paused = true;
                        break;
                    }
                }
            }
        }
        if (!snake_direction_queue.empty()) 
        {
            now_game_state.snake_direction = snake_direction_queue.back();
            snake_direction_queue.pop_back();
        }

        if (!game_paused) 
        {
            if (!rollback) 
            {
                make_move();
            }
            else {
                if (!game_last_states.empty()) 
                {
                    now_game_state = game_last_states.back();
                    game_last_states.pop_back();
                }
                else 
                {
                    rollback = false;
                }
            }
        }

        window.clear(sf::Color(183, 212, 168));

        draw_field(window);
        draw_score_bar(window);

        if (game_over) 
        {
            window.draw(text_game_over);
            if (game_over_timeout > 0) 
            {
                game_over_timeout--;
            }
        }

        if (game_paused && game_over_timeout == 0) 
        {
            switch (current_menu) 
            {
            case MENU_MAIN:
                draw_main_menu(window);
                break;
            case MENU_SETTINGS:
                draw_settings_menu(window);
                break;
            }
        }

        window.display();

        sf::sleep(sf::milliseconds(100));
    }

    return 0;
}
