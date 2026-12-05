#include "GameField.h"

#include <FL/Fl.H>
#include <FL/fl_draw.H>

#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {
std::mt19937& rng() // возвращает общий генератор случайных чисел
{
    static std::mt19937 gen(std::random_device{}());
    return gen;
}

int rand_int(int lo, int hi) // возвращает случайное целое число в диапазоне [lo, hi]
{
    std::uniform_int_distribution<int> dist(lo, hi);
    return dist(rng());
}
}

GameField::GameField(int x, int y, int w, int h, GameMode m) // создаёт игровое поле и запускает таймер
    : Fl_Widget(x, y, w, h),
      snake(static_cast<std::size_t>(MAX_LEN)),
      bombs(static_cast<std::size_t>(BOMB_COUNT)),
      walls(static_cast<std::size_t>(ROWS), std::vector<bool>(static_cast<std::size_t>(COLS), false))
{
    mode = m;               //запомнил режим
    apply_mode_settings();
    reset();                //ставит змею в начальное положение
    paused = true;          //до старта игры из меню не двигаемся
    Fl::add_timeout(tick_seconds, timer_cb, this);
}

GameField::~GameField() // снимает таймер при уничтожении объекта
{
    Fl::remove_timeout(timer_cb, this);
}

void GameField::apply_mode_settings() // задаёт скорость и загружает рекорд для режима
{
    if (mode == GameMode::Easy)         tick_seconds = 0.15;
    else if (mode == GameMode::Classic) tick_seconds = 0.15;
    else                                tick_seconds = 0.11;    //задала скорости
    highscore = load_highscore();
}

std::string GameField::highscore_filename() const // возвращает путь к файлу рекорда
{
    std::string name = "highscore_hard.txt";
    if (mode == GameMode::Easy)    name = "highscore_easy.txt";
    else if (mode == GameMode::Classic) name = "highscore_classic.txt";

#ifdef _WIN32
    char exe_path[1024]; // буфер для полного пути к exe
    DWORD len = GetModuleFileNameA(nullptr, exe_path, sizeof(exe_path)); // получить путь к текущему exe
    if (len > 0 && len < sizeof(exe_path)) { // путь получен и не обрезан
        std::string path(exe_path, len); // строка с путём к exe
        std::size_t pos = path.find_last_of("\\/"); // найти последний слеш (граница папки и имени файла)
        if (pos != std::string::npos) { // слеш найден
            return path.substr(0, pos + 1) + name; // папка exe + имя файла рекорда
        }
    }
#endif

    return name; // если путь к exe получить не удалось, вернуть только имя файла
}

void GameField::set_mode(GameMode m) // меняет режим и перезапускает игру
{
    mode = m;
    apply_mode_settings();
    reset();
    redraw();
}

int GameField::load_highscore() const // читает рекорд из файла
{
    std::ifstream in(highscore_filename());
    if (!in) return 0;                //файла нет - рекорд 0
    int value = 0;
    in >> value;                      //читает одно целое число
    if (!in) return 0;
    return value;
}

void GameField::save_highscore(int value) const // записывает рекорд в файл
{
    std::ofstream out(highscore_filename());
    if (!out) return;
    out << value << '\n';             //записать число
}

//палитры для радужного шара
void GameField::apply_palette(int idx) // меняет цвета змейки по номеру палитры
{
    switch (idx % 4) {
        case 0:  head_color = fl_rgb_color(220,  20,  20); body_color = fl_rgb_color(160,   0,   0); break;
        case 1:  head_color = fl_rgb_color( 80, 120, 255); body_color = fl_rgb_color( 30,  60, 200); break;
        case 2:  head_color = fl_rgb_color(255, 200,  40); body_color = fl_rgb_color(200, 140,   0); break;
        case 3:  head_color = fl_rgb_color(180,  80, 220); body_color = fl_rgb_color(110,  30, 160); break;
        default: break;
    }
}

// Стены

void GameField::clear_walls() // очищает все стены
{
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            walls[y][x] = false;
        }
    }
}

void GameField::add_wall(int x, int y) // ставит одну стену
{
    //защита от выхода за границы
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;
    walls[y][x] = true;
}

void GameField::add_wall_h(int x1, int x2, int y) // ставит горизонтальную стену
{
    for (int x = x1; x <= x2; ++x) add_wall(x, y);
}

void GameField::add_wall_v(int x, int y1, int y2) // ставит вертикальную стену
{
    for (int y = y1; y <= y2; ++y) add_wall(x, y);
}

void GameField::generate_walls() // создаёт набор стен для уровня
{
    clear_walls();
    if (mode != GameMode::Hard) return;

    // далеко от центра (15,15),
    // где стартует змейка.
    add_wall_v(5,  5,  8);
    add_wall_v(24, 5,  8);
    add_wall_h(14, 16, 3);
    add_wall_h(5,  8,  22);
    add_wall_h(21, 24, 22);
}

bool GameField::is_wall(int x, int y) const // проверяет, есть ли стена в клетке
{
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return false;
    return walls[y][x];   //вне поля - не стена
}

bool GameField::path_exists(int fx, int fy, int tx, int ty) const // проверяет, есть ли путь от одной клетки до другой
{
    if (fx == tx && fy == ty) return true;

    std::vector<std::vector<bool>> visited(static_cast<std::size_t>(ROWS),std::vector<bool>(static_cast<std::size_t>(COLS), false));

    std::vector<Point> queue;
    queue.reserve(static_cast<std::size_t>(COLS * ROWS));

    std::size_t head = 0;
    queue.push_back({fx, fy});
    visited[fy][fx] = true;

    const int ddx[4] = {1, -1, 0, 0};
    const int ddy[4] = {0, 0, 1, -1};

    while (head < queue.size()) {
        Point cur = queue[head];
        ++head;

        for (int d = 0; d < 4; ++d) {
            int nx = cur.x + ddx[d];
            int ny = cur.y + ddy[d];

            if (mode == GameMode::Easy) {
                if (nx < 0) nx = COLS - 1;
                if (nx >= COLS) nx = 0;
                if (ny < 0) ny = ROWS - 1;
                if (ny >= ROWS) ny = 0;
            } else {
                if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS) continue;
            }

            if (visited[ny][nx]) continue;
            if (is_wall(nx, ny)) continue;

            bool blocked = false;
            for (int i = 0; i < snake_len; ++i) {
                if (snake[i].x == nx && snake[i].y == ny) { blocked = true; break; }
            }
            if (!blocked) {
                for (std::size_t i = 0; i < bombs.size(); ++i) {
                    if (bombs[i].x == nx && bombs[i].y == ny) { blocked = true; break; }
                }
            }
            if (blocked) continue;

            if (nx == tx && ny == ty) return true;

            visited[ny][nx] = true;
            queue.push_back({nx, ny});
        }
    }
    return false;
}

//проверка, занята ли клетка
bool GameField::cell_busy(int x, int y, int ignore_bomb_idx) const // проверяет, занята ли клетка
{
    for (int i = 0; i < snake_len; ++i) {
        if (snake[i].x == x && snake[i].y == y) return true;
    }

    if (apple_x == x && apple_y == y) return true;

    for (std::size_t i = 0; i < bombs.size(); ++i) {
        if (static_cast<int>(i) == ignore_bomb_idx) continue;
        if (bombs[i].x == x && bombs[i].y == y) return true;
    }

    if (is_wall(x, y)) return true;

    return false;
}

void GameField::spawn_bomb(int i) // ставит бомбу в случайную свободную клетку
{
    int front_x = snake[0].x + dx;
    int front_y = snake[0].y + dy;

    for (int attempt = 0; attempt < 200; ++attempt) {
        int x = rand_int(0, COLS - 1);
        int y = rand_int(0, ROWS - 1);
        if (cell_busy(x, y, i)) continue;
        if (x == front_x && y == front_y) continue;
        bombs[i] = {x, y};
        return;
    }
    // fallback: первая свободная клетка
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            if (cell_busy(x, y, i)) continue;
            if (x == front_x && y == front_y) continue;
            bombs[i] = {x, y};
            return;
        }
    }
    // свободных клеток нет
    bombs[i] = {-1, -1};
}

void GameField::reset() // сбрасывает игру в начальное состояние
{
    snake_len = 3;
    snake[0] = {15, 15};
    snake[1] = {14, 15};
    snake[2] = {13, 15};
    for (int i = 3; i < MAX_LEN; ++i) {
        snake[i] = {-1, -1};
    }

    dx = 1;
    dy = 0;
    pending_dx = 1;
    pending_dy = 0;
    score = 0;
    game_over = false;
    paused = false;
    new_record = false;
    palette_index = 0;
    apply_palette(palette_index);

    // Сначала стены
    generate_walls();

    // Сброс яблока до расстановки бомб
    apple_x = -1;
    apple_y = -1;

    // Потом бомбы (до яблока, чтобы spawn_apple видел корректные данные)
    bomb_move_counter = 0;
    for (std::size_t i = 0; i < bombs.size(); ++i) {
        bombs[i] = {-1, -1};
    }
    if (mode == GameMode::Hard) {
        for (int i = 0; i < BOMB_COUNT; ++i) {
            spawn_bomb(i);
        }
    }

    // Потом яблоко
    spawn_apple();
}

void GameField::spawn_apple() // создаёт яблоко в подходящей клетке
{
    if (rand_int(0, 99) < 20) apple_type = CellContent::Rainbow; //шанс радужного шара
    else                      apple_type = CellContent::Apple;

    for (int attempt = 0; attempt < 200; ++attempt) {
        int x = rand_int(0, COLS - 1);
        int y = rand_int(0, ROWS - 1);

        if (cell_busy(x, y)) continue;
        if (!path_exists(snake[0].x, snake[0].y, x, y)) continue;

        apple_x = x;
        apple_y = y;
        return;
    }

    //первая свободная клетка, до которой есть путь
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            if (cell_busy(x, y)) continue;
            if (!path_exists(snake[0].x, snake[0].y, x, y)) continue;
            apple_x = x;
            apple_y = y;
            return;
        }
    }

    //если пути нет, берём любую свободную клетку
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            if (!cell_busy(x, y)) {
                apple_x = x;
                apple_y = y;
                return;
            }
        }
    }

    //свободных клеток нет
    apple_x = -1;
    apple_y = -1;
    game_over = true;
}

void GameField::draw_cell(int cx, int cy, Fl_Color color) // рисует обычную клетку
{
    fl_color(color);
    fl_rectf(x() + cx * CELL, y() + HUD_H + cy * CELL, CELL - 1, CELL - 1);
}

void GameField::draw_small_cell(int cx, int cy, Fl_Color color, int shrink) // рисует уменьшенную клетку
{
    fl_color(color);
    fl_rectf(
        x() + cx * CELL + shrink,
        y() + HUD_H + cy * CELL + shrink,
        CELL - 1 - shrink * 2,
        CELL - 1 - shrink * 2
    );
}

void GameField::draw_rainbow(int cx, int cy) // рисует радужное яблоко
{
    int cxp = x() + cx * CELL + CELL / 2;
    int cyp = y() + HUD_H + cy * CELL + CELL / 2;
    int r_out = CELL / 2 - 2;
    int r_in  = CELL / 4;

    fl_color(fl_rgb_color(255, 150,  40));
    fl_pie(cxp - r_out, cyp - r_out, r_out * 2, r_out * 2, 0, 360);

    fl_color(fl_rgb_color(255, 230,  80));
    fl_pie(cxp - r_in, cyp - r_in, r_in * 2, r_in * 2, 0, 360);

    fl_color(FL_WHITE);
    int r_c = r_in / 2;
    fl_pie(cxp - r_c, cyp - r_c, r_c * 2, r_c * 2, 0, 360);
}

void GameField::draw_bomb(int cx, int cy) // рисует бомбу
{
    int cxp = x() + cx * CELL + CELL / 2;
    int cyp = y() + HUD_H + cy * CELL + CELL / 2 + 2;
    int r = CELL / 2 - 2;

    fl_color(FL_BLACK);
    fl_pie(cxp - r, cyp - r, r * 2, r * 2, 0, 360); //тело

    fl_color(fl_rgb_color(100, 100, 100));
    int r_hl = r / 3;
    fl_pie(cxp - r + r_hl, cyp - r + r_hl,
           r_hl * 2, r_hl * 2, 0, 360);             //блик

    fl_color(fl_rgb_color(120, 70, 30));
    fl_line_style(FL_SOLID, 2);
    fl_line(cxp, cyp - r, cxp + 3, cyp - r - 4);   //фитиль
    fl_line_style(FL_SOLID, 1);
}

//Рисует стену — тонкую красную рамку по границам клетки
void GameField::draw_wall(int cx, int cy) // рисует стену
{
    int px = x() + cx * CELL;
    int py = y() + HUD_H + cy * CELL;

    const int T = 3;   // толщина полосы

    fl_color(fl_rgb_color(220, 30, 30));

    // Верхняя полоса
    fl_rectf(px, py, CELL, T);
    // Нижняя полоса
    fl_rectf(px, py + CELL - T, CELL, T);
    // Левая полоса
    fl_rectf(px, py, T, CELL);
    // Правая полоса
    fl_rectf(px + CELL - T, py, T, CELL);
}

const char* GameField::mode_name() const // возвращает название режима
{
    if (mode == GameMode::Easy)    return "Лёгкий";
    if (mode == GameMode::Classic) return "Классика";
    return "Сложный";
}

void GameField::draw() // рисует всё игровое поле
{
    int fy = y() + HUD_H;

    //панель
    fl_color(fl_rgb_color(180, 235, 130));
    fl_rectf(x(), y(), w(), HUD_H);

    //фон поля
    fl_color(fl_rgb_color(200, 255, 150));
    fl_rectf(x(), fy, w(), CELL * ROWS);
    //сетка
    fl_color(fl_rgb_color(0, 130, 0));
    for (int i = 0; i <= COLS; ++i)
        fl_line(x() + i * CELL, fy, x() + i * CELL, fy + CELL * ROWS);
    for (int j = 0; j <= ROWS; ++j)
        fl_line(x(), fy + j * CELL, x() + w(), fy + j * CELL);

    // Стены
    if (mode == GameMode::Hard) {
        for (int yy = 0; yy < ROWS; ++yy) {
            for (int xx = 0; xx < COLS; ++xx) {
                if (walls[yy][xx]) draw_wall(xx, yy);
            }
        }
    }

    // Бомбы
    if (mode == GameMode::Hard) {
        for (std::size_t i = 0; i < bombs.size(); ++i) {
            if (bombs[i].x >= 0)
                draw_bomb(bombs[i].x, bombs[i].y);
        }
    }

    // Яблоко
    if (apple_x >= 0 && apple_y >= 0) {
        if (apple_type == CellContent::Apple) {
            draw_small_cell(apple_x, apple_y, fl_rgb_color(255, 150, 170), 3);
        } else {
            draw_rainbow(apple_x, apple_y);
        }
    }

    // Змейка
    for (int i = 0; i < snake_len; ++i) {
        if (i == 0) draw_cell(snake[i].x, snake[i].y, head_color);
        else        draw_cell(snake[i].x, snake[i].y, body_color);
    }

    fl_color(FL_BLACK);
    fl_font(FL_HELVETICA_BOLD, 20);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Счёт: %d", score);
    fl_draw(buf, x() + 10, y() + 28);

    std::snprintf(buf, sizeof(buf), "Рекорд: %d", highscore);
    fl_draw(buf, x(), y() + 8, w() - 10, 24, FL_ALIGN_RIGHT);

    std::snprintf(buf, sizeof(buf), "Режим: %s", mode_name());
    fl_draw(buf, x(), y() + 8, w(), 24, FL_ALIGN_CENTER);

    if (game_over) {
        fl_color(fl_rgb_color(180, 0, 0));
        fl_font(FL_HELVETICA_BOLD, 48);
        fl_draw("GAME OVER", x(), y() + h() / 2 - 60, w(), 60, FL_ALIGN_CENTER);

        fl_color(FL_BLACK);
        fl_font(FL_HELVETICA, 18);
        fl_draw("R — заново, Esc — в меню",
                x(), y() + h() / 2 + 10, w(), 30, FL_ALIGN_CENTER);

        if (new_record) {
            fl_color(fl_rgb_color(0, 100, 0));
            fl_font(FL_HELVETICA_BOLD, 22);
            fl_draw("НОВЫЙ РЕКОРД!",
                    x(), y() + h() / 2 + 50, w(), 30, FL_ALIGN_CENTER);
        }
    }
}

void GameField::move_bombs() // двигает бомбы в случайные стороны
{
    int front_x = snake[0].x + dx;
    int front_y = snake[0].y + dy;

    for (std::size_t i = 0; i < bombs.size(); ++i) {
        int dir = rand_int(0, 3);
        int ndx = 0;
        int ndy = 0;
        if (dir == 0) ndx = 1;
        else if (dir == 1) ndx = -1;
        else if (dir == 2) ndy = 1;
        else ndy = -1;

        int nx = bombs[i].x + ndx;
        int ny = bombs[i].y + ndy;

        if (nx < 0 || nx >= COLS || ny < 0 || ny >= ROWS) continue;
        if (cell_busy(nx, ny, static_cast<int>(i))) continue;
        if (nx == front_x && ny == front_y) continue;

        bombs[i].x = nx;
        bombs[i].y = ny;
    }
}

void GameField::tick() // выполняет один шаг игры
{
    if (game_over || paused) return;

    dx = pending_dx;
    dy = pending_dy;

    Point old_tail = snake[snake_len - 1];

    for (int i = snake_len - 1; i > 0; --i)
        snake[i] = snake[i - 1];

    snake[0].x += dx;
    snake[0].y += dy;

    // Край поля
    if (snake[0].x < 0 || snake[0].x >= COLS ||
        snake[0].y < 0 || snake[0].y >= ROWS) {
        if (mode == GameMode::Easy) {
            if (snake[0].x < 0)     snake[0].x = COLS - 1;
            if (snake[0].x >= COLS) snake[0].x = 0;
            if (snake[0].y < 0)     snake[0].y = ROWS - 1;
            if (snake[0].y >= ROWS) snake[0].y = 0;
        } else {
            if (snake[0].x < 0)     snake[0].x = 0;
            if (snake[0].x >= COLS) snake[0].x = COLS - 1;
            if (snake[0].y < 0)     snake[0].y = 0;
            if (snake[0].y >= ROWS) snake[0].y = ROWS - 1;
            game_over = true;
            redraw();
            return;
        }
    }

    // Внутренняя стена
    if (mode == GameMode::Hard && is_wall(snake[0].x, snake[0].y)) {
        game_over = true;
        redraw();
        return;
    }

    // Укус себя
    for (int i = 1; i < snake_len; ++i) {
        if (snake[i].x == snake[0].x && snake[i].y == snake[0].y) {
            game_over = true;
            redraw();
            return;
        }
    }

    // Яблоко
    if (snake[0].x == apple_x && snake[0].y == apple_y) {
        if (apple_type == CellContent::Apple) {
            if (snake_len < MAX_LEN) {
                snake[snake_len] = old_tail;
                ++snake_len;
            }
            ++score;
        } else {
            ++palette_index;
            apply_palette(palette_index);
            ++score;
        }

        if (score > highscore) {
            highscore = score;
            new_record = true;
            save_highscore(highscore);
        }

        spawn_apple();
    }

    // Бомбы
    if (mode == GameMode::Hard) {
        for (std::size_t i = 0; i < bombs.size(); ++i) {
            if (snake[0].x == bombs[i].x && snake[0].y == bombs[i].y) {
                int old_len = snake_len;
                snake_len -= 3;
                if (snake_len < 1) snake_len = 1;
                for (int k = snake_len; k < old_len; ++k) {
                    snake[k] = {-1, -1};
                }

                score -= 2;
                if (score < 0) score = 0;

                spawn_bomb(static_cast<int>(i));
                break;
            }
        }

        ++bomb_move_counter;
        if (bomb_move_counter >= BOMB_MOVE_EVERY) {
            bomb_move_counter = 0;
            move_bombs();
        }
    }

    redraw();
}

void GameField::set_direction(int ndx, int ndy) // задаёт новое направление змейки
{
    if (game_over || paused) return;
    if (ndx == -dx && ndy == -dy) return;
    if (pending_dx != dx || pending_dy != dy) return; // только один поворот за тик
    pending_dx = ndx;
    pending_dy = ndy;
}

void GameField::timer_cb(void* data) // вызывается таймером и запускает tick()
{
    GameField* g = static_cast<GameField*>(data);
    g->tick();
    Fl::repeat_timeout(g->tick_seconds, timer_cb, g);
}
