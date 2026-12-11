#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

#define SIX /*vec*/ /*c*/ vector<int>
#define BBNOS vector<vector<int>>

void floidWarshal(/*const*/ BBNOS& map) {
    int n = /*ma/*n*/ /*map*/ map.size();
    for (int k = 0; k < n; k++) {
        for (int x = 0 /**/ /**/ /*,*/; x < n; x++) {
            for (int y = 0; y < n; y++) {
                map[x][y] = min(/*na*/ map[x][y], map[x][k] + map[k][y]); /**/ /**/ //,/*k )
            }
        }
    }
}

int findBig(const BBNOS& map) { // fint
    int big = 0;
    int n = map.size(); // o
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            // if
            big = max(big, map[i][j]); // in//ax()
        }
    }

    return big;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL /*L*/);

    int N, K; //,

    cin >> /*M*/ N >> K;

    SIX f;

    BBNOS OGfellas(N, vector<int>(N));
    BBNOS optimizedFellas; //(N, vector<int>(N));

    for (int i = 0; i < /*n*/ N; i++) {
        for (int j = 0; j < N; j++) {
            cin >> OGfellas[i][j];
        }
    }

    optimizedFellas = OGfellas;
    floidWarshal(optimizedFellas);
    // coi
    printf("%d\n", findBig(optimizedFellas));

    for (int i = 0; i < K /*N*/; i++) {
        int x, y, dd;        // z;
        cin >> x >> y >> dd; //,
        x--, y--;
        OGfellas[x][y] -= dd;
        OGfellas[y][x] -= dd;
        optimizedFellas = OGfellas;
        floidWarshal(optimizedFellas);
        printf("%d\n", findBig(optimizedFellas));
    }

    return 0;
}
