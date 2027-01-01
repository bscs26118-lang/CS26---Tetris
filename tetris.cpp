// Roll number: BSCS26118
#include "picture.h"
#include "helper.h"
#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

const int ROWS = 20, COLS = 10, CELL = 30;

// Each piece is 4 blocks (x, y) inside a small square box
const int SHAPES[7][4][2] = {
    {{0,1},{1,1},{2,1},{3,1}},   // I
    {{0,0},{1,0},{0,1},{1,1}},   // O
    {{1,0},{0,1},{1,1},{2,1}},   // T
    {{1,0},{2,0},{0,1},{1,1}},   // S
    {{0,0},{1,0},{1,1},{2,1}},   // Z
    {{0,0},{0,1},{1,1},{2,1}},   // J
    {{2,0},{0,1},{1,1},{2,1}}    // L
};
const int BOX[7] = { 4, 2, 3, 3, 3, 3, 3 };   // box size of each piece
const int COLOURS[7][3] = {
    {0,220,220}, {230,220,0}, {170,0,220}, {0,200,0},
    {220,30,30}, {30,80,230}, {240,140,0}
};

struct Piece {
    int type;
    int blocks[4][2];
    int x, y;            // position of the box on the board
};

Picture img;
int board[ROWS][COLS];   // 0 = empty, otherwise piece type + 1
Piece current;
int nextType, score, lines;
bool gameOver;
int bestScore = 0;       // best score since the program started
int startLevel = 0;      // 0 = easy, 1 = medium, 2 = hard

Piece makePiece(int type) {
    Piece p;
    p.type = type;
    {
        int i = 0;
        while (i < 4) {
            p.blocks[i][0] = SHAPES[type][i][0];
            p.blocks[i][1] = SHAPES[type][i][1];
            i++;
        }
    }
    p.x = (COLS - BOX[type]) / 2;
    p.y = 0;
    return p;
}

// True if the piece is inside the board and not overlapping anything
bool fits(const Piece& p) {
    {
        int i = 0;
        while (i < 4) {
            int x = p.x + p.blocks[i][0];
            int y = p.y + p.blocks[i][1];
            if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return false;
            if (board[y][x] != 0) return false;
            i++;
        }
    }
    return true;
}

bool tryMove(int dx, int dy) {
    Piece moved = current;
    moved.x += dx;
    moved.y += dy;
    if (!fits(moved)) return false;
    current = moved;
    return true;
}

// Rotate clockwise; if blocked by a wall or block, try shifting sideways
void rotatePiece() {
    Piece turned = current;
    {
        int i = 0;
        while (i < 4) {
            turned.blocks[i][0] = BOX[current.type] - 1 - current.blocks[i][1];
            turned.blocks[i][1] = current.blocks[i][0];
            i++;
        }
    }
    const int shifts[5] = { 0, -1, 1, -2, 2 };
    {
        int i = 0;
        while (i < 5) {
            turned.x = current.x + shifts[i];
            if (fits(turned)) {
                current = turned;
                return;
            }
            i++;
        }
    }
}

void spawnPiece() {
    current = makePiece(nextType);
    nextType = rand() % 7;
    if (!fits(current)) {
        gameOver = true;
        if (score > bestScore) bestScore = score;
        cout << "Game over! Score: " << score << "  (Enter to restart)\n";
    }
}

void newGame() {
    {
        int y = 0;
        while (y < ROWS) {
            {
                int x = 0;
                while (x < COLS) {
                    board[y][x] = 0;
                    x++;
                }
            }
            y++;
        }
    }
    score = 0;
    lines = 0;
    gameOver = false;
    nextType = rand() % 7;
    spawnPiece();
}

// Remove full rows and move everything above them down
void clearLines() {
    int cleared = 0;
    int y = ROWS - 1;
    while (y >= 0) {
        bool full = true;
        {
            int x = 0;
            while (x < COLS) {
                if (board[y][x] == 0) full = false;
                x++;
            }
        }

        if (!full) {
            y--;
            continue;
        }
        {
            int row = y;
            while (row > 0) {
                {
                    int x = 0;
                    while (x < COLS) {
                        board[row][x] = board[row - 1][x];
                        x++;
                    }
                }
                row--;
            }
        }
        {
            int x = 0;
            while (x < COLS) {
                board[0][x] = 0;
                x++;
            }
        }
        cleared++;       // check the same y again
    }
    const int points[5] = { 0, 100, 300, 500, 800 };
    score += points[cleared] * (lines / 10 + 1);
    lines += cleared;
}

// Piece has landed: copy it into the board
void lockPiece() {
    {
        int i = 0;
        while (i < 4) {
            board[current.y + current.blocks[i][1]][current.x + current.blocks[i][0]] = current.type + 1;
            i++;
        }
    }
    clearLines();
    spawnPiece();
}

void fillRect(int left, int top, int w, int h, int r, int g, int b) {
    int y = top;
    while (y < top + h) {
        int x = left;
        while (x < left + w) {
            img.pic[y][x][0] = r;
            img.pic[y][x][1] = g;
            img.pic[y][x][2] = b;
            x++;
        }
        y++;
    }
}

void drawBlock(int px, int py, int type) {
    fillRect(px + 1, py + 1, CELL - 2, CELL - 2,
        COLOURS[type][0], COLOURS[type][1], COLOURS[type][2]);
}

// Draws a number using a tiny 3x5 pixel font
void drawNumber(int n, int left, int top) {
    const char* font[10] = {
        "111101101101111", "010110010010111", "111001111100111", "111001111001111",
        "101101111001001", "111100111001111", "111100111101111", "111001001001001",
        "111101111101111", "111101111001111"
    };
    char digits[12];
    int count = 1;
    digits[0] = n % 10;
    while (n >= 10) {
        n /= 10;
        digits[count] = n % 10;
        count++;
    }

    {
        int d = count - 1;
        while (d >= 0) {
            {
                int i = 0;
                while (i < 15) {
                    if (font[(int)digits[d]][i] == '1')
                        fillRect(left + (i % 3) * 6, top + (i / 3) * 6, 6, 6, 255, 255, 255);
                    i++;
                }
            }
            left += 24;
            d--;
        }
    }
}

// Draws a word. Only the characters the game needs are defined
void drawText(const char* word, int left, int top) {
    const char* letters = "ABCDEGHILMNOPQRSTUVY123";
    const char* shapes[23] = {
        "010101111101101", "110101110101110", "111100100100111", "110101101101110",
        "111100111100111", "111100101101111", "101101111101101", "111010010010111",
        "100100100100111", "101111111101101", "110101101101101", "111101101101111",
        "111101111100100", "111101101111001", "110101110101101", "111100111001111",
        "111010010010010", "101101101101111", "101101101101010", "101101010010010",
        "010110010010111", "111001111100111", "111001111001111"
    };
    int w = 0;
    while (word[w] != '\0') {
        int k = 0;
        while (k < 23) {
            if (letters[k] == word[w]) {
                int i = 0;
                while (i < 15) {
                    if (shapes[k][i] == '1')
                        fillRect(left + (i % 3) * 4, top + (i / 3) * 4, 4, 4, 255, 255, 255);
                    i++;
                }
            }
            k++;
        }
        left += 16;
        w++;
    }
}

void drawGameOver() {
    fillRect(0, 100, COLS * CELL, 400, 20, 20, 20);
    drawText("GAME OVER", 80, 130);
    drawText("BEST", 80, 180);
    drawNumber(bestScore, 160, 175);
    drawText("ENTER PLAY AGAIN", 22, 250);
    drawText("Q QUIT", 102, 290);
    drawText("1 EASY", 86, 360);
    drawText("2 MEDIUM", 86, 400);
    drawText("3 HARD", 86, 440);
    fillRect(66, 363 + startLevel * 40, 12, 12, 230, 220, 0);   // current speed
}

void drawGame() {
    fillRect(0, 0, img.W, img.H, 40, 40, 50);                       // side panel
    fillRect(0, 0, COLS * CELL, ROWS * CELL, gameOver ? 90 : 0, 0, 0);   // board

    {
        int y = 0;
        while (y < ROWS) {
            {
                int x = 0;
                while (x < COLS) {
                    if (board[y][x] != 0) drawBlock(x * CELL, y * CELL, board[y][x] - 1);
                    x++;
                }
            }
            y++;
        }
    }

    if (!gameOver) {
        int i = 0;
        while (i < 4) {
            drawBlock((current.x + current.blocks[i][0]) * CELL,
                (current.y + current.blocks[i][1]) * CELL, current.type);
            i++;
        }
    }

    // Next piece, then score (yellow bar) and lines (green bar)
    {
        int i = 0;
        while (i < 4) {
            drawBlock(330 + SHAPES[nextType][i][0] * CELL, 30 + SHAPES[nextType][i][1] * CELL, nextType);
            i++;
        }
    }
    drawText("SCORE", 320, 135);
    fillRect(320, 160, 140, 5, 230, 220, 0);
    drawNumber(score, 320, 175);
    drawText("LINES", 320, 235);
    fillRect(320, 260, 140, 5, 0, 200, 0);
    drawNumber(lines, 320, 275);

    if (gameOver) drawGameOver();
}

int main() {
    srand(time(0));
    img.W = 480;
    img.H = 600;
    newGame();
    drawGame();

    cout << "Left/Right: move  Up: rotate  Down: soft drop\n";
    cout << "P: pause  Enter: restart after game over  Q: quit\n";

    bool paused = false;
    double lastFall = 0;

    while (display(img, 60)) {
        if (is_key_pressed('Q')) close_display();
        if (is_key_pressed('P')) paused = !paused;

        if (gameOver) {
            if (is_key_pressed(257)) newGame();          // Enter: same speed
            if (is_key_pressed('1')) { startLevel = 0; newGame(); }
            if (is_key_pressed('2')) { startLevel = 1; newGame(); }
            if (is_key_pressed('3')) { startLevel = 2; newGame(); }
        }
        else if (!paused) {
            if (is_key_pressed(263)) tryMove(-1, 0);     // Left
            if (is_key_pressed(262)) tryMove(1, 0);      // Right
            if (is_key_pressed(265)) rotatePiece();      // Up

            // Falls faster every 10 lines
            double delay = 0.8 - 0.2 * startLevel - 0.07 * (lines / 10);
            if (delay < 0.1) delay = 0.1;
            if (is_key_down(264)) delay = 0.05;          // Down

            if (get_time() - lastFall >= delay) {
                if (!tryMove(0, 1)) lockPiece();
                lastFall = get_time();
            }
        }
        drawGame();
    }
    return 0;
}


/*
Build and run on Windows (in the w64devkit terminal that comes with the raylib installer):
g++ tetris.cpp helper.cpp -o tetris_app.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
./tetris_app.exe

Build and run on macOS:
g++ -std=c++17 tetris.cpp helper.cpp -o tetris_app -I$(brew --prefix)/include -L$(brew --prefix)/lib -lraylib
./tetris_app

Build and run on Linux:
g++ -std=c++17 -O2 tetris.cpp helper.cpp -o tetris_app -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./tetris_app
*/