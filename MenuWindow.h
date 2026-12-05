#ifndef MENU_WINDOW_H
#define MENU_WINDOW_H

#include <FL/Fl_Window.H>
#include <FL/Fl_Double_Window.H>

#include "GameTypes.h"

class GameWindow;

//  ОКНО МЕНЮ
class MenuWindow : public Fl_Double_Window {
public:
    GameWindow* game;

    MenuWindow(int w, int h, const char* title);

    static void start_easy(Fl_Widget*, void* data);
    static void start_classic(Fl_Widget*, void* data);
    static void start_hard(Fl_Widget*, void* data);

    void start_game(GameMode mode);
};

#endif
