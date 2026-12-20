#include "GameLogic.h"

#include <iostream>

// Сколько всего проверок и сколько провалилось.
static int checks_total = 0;
static int checks_failed = 0;

// Простая проверка: если условие ложно, печатаем его имя.
static void check(bool ok, const char* name)
{
    ++checks_total;
    if (!ok) {
        ++checks_failed;
        std::cout << "  FAILED: " << name << '\n';
    }
}

// Тестовый класс. Он объявлен как friend в GameLogic,
// поэтому может читать приватные поля и вызывать приватные методы.
struct LogicTests {
    // Приводит игру к заранее известному состоянию.
    static void prepare(GameLogic& g)
    {
        g.snake_len = 3;
        g.snake[0] = {15, 15};
        g.snake[1] = {14, 15};
        g.snake[2] = {13, 15};
        for (int i = 3; i < MAX_LEN; ++i)
            g.snake[i] = {-1, -1};

        g.dx = 1;
        g.dy = 0;
        g.pending_dx = 1;
        g.pending_dy = 0;

        g.score = 0;
        g.highscore = 0;
        g.new_record = false;
        g.game_over = false;
        g.paused = false;          // конструктор оставляет паузу, тут снимаем

        g.apple_x = -1;            // яблока нет, чтобы оно не мешало шагу
        g.apple_y = -1;
        g.apple_type = CellContent::Apple;
        g.palette_index = 0;

        for (std::size_t i = 0; i < g.bombs.size(); ++i)
            g.bombs[i] = {-1, -1};
        g.bomb_move_counter = 0;

        for (int y = 0; y < ROWS; ++y)
            for (int x = 0; x < COLS; ++x)
                g.walls[y][x] = false;
    }

    static void test_reset()
    {
        GameLogic g(GameMode::Classic);

        check(g.snake_len == 3, "reset: snake length 3");
        check(g.snake[0].x == 15 && g.snake[0].y == 15, "reset: head at (15,15)");
        check(g.snake[1].x == 14 && g.snake[1].y == 15, "reset: second segment at (14,15)");
        check(g.snake[2].x == 13 && g.snake[2].y == 15, "reset: third segment at (13,15)");
        check(g.dx == 1 && g.dy == 0, "reset: direction right");
        check(g.pending_dx == 1 && g.pending_dy == 0, "reset: pending direction right");
        check(g.score == 0, "reset: score 0");
        check(!g.game_over, "reset: game not over");
        check(g.paused, "reset: paused before menu start");
        check(g.apple_x >= 0 && g.apple_y >= 0, "reset: apple spawned");
        check(!g.is_wall(5, 5), "reset: no walls in Classic");
        check(g.bombs.empty() || g.bombs[0].x == -1, "reset: no bombs in Classic");
        check(g.mode_name() != nullptr, "reset: mode name available");
    }

    static void test_direction()
    {
        GameLogic g(GameMode::Classic);
        prepare(g);

        g.set_direction(-1, 0);
        check(g.pending_dx == 1 && g.pending_dy == 0, "turn: reverse is forbidden");

        g.set_direction(0, 1);
        check(g.pending_dx == 0 && g.pending_dy == 1, "turn: turn down accepted");

        g.set_direction(-1, 0);
        check(g.pending_dx == 0 && g.pending_dy == 1, "turn: only one turn per tick");

        prepare(g);
        g.dx = 0;
        g.dy = -1;
        g.pending_dx = 0;
        g.pending_dy = -1;
        g.set_direction(0, 1);
        check(g.pending_dy == -1, "turn: reverse from up to down forbidden");

        prepare(g);
        g.pause();
        g.set_direction(0, 1);
        check(g.pending_dy == 0, "turn: ignored while paused");

        prepare(g);
        g.game_over = true;
        g.set_direction(0, 1);
        check(g.pending_dy == 0, "turn: ignored after game over");
    }

    static void test_tick_move()
    {
        GameLogic g(GameMode::Classic);
        prepare(g);

        g.tick();

        check(g.snake[0].x == 16 && g.snake[0].y == 15, "tick: head moved right");
        check(g.snake[1].x == 15 && g.snake[1].y == 15, "tick: body shifted");
        check(g.snake_len == 3, "tick: length unchanged");
        check(g.score == 0, "tick: score unchanged");
        check(!g.game_over, "tick: game continues");
    }

    static void test_apple()
    {
        {
            GameLogic g(GameMode::Classic);
            prepare(g);
            g.apple_x = 16;
            g.apple_y = 15;
            g.apple_type = CellContent::Apple;

            g.tick();

            check(g.snake_len == 4, "apple: length +1");
            check(g.score == 1, "apple: score +1");
            check(g.snake[3].x == 13 && g.snake[3].y == 15, "apple: old tail kept");
            check(g.highscore == 1 && g.new_record, "apple: highscore updated");
        }
        {
            GameLogic g(GameMode::Classic);
            prepare(g);
            g.apple_x = 16;
            g.apple_y = 15;
            g.apple_type = CellContent::Rainbow;
            int old_palette = g.palette_index;

            g.tick();

            check(g.snake_len == 3, "rainbow: length unchanged");
            check(g.score == 1, "rainbow: score +1");
            check(g.palette_index == old_palette + 1, "rainbow: palette changed");
        }
        {
            GameLogic g(GameMode::Classic);
            prepare(g);
            g.spawn_apple();

            check(g.apple_x >= 0 && g.apple_x < COLS && g.apple_y >= 0 && g.apple_y < ROWS,
                  "spawn: apple inside field");
            check(g.path_exists(g.snake[0].x, g.snake[0].y, g.apple_x, g.apple_y),
                  "spawn: path to apple exists");
        }
    }

    static void test_easy_wrap()
    {
        GameLogic g(GameMode::Easy);
        prepare(g);

        g.snake[0] = {0, 5};
        g.snake[1] = {1, 5};
        g.snake[2] = {2, 5};
        g.dx = -1;
        g.dy = 0;
        g.pending_dx = -1;
        g.pending_dy = 0;

        g.tick();

        check(g.snake[0].x == COLS - 1 && g.snake[0].y == 5, "Easy: left edge wraps right");
        check(!g.game_over, "Easy: edge does not end game");
    }

    static void test_edges_and_walls()
    {
        {
            GameLogic g(GameMode::Classic);
            prepare(g);

            g.snake[0] = {0, 5};
            g.snake[1] = {1, 5};
            g.snake[2] = {2, 5};
            g.dx = -1;
            g.dy = 0;
            g.pending_dx = -1;
            g.pending_dy = 0;

            g.tick();

            check(g.game_over, "Classic: left edge ends game");
            check(g.snake[0].x == 0, "Classic: head stays at edge");
        }
        {
            GameLogic g(GameMode::Hard);

            check(g.is_wall(5, 5), "Hard: wall at (5,5) created");
            check(!g.is_wall(15, 15), "Hard: center is free");
            check(!g.is_wall(-1, 0), "wall: cell outside field is not a wall");

            prepare(g);
            g.walls[15][16] = true;   // прямо перед головой

            g.tick();

            check(g.game_over, "Hard: wall collision ends game");
        }
    }

    static void test_self_bite()
    {
        GameLogic g(GameMode::Classic);
        prepare(g);

        g.snake[0] = {15, 15};
        g.snake[1] = {15, 16};
        g.snake[2] = {14, 16};
        g.dx = 0;
        g.dy = 1;
        g.pending_dx = 0;
        g.pending_dy = 1;

        g.tick();

        check(g.game_over, "snake: self bite ends game");
    }

    static void test_cell_busy()
    {
        GameLogic g(GameMode::Classic);
        prepare(g);

        check(!g.cell_busy(0, 0), "cell (0,0) is free");
        check(g.cell_busy(15, 15), "cell with head is busy");
        check(g.cell_busy(14, 15), "cell with body is busy");

        g.apple_x = 5;
        g.apple_y = 5;
        check(g.cell_busy(5, 5), "cell with apple is busy");

        if (!g.bombs.empty()) {
            g.bombs[0] = {6, 6};
            check(g.cell_busy(6, 6), "cell with bomb is busy");
            check(!g.cell_busy(6, 6, 0), "ignore_bomb_idx: bomb ignored");
        }

        g.walls[7][7] = true;
        check(g.cell_busy(7, 7), "cell with wall is busy");
    }

    static void test_path_exists()
    {
        GameLogic g(GameMode::Classic);
        prepare(g);

        check(g.path_exists(15, 15, 15, 15), "path: cell reachable from itself");
        check(g.path_exists(0, 0, COLS - 1, ROWS - 1), "path: path exists on empty field");

        for (int y = 0; y < ROWS; ++y)
            g.walls[y][10] = true;   // сплошная стена через всё поле

        check(!g.path_exists(0, 0, COLS - 1, ROWS - 1), "path: wall blocks path");
        check(g.path_exists(0, 0, 9, 9), "path: path exists on same side of wall");
    }

    static void test_bomb()
    {
        GameLogic g(GameMode::Hard);
        prepare(g);
        if (g.bombs.empty())
            return;

        g.snake_len = 6;
        g.snake[3] = {12, 15};
        g.snake[4] = {11, 15};
        g.snake[5] = {10, 15};
        g.bombs[0] = {16, 15};

        g.tick();

        check(g.snake_len == 3, "bomb: length decreased by 3");
        check(g.score == 0, "bomb: score not below zero");
        check(!g.game_over, "bomb: game continues");
        check(g.bombs[0].x != 16 || g.bombs[0].y != 15, "bomb: moved to another cell");

        prepare(g);
        g.bombs[0] = {5, 5};
        g.bomb_move_counter = BOMB_MOVE_EVERY - 1;

        g.tick();

        check(g.bomb_move_counter == 0, "bomb: move counter reset");
    }

    static void test_mode()
    {
        GameLogic g(GameMode::Classic);
        check(g.tick_seconds == 0.15, "Classic: speed 0.15");

        g.set_mode(GameMode::Hard);
        check(g.snake_len == 3 && g.score == 0, "set_mode: game restarted");
        check(g.tick_seconds == 0.11, "Hard: speed 0.11");
        check(g.is_wall(5, 5), "Hard: walls appeared");

        g.set_mode(GameMode::Easy);
        check(g.tick_seconds == 0.15, "Easy: speed 0.15");
        check(!g.is_wall(5, 5), "Easy: no walls");
    }

    static void run()
    {
        std::cout << "GameLogic tests\n";

        test_reset();
        test_direction();
        test_tick_move();
        test_apple();
        test_easy_wrap();
        test_edges_and_walls();
        test_self_bite();
        test_cell_busy();
        test_path_exists();
        test_bomb();
        test_mode();

        std::cout << "Checks: " << checks_total << ", failed: " << checks_failed << '\n';
    }
};

int main()
{
    LogicTests::run();
    if (checks_failed != 0)
        return 1;
    return 0;
}
