#include "GameWindow.h"

#include <FL/Fl.H>
#include "GameField.h"

GameWindow::GameWindow(int w, int h, const char* title)
    : Fl_Double_Window(w, h, title) {
    field = nullptr;
    menu = nullptr;
}

int GameWindow::handle(int event) {
    if (event == FL_KEYDOWN && field) {
        int key = Fl::event_key();
        if (key == FL_Right) { field->set_direction(1, 0); return 1; }
        else if (key == FL_Left) { field->set_direction(-1, 0); return 1; }
        else if (key == FL_Up) { field->set_direction(0, -1); return 1; }
        else if (key == FL_Down) { field->set_direction(0, 1); return 1; }
        else if (key == 'r' || key == 'R') {
            field->reset();
            field->redraw();
            return 1;
        }
        else if (key == FL_Escape && menu) {
            field->paused = true;
            hide();
            menu->show();
            return 1;
        }
    }
    return Fl_Double_Window::handle(event);
}
