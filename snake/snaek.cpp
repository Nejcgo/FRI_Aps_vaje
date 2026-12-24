#include "termios.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <map>
#include <ostream>
#include <string>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace std;
using namespace chrono;
typedef pair<char, char> Icon;

class Thing;
class OverflowStack;
class Snake;
class Apple;

void extendSnake();
void kill();

termios tio, old;

vector<Thing*> canvas;
vector<pair<int, int>> cleanup;
int w, h;
Snake* snakeHead;

map<char, int>
    keys({{'a', 0},
          {'s', 1},
          {'d', 2},
          {'w', 3}});

enum Dir {
    left,
    down,
    right,
    up
};

void dontFuckUpMyTerminal(int i, void* a) {
    tcsetattr(0, 0, &old);
    printf("\033[?25h");
}

void draw_char(int x, int y, char c) {
    x++, y++;
    printf("\033[%d;%dH%c", y, x, c);
}

void clean_canvas() {
    for (auto p : cleanup) {
        draw_char(p.first, p.second, ' ');
    }

    cleanup.clear();
}

class OverflowStack {
    public:
    vector<int> stack;
    int last;
    int size;

    OverflowStack(int n) {
        stack.resize(n);
        last = -1;
        size = n;
    }

    void put(int n) {
        if (last != size - 1) {
            stack[last + 1] = n;
            last++;
        } else {
            stack[last] = n;
        }
    }

    int pop() {
        if (last == -1) {
            return -1;
        }
        int t = stack[0];
        for (int i = 0; i < size - 1; i++) {
            stack[i] = stack[i + 1];
        }
        last--;
        return t;
    }
};

OverflowStack inputBuffer(3);

class Thing {
    public:
    char icon;
    pair<int, int> pos;
    Dir dir;

    virtual void act() {}

    void draw_self() {
        draw_char(pos.first, pos.second, icon);
        cleanup.push_back(pos);
    }
};

class Snake : public Thing {
    public:
    Snake* next;

    Snake(pair<int, int> pos, Dir dir, Snake* next) {
        this->pos = pos;
        this->dir = dir;
        this->icon = next ? 'O' : '8';
        this->next = next;
    }

    void act() override {
        if (dir == Dir::left || dir == Dir::right) {
            pos.first = clamp(pos.first + 2 * (dir == Dir::right) - 1, 0, w - 1);
        } else {
            pos.second = clamp(pos.second + 2 * (dir == Dir::down) - 1, 0, h - 1);
        }

        if (next) {
            dir = next->dir;
        } else {
            int popped = inputBuffer.pop();
            if (popped != -1 && abs(dir - popped) != 2) {
                dir = (Dir)popped;
            }

            for (Thing* obj : canvas) {
                if (obj == this)
                    break;
                if (obj->pos == pos) {
                    kill();
                }
            }
        }
    }
};

class Apple : public Thing {
    public:
    bool exists;

    Apple() {
        exists = false;
        icon = '4';
    }

    void act() override {
        if (exists) {
            if (pos == snakeHead->pos) {
                extendSnake();
                exists = false;
            }
        } else {
            int xx = rand() / (RAND_MAX / w);
            int yy = rand() / (RAND_MAX / h);

            pos = {xx, yy};

            exists = true;
        }
    }
};

void kill() {
    exit(0);
}

void extendSnake() {
    pair<int, int> pos = canvas[0]->pos;
    Dir d = canvas[0]->dir;
    if (d == Dir::right)
        pos.first--;
    else if (d == Dir::left)
        pos.first++;
    else if (d == Dir::down)
        pos.second--;
    else if (d == Dir::up)
        pos.second++;
    canvas.insert(canvas.begin(), new Snake(pos, canvas[0]->dir, (Snake*)canvas[0]));
}

int main() {
    milliseconds frameTime = 50ms;

    printf("How big of a screen are we talking?\nwidth : ");
    cin >> w;
    printf("height : ");
    cin >> h;

    tcgetattr(0, &old);
    tio = old;
    tio.c_lflag &= ~(ICANON | ECHO);
    tio.c_cc[VMIN] = 0;
    tio.c_cc[VTIME] = 0;
    tcsetattr(0, 0, &tio);

    on_exit(*dontFuckUpMyTerminal, 0);

    printf("\033[?25l");

    canvas.push_back(new Snake({w / 2, h / 2}, Dir::right, NULL));
    snakeHead = (Snake*)canvas[0];

    extendSnake();
    extendSnake();

    canvas.push_back(new Apple);
    canvas.push_back(new Apple);

    for (int i = 0; i < w; i++) {
        for (int j = 0; j < h; j++) {
            cleanup.push_back({i, j});
        }
    }

    // main loop
    for (;; this_thread::sleep_for(frameTime)) {
        // What this guy press
        for (char c; read(0, &c, 1);) {
            if (keys.count(c))
                inputBuffer.put(keys[c]);
        }

        // step event
        for (Thing* obj : canvas) {
            obj->act();
        }

        // draw event
        clean_canvas();
        for (Thing* obj : canvas) {
            obj->draw_self();
        }
        fflush(stdout);
    }

    return 0;
}
