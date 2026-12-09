#include <FL/Fl.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>

#include "GameTypes.h"
#include "GameWidget.h"
#include "GameWindow.h"
#include "MenuWindow.h"

int main() {
    const int MENU_W = WIN_W;
    const int MENU_H = WIN_H;

    GameWindow game(WIN_W, WIN_H, "Змейка");
    GameWidget field(0, 0, WIN_W, WIN_H, GameMode::Classic);
    game.field = &field;
    game.end();

    MenuWindow menu(MENU_W, MENU_H, "Змейка — выбор режима");

    Fl_Box* title = new Fl_Box(0, MENU_H / 2 - 220, MENU_W, 70, "ЗМЕЙКА");
    title->labelsize(56);
    title->labelfont(FL_HELVETICA_BOLD);

    Fl_Box* subtitle = new Fl_Box(0, MENU_H / 2 - 140, MENU_W, 40, "Выбери режим игры");
    subtitle->labelsize(22);

    const int BW = 320;
    const int BH = 60;
    const int BX = (MENU_W - BW) / 2;
    const int BY_START = MENU_H / 2 - 60;
    const int BY_STEP = 80;

    Fl_Button* btn_easy = new Fl_Button(BX, BY_START, BW, BH, "Лёгкий (сквозь стены)");
    btn_easy->labelsize(18);
    btn_easy->callback(MenuWindow::start_easy, &menu);

    Fl_Button* btn_classic = new Fl_Button(BX, BY_START + BY_STEP, BW, BH, "Классика");
    btn_classic->labelsize(18);
    btn_classic->callback(MenuWindow::start_classic, &menu);

    Fl_Button* btn_hard = new Fl_Button(BX, BY_START + BY_STEP * 2, BW, BH, "Сложный (бомбы + стены)");
    btn_hard->labelsize(18);
    btn_hard->callback(MenuWindow::start_hard, &menu);

    menu.end();

    menu.game = &game;
    game.menu = &menu;

    menu.show();

    return Fl::run();
}
