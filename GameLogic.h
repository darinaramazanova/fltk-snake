#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H

#include <FL/Fl.H>

#include <string>
#include <vector>

#include "GameTypes.h"

class GameWidget;
class LogicTests;

//  ЛОГИКА ИГРЫ
class GameLogic {
    friend class GameWidget; // доступ для фронтенда (рисование)
    friend class LogicTests; // доступ для тестов

private:
    std::vector<Point> snake;       //сегменты змейки
    int snake_len = 0;              //длина змеи в моменте
    int dx = 1;
    int dy = 0;                     //направление
    int pending_dx = 1;
    int pending_dy = 0;             //направление на следующий тик

    int apple_x = -1;
    int apple_y = -1;               //позиция яблока
    CellContent apple_type = CellContent::Apple; //яблоко или радуга
    int score = 0;                  //текущий счёт
    bool game_over = false;         //окончена ли игра
    bool paused = false;            //пауза (когда ушли в меню)

    GameMode mode = GameMode::Classic; //текущий режим
    double tick_seconds = 0.15;     //скорость игры

    Fl_Color head_color = FL_GREEN; //цвет головы
    Fl_Color body_color = FL_GREEN; //цвет тела
    int palette_index = 0;          //номер текущей палитры

    int highscore = 0;              //рекорд
    bool new_record = false;        //рекорд побит в этой партии

    // Бомбы
    std::vector<Point> bombs;
    int bomb_move_counter = 0;      //счётчик тиков

    // Стены
    std::vector<std::vector<bool>> walls; //true = стена

    void apply_mode_settings(); // задаёт скорость и загружает рекорд для режима
    std::string highscore_filename() const; // возвращает путь к файлу рекорда
    int load_highscore() const; // читает рекорд из файла
    void save_highscore(int value) const; // записывает рекорд в файл
    void apply_palette(int idx); // меняет цвета змейки по номеру палитры

    // Стены
    void clear_walls(); // очищает все стены
    void add_wall(int x, int y); // ставит одну стену
    void add_wall_h(int x1, int x2, int y); // ставит горизонтальную стену
    void add_wall_v(int x, int y1, int y2); // ставит вертикальную стену
    void generate_walls(); // создаёт набор стен для уровня
    bool is_wall(int x, int y) const; // проверяет, есть ли стена в клетке

    bool path_exists(int fx, int fy, int tx, int ty) const; // проверяет, есть ли путь от одной клетки до другой
    bool cell_busy(int x, int y, int ignore_bomb_idx = -1) const; // проверяет, занята ли клетка

    void spawn_bomb(int i); // ставит бомбу в случайную свободную клетку
    void spawn_apple(); // создаёт яблоко в подходящей клетке
    void move_bombs(); // двигает бомбы в случайные стороны
    const char* mode_name() const; // возвращает название режима

public:
    explicit GameLogic(GameMode m); // создаёт логику игры с выбранным режимом

    void reset(); // сбрасывает игру в начальное состояние
    void set_mode(GameMode m); // меняет режим и перезапускает игру
    void tick(); // выполняет один шаг игры
    void set_direction(int ndx, int ndy); // задаёт новое направление змейки
    void pause(); // ставит игру на паузу
};

#endif
