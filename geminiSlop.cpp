#include <iostream>
#include <vector>
#include <algorithm>
#include <cstring>

using namespace std;

// Visoko zmogljiv medpomnilniški V/I sistem za hitro obdelavo podatkov
struct FastIO {
    static const int BUF_SIZE = 1 << 20;
    char ibuf[BUF_SIZE];
    char obuf[BUF_SIZE];
    int ipos = 0, ilen = 0, opos = 0;

    inline char readChar() {
        if (ipos == ilen) {
            ilen = (int)fread(ibuf, 1, BUF_SIZE, stdin);
            ipos = 0;
            if (ilen == 0) return 0;
        }
        return ibuf[ipos++];
    }

    inline int readInt() {
        char c = readChar();
        while (c <= ' ' && c != 0) c = readChar();
        if (c == 0) return 0;
        int res = 0;
        while (c >= '0' && c <= '9') {
            res = res * 10 + (c - '0');
            c = readChar();
        }
        return res;
    }

    inline void writeChar(char c) {
        if (opos == BUF_SIZE) {
            fwrite(obuf, 1, BUF_SIZE, stdout);
            opos = 0;
        }
        obuf[opos++] = c;
    }

    inline void writeInt(int n) {
        if (n == 0) {
            writeChar('0');
            return;
        }
        char tmp[12];
        int len = 0;
        while (n > 0) {
            tmp[len++] = (char)((n % 10) + '0');
            n /= 10;
        }
        while (len > 0) {
            writeChar(tmp[--len]);
        }
    }

    inline void flush() {
        if (opos > 0) {
            fwrite(obuf, 1, opos, stdout);
            opos = 0;
        }
    }

    ~FastIO() {
        flush();
    }
} io;

struct Run {
    int start;
    int end;
};

struct RunCursor {
    int cur;
    int end;
};

int main() {
    int N = io.readInt();
    int K = io.readInt();
    int A = io.readInt();

    if (N <= 0) return 0;

    vector<int> a(N);
    vector<int> b(N);

    for (int i = 0; i < N; ++i) {
        a[i] = io.readInt();
    }

    // Iskanje zacetnih naravnih cet
    vector<Run> runs;
    runs.reserve(N);

    int start = 0;
    for (int i = 1; i < N; ++i) {
        if (a[i] < a[i - 1]) {
            runs.push_back({start, i});
            start = i;
        }
    }
    runs.push_back({start, N});

    vector<int>* src = &a;
    vector<int>* dst = &b;

    // Izvajanje do A korakov zlivanja
    for (int step = 0; step < A; ++step) {
        // Ce je zaporedje ze urejeno, predcasno zakljucimo
        if (runs.size() <= 1) {
            break;
        }

        vector<Run> next_runs;
        next_runs.reserve((runs.size() + K - 1) / K);

        for (size_t g = 0; g < runs.size(); g += K) {
            int g_end = (int)min(runs.size(), g + K);
            int group_size = g_end - (int)g;

            int out_start = runs[g].start;
            int out_end = runs[g_end - 1].end;
            next_runs.push_back({out_start, out_end});

            // Ce je v skupini le ena ceta, elemente zgolj prepisemo
            if (group_size == 1) {
                memcpy(&(*dst)[out_start], &(*src)[out_start], (out_end - out_start) * sizeof(int));
                continue;
            }

            RunCursor active[10];
            for (int j = 0; j < group_size; ++j) {
                active[j] = {runs[g + j].start, runs[g + j].end};
            }

            int num_active = group_size;
            int out = out_start;

            // K-smerno zlivanje
            while (num_active > 1) {
                int best_j = 0;
                int min_val = (*src)[active[0].cur];

                for (int j = 1; j < num_active; ++j) {
                    int val = (*src)[active[j].cur];
                    if (val < min_val) {
                        min_val = val;
                        best_j = j;
                    }
                }

                (*dst)[out++] = min_val;
                active[best_j].cur++;

                // Odstranitev izpraznjene cete ob ohranitvi stabilnosti
                if (active[best_j].cur == active[best_j].end) {
                    for (int j = best_j; j < num_active - 1; ++j) {
                        active[j] = active[j + 1];
                    }
                    num_active--;
                }
            }

            // Hitro prepisovanje preostanka zadnje preostale cete
            if (num_active == 1) {
                int rem = active[0].end - active[0].cur;
                if (rem > 0) {
                    memcpy(&(*dst)[out], &(*src)[active[0].cur], rem * sizeof(int));
                }
            }
        }

        runs = std::move(next_runs);
        swap(src, dst);
    }

    // Izpis rezultata po A korakih
    for (int i = 0; i < N; ++i) {
        if (i > 0) io.writeChar(' ');
        io.writeInt((*src)[i]);
    }
    io.writeChar('\n');

    return 0;
}
