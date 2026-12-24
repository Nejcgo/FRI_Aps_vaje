#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <thread>
#include <mutex>
#include <queue>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <random>
#include <unistd.h>
#include <signal.h>
#include <sys/wait.h>
#include <SDL2/SDL.h>
#include "font8x8.h"

// -------------------------------------------------------------
// Data Structures & Globals
// -------------------------------------------------------------

struct Reel {
    std::string url;
    std::string user;
    std::string code;
    std::string caption;
};

struct ReelSlot {
    int id = 0;
    pid_t pid = -1;
    Reel currentReel;
    int x = 0, y = 0, w = 0, h = 0;
    int watchedCount = 0;
};

std::mutex g_queueLock;
std::queue<Reel> g_reels;
std::atomic<bool> g_running(true);
std::vector<ReelSlot> g_slots;
std::atomic<pid_t> g_fetcherPid{-1};

void killSlot(int idx) {
    if (idx >= 0 && idx < (int)g_slots.size()) {
        if (g_slots[idx].pid > 0) {
            kill(g_slots[idx].pid, SIGKILL);
            waitpid(g_slots[idx].pid, nullptr, 0);
            g_slots[idx].pid = -1;
        }
    }
}

void killAllSlots() {
    for (size_t i = 0; i < g_slots.size(); ++i) {
        killSlot(i);
    }
}

void killFetcher() {
    pid_t pid = g_fetcherPid.exchange(-1);
    if (pid > 0) {
        kill(pid, SIGKILL);
        waitpid(pid, nullptr, 0);
    }
}

void sigHandler(int) {
    g_running = false;
    killAllSlots();
    killFetcher();
    _exit(0);
}

// -------------------------------------------------------------
// Background Reel Fetcher Thread
// -------------------------------------------------------------

bool parseReelJsonLine(const std::string& line, Reel& out) {
    size_t i = 0;
    const size_t n = line.size();
    auto skipWs = [&]() {
        while (i < n && (line[i] == ' ' || line[i] == '\t' || line[i] == '\r' || line[i] == '\n')) {
            ++i;
        }
    };
    auto readString = [&](std::string& dst) -> bool {
        if (i >= n || line[i] != '"') return false;
        ++i;
        dst.clear();
        while (i < n) {
            char c = line[i++];
            if (c == '"') {
                return true;
            }
            if (c == '\\') {
                if (i >= n) return false;
                char esc = line[i++];
                switch (esc) {
                    case '"': dst.push_back('"'); break;
                    case '\\': dst.push_back('\\'); break;
                    case '/': dst.push_back('/'); break;
                    case 'n':
                    case 'r':
                    case 't':
                    case 'b':
                    case 'f':
                        dst.push_back(' ');
                        break;
                    case 'u':
                        dst.append("\\u");
                        for (int k = 0; k < 4 && i < n; ++k) {
                            dst.push_back(line[i++]);
                        }
                        break;
                    default:
                        dst.push_back(esc);
                        break;
                }
            } else {
                dst.push_back(c);
            }
        }
        return false;
    };

    skipWs();
    if (i >= n || line[i] != '{') return false;
    ++i;

    while (i < n) {
        skipWs();
        if (i >= n) break;
        if (line[i] == '}') {
            ++i;
            break;
        }
        if (line[i] == ',') {
            ++i;
            continue;
        }

        std::string key;
        if (!readString(key)) return false;
        skipWs();
        if (i >= n || line[i] != ':') return false;
        ++i;
        skipWs();
        if (i >= n) return false;

        if (line[i] == '"') {
            std::string val;
            if (!readString(val)) return false;
            if (key == "url") out.url = std::move(val);
            else if (key == "user") out.user = std::move(val);
            else if (key == "code") out.code = std::move(val);
            else if (key == "caption") out.caption = std::move(val);
        } else if (line[i] == '{' || line[i] == '[') {
            int depth = 0;
            std::string scratch;
            while (i < n) {
                if (line[i] == '"') {
                    if (!readString(scratch)) return false;
                    continue;
                }
                if (line[i] == '{' || line[i] == '[') ++depth;
                else if (line[i] == '}' || line[i] == ']') {
                    --depth;
                    if (depth == 0) {
                        ++i;
                        break;
                    }
                }
                ++i;
            }
        } else {
            while (i < n && line[i] != ',' && line[i] != '}') {
                ++i;
            }
        }
    }
    return !out.url.empty();
}

void backgroundFetcher(int maxBuffer) {
    int pfd[2];
    if (pipe(pfd) != 0) return;

    pid_t pid = fork();
    if (pid == 0) {
        close(pfd[0]);
        dup2(pfd[1], STDOUT_FILENO);
        close(pfd[1]);
        execlp("python3", "python3", "fetch_reels.py", (char*)nullptr);
        _exit(1);
    }

    g_fetcherPid.store(pid);
    close(pfd[1]);

    FILE* stream = fdopen(pfd[0], "r");
    if (!stream) {
        close(pfd[0]);
        return;
    }

    char* rawLine = nullptr;
    size_t cap = 0;
    while (g_running) {
        while (g_running) {
            {
                std::lock_guard<std::mutex> lock(g_queueLock);
                if (g_reels.size() < static_cast<size_t>(maxBuffer)) {
                    break;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (!g_running) break;

        ssize_t len = getline(&rawLine, &cap, stream);
        if (len < 0) break;

        std::string line(rawLine, static_cast<size_t>(len));
        Reel r;
        if (parseReelJsonLine(line, r)) {
            std::lock_guard<std::mutex> lock(g_queueLock);
            g_reels.push(std::move(r));
        }
    }
    free(rawLine);
    fclose(stream);
}

void spawnSlot(int idx, const Reel& reel, int totalSlots) {
    killSlot(idx);

    pid_t pid = fork();
    if (pid == 0) {
        // Child process
        std::string title = "[" + std::to_string(idx + 1) + "] @" + reel.user;
        int vol = (totalSlots > 1) ? std::max(12, 100 / (totalSlots + 1)) : 100;
        execlp("ffplay", "ffplay",
               "-x", std::to_string(g_slots[idx].w).c_str(),
               "-y", std::to_string(g_slots[idx].h).c_str(),
               "-left", std::to_string(g_slots[idx].x).c_str(),
               "-top", std::to_string(g_slots[idx].y).c_str(),
               "-volume", std::to_string(vol).c_str(),
               "-window_title", title.c_str(),
               "-autoexit",
               "-loglevel", "error",
               reel.url.c_str(),
               (char*)nullptr);
        _exit(1);
    } else if (pid > 0) {
        g_slots[idx].pid = pid;
    }
}

// -------------------------------------------------------------
// Crisp Bitmap Font Rendering (SDL2)
// -------------------------------------------------------------

void drawChar(SDL_Renderer* renderer, char c, int x, int y, int scale, SDL_Color color) {
    if (c < 32 || c > 126) c = '?';
    const uint8_t* glyph = FONT8x8[c - 32];
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);

    for (int row = 0; row < 8; ++row) {
        uint8_t bits = glyph[row];
        for (int col = 0; col < 8; ++col) {
            if (bits & (1 << col)) {
                SDL_Rect r{x + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(renderer, &r);
            }
        }
    }
}

void drawText(SDL_Renderer* renderer, const std::string& text, int x, int y, int scale, SDL_Color color) {
    int curX = x;
    for (char c : text) {
        drawChar(renderer, c, curX, y, scale, color);
        curX += 8 * scale;
    }
}

// HSV to RGB helper
SDL_Color hsvToRgb(float h, float s, float v) {
    float c = v * s;
    float x = c * (1 - std::fabs(std::fmod(h / 60.0f, 2) - 1));
    float m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60)       { r = c; g = x; b = 0; }
    else if (h < 120) { r = x; g = c; b = 0; }
    else if (h < 180) { r = 0; g = c; b = x; }
    else if (h < 240) { r = 0; g = x; b = c; }
    else if (h < 300) { r = x; g = 0; b = c; }
    else              { r = c; g = 0; b = x; }
    return SDL_Color{
        (Uint8)((r + m) * 255),
        (Uint8)((g + m) * 255),
        (Uint8)((b + m) * 255),
        255
    };
}

// -------------------------------------------------------------
// Interactive Sorting Algorithms Engine
// -------------------------------------------------------------

enum AlgoType {
    ALGO_ZLIVANJE = 0, // APS1 k-way natural run merge sort
    ALGO_QUICKSORT,
    ALGO_HEAP,
    ALGO_COCKTAIL,
    ALGO_COUNT
};

const char* ALGO_NAMES[] = {
    "ZLIVANJE (k-Way Merge)",
    "QUICKSORT (Lomuto)",
    "HEAP SORT",
    "COCKTAIL SHAKER"
};

class Sorter {
public:
    int n;
    std::vector<int> arr;
    AlgoType type;
    int k_param = 3;
    long comparisons = 0;
    int active1 = -1;
    int active2 = -1;
    bool is_sorted = false;
    int celebration_sweep = -1;

    // Zlivanje specific state
    std::vector<std::pair<int, int>> runs; // [start, end]
    int cur_group_idx = 0;
    std::vector<int> group_ptrs;
    std::vector<int> temp_merged;
    int merge_target_start = 0;
    int merge_target_end = 0;
    bool zlivanje_in_merge = false;

    // Quicksort state
    struct QFrame { int low, high, i, j, pivot, state; };
    std::vector<QFrame> q_stack;

    // Heap sort state
    int heap_size = 0;
    int heap_curr = 0;
    int heap_state = 0;

    // Cocktail state
    int c_start = 0, c_end = 0, c_curr = 0, c_dir = 1;

    Sorter(int size, AlgoType t) : n(size), type(t) {
        reset();
    }

    void reset() {
        arr.resize(n);
        for (int i = 0; i < n; ++i) arr[i] = i + 1;
        std::mt19937 g(1337 + rand());
        std::shuffle(arr.begin(), arr.end(), g);
        comparisons = 0;
        active1 = active2 = -1;
        is_sorted = false;
        celebration_sweep = -1;
        initCurrentAlgo();
    }

    void initCurrentAlgo() {
        if (type == ALGO_ZLIVANJE) {
            findNaturalRuns();
            cur_group_idx = 0;
            zlivanje_in_merge = false;
        } else if (type == ALGO_QUICKSORT) {
            q_stack.clear();
            q_stack.push_back({0, n - 1, 0, 0, 0, 0});
        } else if (type == ALGO_HEAP) {
            heap_size = n;
            heap_curr = n / 2 - 1;
            heap_state = 0;
        } else if (type == ALGO_COCKTAIL) {
            c_start = 0;
            c_end = n - 1;
            c_curr = 0;
            c_dir = 1;
        }
    }

    void findNaturalRuns() {
        runs.clear();
        int s = 0;
        for (int i = 0; i < n; ++i) {
            if (i == n - 1 || arr[i] > arr[i + 1]) {
                runs.push_back({s, i});
                s = i + 1;
            }
        }
    }

    void step() {
        if (is_sorted) {
            if (celebration_sweep < n) {
                celebration_sweep++;
                active1 = celebration_sweep;
            } else {
                active1 = active2 = -1;
            }
            return;
        }

        switch (type) {
            case ALGO_ZLIVANJE: stepZlivanje(); break;
            case ALGO_QUICKSORT: stepQuicksort(); break;
            case ALGO_HEAP: stepHeap(); break;
            case ALGO_COCKTAIL: stepCocktail(); break;
            default: break;
        }
    }

    void stepZlivanje() {
        if (runs.size() <= 1) {
            is_sorted = true;
            celebration_sweep = 0;
            return;
        }

        if (!zlivanje_in_merge) {
            if (cur_group_idx >= (int)runs.size()) {
                findNaturalRuns();
                cur_group_idx = 0;
                if (runs.size() <= 1) {
                    is_sorted = true;
                    celebration_sweep = 0;
                }
                return;
            }

            int group_end_run = std::min(cur_group_idx + k_param, (int)runs.size());
            group_ptrs.clear();
            for (int r = cur_group_idx; r < group_end_run; ++r) {
                group_ptrs.push_back(runs[r].first);
            }
            merge_target_start = runs[cur_group_idx].first;
            merge_target_end = runs[group_end_run - 1].second;
            temp_merged.clear();
            zlivanje_in_merge = true;
        }

        int smallest_val = 1e9;
        int best_r = -1;

        for (int r = 0; r < (int)group_ptrs.size(); ++r) {
            int run_idx = cur_group_idx + r;
            if (group_ptrs[r] <= runs[run_idx].second) {
                comparisons++;
                active2 = group_ptrs[r];
                if (arr[group_ptrs[r]] < smallest_val) {
                    smallest_val = arr[group_ptrs[r]];
                    best_r = r;
                }
            }
        }

        if (best_r != -1) {
            active1 = group_ptrs[best_r];
            temp_merged.push_back(smallest_val);
            group_ptrs[best_r]++;
        } else {
            for (int i = 0; i < (int)temp_merged.size(); ++i) {
                arr[merge_target_start + i] = temp_merged[i];
            }
            cur_group_idx += k_param;
            zlivanje_in_merge = false;
        }
    }

    void stepQuicksort() {
        if (q_stack.empty()) {
            is_sorted = true;
            celebration_sweep = 0;
            return;
        }

        auto& f = q_stack.back();
        if (f.low >= f.high) {
            q_stack.pop_back();
            return;
        }

        if (f.state == 0) {
            f.pivot = arr[f.high];
            f.i = f.low - 1;
            f.j = f.low;
            f.state = 1;
        } else if (f.state == 1) {
            if (f.j < f.high) {
                comparisons++;
                active1 = f.j;
                active2 = f.high;
                if (arr[f.j] < f.pivot) {
                    f.i++;
                    std::swap(arr[f.i], arr[f.j]);
                }
                f.j++;
            } else {
                std::swap(arr[f.i + 1], arr[f.high]);
                int pi = f.i + 1;
                int low = f.low, high = f.high;
                q_stack.pop_back();
                q_stack.push_back({pi + 1, high, 0, 0, 0, 0});
                q_stack.push_back({low, pi - 1, 0, 0, 0, 0});
            }
        }
    }

    void stepHeap() {
        if (heap_size <= 1) {
            is_sorted = true;
            celebration_sweep = 0;
            return;
        }

        if (heap_state == 0) {
            if (heap_curr >= 0) {
                siftDown(heap_curr, heap_size);
                heap_curr--;
            } else {
                heap_state = 1;
            }
        } else {
            std::swap(arr[0], arr[heap_size - 1]);
            heap_size--;
            siftDown(0, heap_size);
        }
    }

    void siftDown(int root, int limit) {
        int largest = root;
        int l = 2 * root + 1;
        int r = 2 * root + 2;

        if (l < limit) {
            comparisons++;
            if (arr[l] > arr[largest]) largest = l;
        }
        if (r < limit) {
            comparisons++;
            if (arr[r] > arr[largest]) largest = r;
        }

        if (largest != root) {
            active1 = root;
            active2 = largest;
            std::swap(arr[root], arr[largest]);
            siftDown(largest, limit);
        }
    }

    void stepCocktail() {
        if (c_start >= c_end) {
            is_sorted = true;
            celebration_sweep = 0;
            return;
        }

        if (c_dir == 1) {
            if (c_curr < c_end) {
                comparisons++;
                active1 = c_curr;
                active2 = c_curr + 1;
                if (arr[c_curr] > arr[c_curr + 1]) {
                    std::swap(arr[c_curr], arr[c_curr + 1]);
                }
                c_curr++;
            } else {
                c_end--;
                c_dir = -1;
                c_curr = c_end;
            }
        } else {
            if (c_curr > c_start) {
                comparisons++;
                active1 = c_curr;
                active2 = c_curr - 1;
                if (arr[c_curr - 1] > arr[c_curr]) {
                    std::swap(arr[c_curr - 1], arr[c_curr]);
                }
                c_curr--;
            } else {
                c_start++;
                c_dir = 1;
                c_curr = c_start;
            }
        }
    }
};

// -------------------------------------------------------------
// Main Application
// -------------------------------------------------------------

int main(int argc, char* argv[]) {
    std::cout.setf(std::ios::unitbuf);
    std::cerr.setf(std::ios::unitbuf);

    signal(SIGINT, sigHandler);
    signal(SIGTERM, sigHandler);
    signal(SIGHUP, sigHandler);

    int numReels = 1;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "10" || arg == "-10" || arg == "--ten" || arg == "--grid") {
            numReels = 10;
        } else if (arg == "--count" && i + 1 < argc) {
            numReels = std::clamp(std::atoi(argv[++i]), 1, 10);
        } else if (std::isdigit(arg[0])) {
            numReels = std::clamp(std::atoi(arg.c_str()), 1, 10);
        }
    }

    std::cout << "========================================================\n";
    std::cout << "  INSTAGRAM REELS x APS1 ENGINE (SLOTS: " << numReels << ")           \n";
    std::cout << "========================================================\n";
    std::cout << "[*] Starting background reel fetcher with Firefox cookies...\n";

    std::thread fetcherThread(backgroundFetcher, std::max(10, numReels * 2));
    fetcherThread.detach();

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "[!] SDL_Init failed: " << SDL_GetError() << "\n";
        killFetcher();
        return 1;
    }

    int winX = 660, winY = 110, winW = 680, winH = 854;

    g_slots.resize(numReels);

    if (numReels == 10) {
        // 5 columns x 2 rows
        // Screen 1920 x 1080
        const int slotW = 310;
        const int slotH = 525;
        for (int i = 0; i < 10; ++i) {
            int col = i % 5;
            int row = i / 5;
            g_slots[i].id = i;
            g_slots[i].w = slotW;
            g_slots[i].h = slotH;
            g_slots[i].x = 10 + col * 318;
            g_slots[i].y = 10 + row * 535;
        }
        // Right sidebar for visualizer
        winX = 1605;
        winY = 10;
        winW = 305;
        winH = 1060;
    } else if (numReels == 1) {
        g_slots[0].id = 0;
        g_slots[0].x = 160;
        g_slots[0].y = 110;
        g_slots[0].w = 480;
        g_slots[0].h = 854;
        winX = 660;
        winY = 110;
        winW = 680;
        winH = 854;
    } else {
        // Generic grid layout
        int cols = (numReels <= 4) ? 2 : 3;
        int rows = (numReels + cols - 1) / cols;
        int slotW = 360;
        int slotH = 500;
        for (int i = 0; i < numReels; ++i) {
            int col = i % cols;
            int row = i / cols;
            g_slots[i].id = i;
            g_slots[i].w = slotW;
            g_slots[i].h = slotH;
            g_slots[i].x = 20 + col * (slotW + 10);
            g_slots[i].y = 20 + row * (slotH + 10);
        }
        winX = 20 + cols * (slotW + 10) + 10;
        winY = 20;
        winW = std::max(340, 1900 - winX);
        winH = rows * (slotH + 10);
    }

    SDL_Window* window = SDL_CreateWindow(
        "APS1 Brainrot Visualizer",
        winX, winY, winW, winH, SDL_WINDOW_SHOWN
    );

    if (!window) {
        std::cerr << "[!] Could not create SDL Window: " << SDL_GetError() << "\n";
        killFetcher();
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) {
        renderer = SDL_CreateRenderer(window, -1, 0);
    }

    const int ARRAY_SIZE = (numReels == 10) ? 75 : 120;
    Sorter sorter(ARRAY_SIZE, ALGO_ZLIVANJE);
    int stepsPerFrame = 4;
    int totalReelsWatched = 0;

    while (g_running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                g_running = false;
            } else if (event.type == SDL_KEYDOWN) {
                SDL_Keycode sym = event.key.keysym.sym;
                if (sym == SDLK_q || sym == SDLK_ESCAPE) {
                    g_running = false;
                } else if (sym == SDLK_a) {
                    // Skip ALL slots!
                    killAllSlots();
                } else if (sym == SDLK_n || sym == SDLK_SPACE) {
                    // Skip slot 0
                    killSlot(0);
                } else if (sym >= SDLK_1 && sym <= SDLK_9) {
                    int slotIdx = sym - SDLK_1;
                    if (slotIdx < numReels) killSlot(slotIdx);
                } else if (sym == SDLK_0) {
                    if (9 < numReels) killSlot(9);
                } else if (sym == SDLK_s) {
                    sorter.type = (AlgoType)((sorter.type + 1) % ALGO_COUNT);
                    sorter.reset();
                } else if (sym == SDLK_r) {
                    sorter.reset();
                } else if (sym == SDLK_k) {
                    sorter.k_param = (sorter.k_param % 6) + 2;
                    if (sorter.type == ALGO_ZLIVANJE) sorter.reset();
                } else if (sym == SDLK_UP || sym == SDLK_PLUS || sym == SDLK_EQUALS) {
                    stepsPerFrame = std::min(stepsPerFrame + 2, 50);
                } else if (sym == SDLK_DOWN || sym == SDLK_MINUS) {
                    stepsPerFrame = std::max(stepsPerFrame - 1, 1);
                }
            }
        }

        // Manage all slots
        for (int i = 0; i < numReels; ++i) {
            if (g_slots[i].pid > 0) {
                int status;
                pid_t res = waitpid(g_slots[i].pid, &status, WNOHANG);
                if (res != 0) {
                    g_slots[i].pid = -1;
                }
            }

            if (g_slots[i].pid <= 0) {
                Reel nextReel;
                bool haveReel = false;
                {
                    std::lock_guard<std::mutex> lock(g_queueLock);
                    if (!g_reels.empty()) {
                        nextReel = g_reels.front();
                        g_reels.pop();
                        haveReel = true;
                    }
                }

                if (haveReel) {
                    totalReelsWatched++;
                    g_slots[i].watchedCount++;
                    g_slots[i].currentReel = nextReel;
                    std::cout << "[Slot #" << (i + 1) << " | Total #" << totalReelsWatched << "] @"
                              << nextReel.user << " (" << nextReel.code << ")\n";
                    spawnSlot(i, nextReel, numReels);
                }
            }
        }

        // Advance Sorting
        for (int i = 0; i < stepsPerFrame; ++i) {
            sorter.step();
        }

        if (sorter.is_sorted && sorter.celebration_sweep >= sorter.n) {
            static int holdCounter = 0;
            if (++holdCounter > 80) {
                holdCounter = 0;
                sorter.reset();
            }
        }

        // --- RENDER VISUALIZER ---
        SDL_SetRenderDrawColor(renderer, 15, 15, 20, 255);
        SDL_RenderClear(renderer);

        int bannerH = (numReels == 10) ? 220 : 140;
        SDL_Rect bannerRect{0, 0, winW, bannerH};
        SDL_SetRenderDrawColor(renderer, 24, 25, 35, 255);
        SDL_RenderFillRect(renderer, &bannerRect);

        SDL_SetRenderDrawColor(renderer, 60, 65, 85, 255);
        SDL_RenderDrawLine(renderer, 0, bannerH, winW, bannerH);

        SDL_Color colGold{255, 215, 0, 255};
        SDL_Color colWhite{230, 235, 245, 255};
        SDL_Color colCyan{0, 230, 255, 255};
        SDL_Color colGreen{80, 240, 100, 255};
        SDL_Color colGray{140, 145, 160, 255};

        if (numReels == 10) {
            drawText(renderer, "10x REEL CHAOS", 10, 10, 2, colGold);
            drawText(renderer, "APS1 DOPAMINE OVERLOAD", 10, 32, 1, colWhite);

            std::string slotsStr = "ACTIVE: 10 SLOTS | TOT: " + std::to_string(totalReelsWatched);
            drawText(renderer, slotsStr, 10, 50, 1, colGreen);

            std::string algoStr = "ALGO: " + std::string(ALGO_NAMES[sorter.type]);
            if (sorter.type == ALGO_ZLIVANJE) algoStr += " [k=" + std::to_string(sorter.k_param) + "]";
            drawText(renderer, algoStr, 10, 68, 1, colCyan);

            std::string statsStr = "COMPS: " + std::to_string(sorter.comparisons)
                                 + " | SPD: " + std::to_string(stepsPerFrame) + "x";
            drawText(renderer, statsStr, 10, 86, 1, sorter.is_sorted ? colGreen : colWhite);

            drawText(renderer, "CONTROLS:", 10, 110, 1, colGold);
            drawText(renderer, " [0-9] Skip Slot", 10, 126, 1, colWhite);
            drawText(renderer, " [A]   Skip ALL", 10, 142, 1, colWhite);
            drawText(renderer, " [S]   Swap Algo", 10, 158, 1, colWhite);
            drawText(renderer, " [K]   Change k", 10, 174, 1, colWhite);
            drawText(renderer, " [R]   Reshuffle", 10, 190, 1, colWhite);
            drawText(renderer, " [Q]   Quit", 10, 206, 1, colGray);
        } else {
            drawText(renderer, "INSTAGRAM REELS x APS1 BRAINROT", 16, 12, 2, colGold);

            std::string reelStr = "REEL: @" + (g_slots[0].currentReel.user.empty() ? "fetching..." : g_slots[0].currentReel.user)
                                + " [#" + std::to_string(totalReelsWatched) + "]";
            drawText(renderer, reelStr, 16, 36, 1, colWhite);

            std::string capStr = "CAP: " + g_slots[0].currentReel.caption.substr(0, 48);
            drawText(renderer, capStr, 16, 52, 1, colGray);

            std::string algoStr = "ALGO: " + std::string(ALGO_NAMES[sorter.type]);
            if (sorter.type == ALGO_ZLIVANJE) algoStr += " [k=" + std::to_string(sorter.k_param) + "]";
            drawText(renderer, algoStr, 16, 72, 1, colCyan);

            std::string statsStr = "COMPS: " + std::to_string(sorter.comparisons)
                                 + " | SPEED: " + std::to_string(stepsPerFrame) + "x"
                                 + (sorter.is_sorted ? " [SORTED!]" : " [SORTING...]");
            drawText(renderer, statsStr, 16, 90, 1, sorter.is_sorted ? colGreen : colWhite);

            drawText(renderer, "KEYS: [N] Next  [S] Algo  [K] k++  [R] Reshuffle  [Q] Quit", 16, 114, 1, colGold);
        }

        // Render Bars
        int barAreaY = bannerH + 10;
        int barAreaH = winH - barAreaY - 15;
        float barW = (float)winW / sorter.n;

        for (int i = 0; i < sorter.n; ++i) {
            int val = sorter.arr[i];
            int barH = (int)((val / (float)sorter.n) * barAreaH);
            int barX = (int)(i * barW);
            int barY = winH - 10 - barH;

            SDL_Color color;
            if (i == sorter.active1 || i == sorter.active2) {
                color = SDL_Color{255, 50, 50, 255};
            } else if (sorter.is_sorted) {
                if (i <= sorter.celebration_sweep) {
                    color = SDL_Color{50, 255, 120, 255};
                } else {
                    color = hsvToRgb((val / (float)sorter.n) * 320.0f, 0.85f, 0.95f);
                }
            } else if (sorter.type == ALGO_ZLIVANJE && !sorter.runs.empty()) {
                int run_idx = 0;
                for (size_t r = 0; r < sorter.runs.size(); ++r) {
                    if (i >= sorter.runs[r].first && i <= sorter.runs[r].second) {
                        run_idx = r;
                        break;
                    }
                }
                float hue = std::fmod(run_idx * 67.0f, 360.0f);
                color = hsvToRgb(hue, 0.9f, 0.95f);
            } else {
                color = hsvToRgb((val / (float)sorter.n) * 320.0f, 0.85f, 0.95f);
            }

            SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255);
            SDL_Rect r{barX, barY, (int)std::max(1.0f, barW - 1.0f), barH};
            SDL_RenderFillRect(renderer, &r);
        }

        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }

    killAllSlots();
    killFetcher();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();

    std::cout << "\n[!] Clean shutdown. Total reels watched: " << totalReelsWatched << "\n";
    return 0;
}
