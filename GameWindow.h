#ifndef GAME_WINDOW_H
#define GAME_WINDOW_H

#include <FL/Fl_Window.H>
#include <FL/Fl_Double_Window.H>

class GameWidget;

//  ИГРОВОЕ ОКНО
class GameWindow : public Fl_Double_Window {
public:
    GameWidget* field;
    Fl_Window* menu;

    GameWindow(int w, int h, const char* title);

    int handle(int event) override;
};

#endif
