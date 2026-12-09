#include "MenuWindow.h"

#include "GameWidget.h"
#include "GameWindow.h"

MenuWindow::MenuWindow(int w, int h, const char* title)
    : Fl_Double_Window(w, h, title) {
    game = nullptr;
}

void MenuWindow::start_easy(Fl_Widget*, void* data) {
    static_cast<MenuWindow*>(data)->start_game(GameMode::Easy);
}

void MenuWindow::start_classic(Fl_Widget*, void* data) {
    static_cast<MenuWindow*>(data)->start_game(GameMode::Classic);
}

void MenuWindow::start_hard(Fl_Widget*, void* data) {
    static_cast<MenuWindow*>(data)->start_game(GameMode::Hard);
}

void MenuWindow::start_game(GameMode mode) {
    if (!game) return;
    game->field->set_mode(mode);
    hide();
    game->show();
    game->field->redraw();
}
