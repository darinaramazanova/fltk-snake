#ifndef GAME_WIDGET_H
#define GAME_WIDGET_H

#include <FL/Fl.H>
#include <FL/Fl_Widget.H>

#include "GameLogic.h"
#include "GameTypes.h"

//  ИГРОВОЙ ВИДЖЕТ (ФРОНТЕНД)
class GameWidget : public Fl_Widget {
private:
    GameLogic logic; // бекенд игры

    void draw_cell(int cx, int cy, Fl_Color color); // рисует обычную клетку
    void draw_small_cell(int cx, int cy, Fl_Color color, int shrink); // рисует уменьшенную клетку
    void draw_rainbow(int cx, int cy); // рисует радужное яблоко
    void draw_bomb(int cx, int cy); // рисует бомбу
    void draw_wall(int cx, int cy); // рисует стену

    static void timer_cb(void* data); // вызывается таймером и запускает tick()

public:
    GameWidget(int x, int y, int w, int h, GameMode m); // создаёт игровой виджет и запускает таймер
    ~GameWidget() override; // снимает таймер при уничтожении объекта

    void draw() override; // рисует всё игровое поле
    void reset(); // сбрасывает игру в начальное состояние
    void set_mode(GameMode m); // меняет режим и перезапускает игру
    void set_direction(int ndx, int ndy); // задаёт новое направление змейки
    void pause(); // ставит игру на паузу
};

#endif
