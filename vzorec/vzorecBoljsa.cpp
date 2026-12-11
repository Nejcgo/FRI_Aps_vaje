#include <algorithm>
#include <iostream>
#include <string>

using namespace std;

string S, T;

struct Stanje {
    int stanje;
    mutable int start;

    bool operator<(const Stanje& b) const {
        return stanje < b.stanje;
    }
};

class prioritySet {
    public:
    Stanje data[1002];

    prioritySet() {
        clear();
    }

    bool insert(Stanje a) {
        if (data[a.stanje].stanje == -1) {
            data[a.stanje] = a;
            return true;
        } else {
            Stanje& him = data[a.stanje];
            bool isBetter = a.start < him.start;
            him.start = min(a.start, him.start);
            return isBetter;
        }
    }

    void clear() {
        for (int i = 0; i < 1002; i++) {
            data[i] = {-1, 0};
        }
    }
};

prioritySet prehod(const prioritySet& stanja, char input, int step) {
    prioritySet final;
    if (input == S[0] || S[0] == '?' || S[0] == '*') {
        int off = 0;
        int start = step;
        if (S[off] == '*') {
            final.insert({off, start});
        }
        while (S[off] == '*') {
            bool isHeIn = final.insert({++off, start});
            if (!isHeIn)
                break;
        }

        if (S[off] == '?' || S[off] == input) {
            final.insert({++off, start});

            if (S[off] == '*') {
                final.insert({off, start});
            }

            while (S[off] == '*') {
                bool isHeIn = final.insert({++off, start});
                if (!isHeIn)
                    break;
            }
        }
    }

    for (Stanje stanje : stanja.data) {
        if (stanje.stanje == -1)
            continue;
        int off = 0;
        int start = stanje.start;

        if (S[stanje.stanje + off] == '*') {
            final.insert({stanje.stanje + off, start});
        }

        while (S[stanje.stanje + off] == '*') {
            bool isHeIn = final.insert({stanje.stanje + ++off, start});
            if (!isHeIn)
                break;
        }

        if (S[stanje.stanje + off] == '?' || S[stanje.stanje + off] == input) {
            final.insert({stanje.stanje + ++off, start});

            if (S[stanje.stanje + off] == '*') {
                final.insert({stanje.stanje + off, start});
            }
            while (S[stanje.stanje + off] == '*') {
                bool isHeIn = final.insert({stanje.stanje + ++off, start});
                if (!isHeIn)
                    break;
            }
        }
    }

    return final;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    int n;
    cin >> n;

    S.reserve(1002);
    T.reserve(1001);

    for (int run = 0; run < n; run++) {
        cin >> S >> T;

        S.push_back('\0');

        prioritySet stanja;
        stanja.insert({0, 0});

        for (int i = 0; i < T.size(); i++) {
            stanja = prehod(stanja, T[i], i);

            for (Stanje stanje : stanja.data) {
                if (stanje.stanje == S.size() - 1) {
                    cout << stanje.start << " " << i << "\n";
                    goto winner;
                }
            }
        }
        cout << "-1\n";

    winner:;
    }

    return 0;
}
