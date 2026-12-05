#ifndef GAME_TYPES_H
#define GAME_TYPES_H

constexpr int CELL = 20;             //размер клетки в пикселях
constexpr int COLS = 30;             //число столбцов
constexpr int ROWS = 30;             //число строк
constexpr int HUD_H = 40;             //высота панели счёта
constexpr int WIN_W = CELL * COLS;    //ширина окна
constexpr int WIN_H = HUD_H + CELL * ROWS; //высота окна

constexpr int MAX_LEN = COLS * ROWS; //максимальная длина змейки (всё поле)
constexpr int BOMB_COUNT = 3;        //количество бомб
constexpr int BOMB_MOVE_EVERY = 3;   //раз в сколько тиков бомбы движутся

enum class GameMode {                  //режимы игры
    Easy,
    Classic,
    Hard
};

enum class CellContent {               //варианты яблок
    Empty,
    Apple,
    Rainbow
};

struct Point {                   //тут хранятся координаты
    int x = 0;
    int y = 0;
};

#endif
