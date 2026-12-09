#include "GameWidget.h"

#include <FL/Fl.H>
#include <FL/fl_draw.H>

#include <cstdio>

GameWidget::GameWidget(int x, int y, int w, int h, GameMode m) // создаёт игровой виджет и запускает таймер
    : Fl_Widget(x, y, w, h),
      logic(m)
{
    Fl::add_timeout(logic.tick_seconds, timer_cb, this);
}

GameWidget::~GameWidget() // снимает таймер при уничтожении объекта
{
    Fl::remove_timeout(timer_cb, this);
}

void GameWidget::reset() // сбрасывает игру в начальное состояние
{
    logic.reset();
}

void GameWidget::set_mode(GameMode m) // меняет режим и перезапускает игру
{
    logic.set_mode(m);
}

void GameWidget::set_direction(int ndx, int ndy) // задаёт новое направление змейки
{
    logic.set_direction(ndx, ndy);
}

void GameWidget::pause() // ставит игру на паузу
{
    logic.pause();
}

void GameWidget::draw_cell(int cx, int cy, Fl_Color color) // рисует обычную клетку
{
    fl_color(color);
    fl_rectf(x() + cx * CELL, y() + HUD_H + cy * CELL, CELL - 1, CELL - 1);
}

void GameWidget::draw_small_cell(int cx, int cy, Fl_Color color, int shrink) // рисует уменьшенную клетку
{
    fl_color(color);
    fl_rectf(
        x() + cx * CELL + shrink,
        y() + HUD_H + cy * CELL + shrink,
        CELL - 1 - shrink * 2,
        CELL - 1 - shrink * 2
    );
}

void GameWidget::draw_rainbow(int cx, int cy) // рисует радужное яблоко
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

void GameWidget::draw_bomb(int cx, int cy) // рисует бомбу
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

void GameWidget::draw_wall(int cx, int cy) // рисует стену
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

void GameWidget::draw() // рисует всё игровое поле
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
    if (logic.mode == GameMode::Hard) {
        for (int yy = 0; yy < ROWS; ++yy) {
            for (int xx = 0; xx < COLS; ++xx) {
                if (logic.walls[yy][xx]) draw_wall(xx, yy);
            }
        }
    }

    // Бомбы
    if (logic.mode == GameMode::Hard) {
        for (std::size_t i = 0; i < logic.bombs.size(); ++i) {
            if (logic.bombs[i].x >= 0)
                draw_bomb(logic.bombs[i].x, logic.bombs[i].y);
        }
    }

    // Яблоко
    if (logic.apple_x >= 0 && logic.apple_y >= 0) {
        if (logic.apple_type == CellContent::Apple) {
            draw_small_cell(logic.apple_x, logic.apple_y, fl_rgb_color(255, 150, 170), 3);
        } else {
            draw_rainbow(logic.apple_x, logic.apple_y);
        }
    }

    // Змейка
    for (int i = 0; i < logic.snake_len; ++i) {
        if (i == 0) draw_cell(logic.snake[i].x, logic.snake[i].y, logic.head_color);
        else        draw_cell(logic.snake[i].x, logic.snake[i].y, logic.body_color);
    }

    fl_color(FL_BLACK);
    fl_font(FL_HELVETICA_BOLD, 20);
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Счёт: %d", logic.score);
    fl_draw(buf, x() + 10, y() + 28);

    std::snprintf(buf, sizeof(buf), "Рекорд: %d", logic.highscore);
    fl_draw(buf, x(), y() + 8, w() - 10, 24, FL_ALIGN_RIGHT);

    std::snprintf(buf, sizeof(buf), "Режим: %s", logic.mode_name());
    fl_draw(buf, x(), y() + 8, w(), 24, FL_ALIGN_CENTER);

    if (logic.game_over) {
        fl_color(fl_rgb_color(180, 0, 0));
        fl_font(FL_HELVETICA_BOLD, 48);
        fl_draw("GAME OVER", x(), y() + h() / 2 - 60, w(), 60, FL_ALIGN_CENTER);

        fl_color(FL_BLACK);
        fl_font(FL_HELVETICA, 18);
        fl_draw("R — заново, Esc — в меню",
                x(), y() + h() / 2 + 10, w(), 30, FL_ALIGN_CENTER);

        if (logic.new_record) {
            fl_color(fl_rgb_color(0, 100, 0));
            fl_font(FL_HELVETICA_BOLD, 22);
            fl_draw("НОВЫЙ РЕКОРД!",
                    x(), y() + h() / 2 + 50, w(), 30, FL_ALIGN_CENTER);
        }
    }
}

void GameWidget::timer_cb(void* data) // вызывается таймером и запускает tick()
{
    GameWidget* g = static_cast<GameWidget*>(data);
    g->logic.tick();
    g->redraw();
    Fl::repeat_timeout(g->logic.tick_seconds, timer_cb, g);
}
