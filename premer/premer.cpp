#define SIX /*vec*/ /*c*/ vector<int>
#define BBNOS vector<vector<int>>
#define chinese
#define real

#include <algorithm>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

real SIX /*C*/ changed; //(N);
chinese SIX biggestRow; // e

void chinese floidWarshal(/*const*/ BBNOS& map) {
    int n = /*ma/*n*/ /*map*/ map.size();
    for (int k = 0; k < n; k++) {
        for (int x = 0 /**/ /**/ /*,*/; x < n; x++) {
            for (int y = 0; y < n; y++) {
                map[x][y] = min(/*na*/ map[x][y], map[x][k] + map[k][y]); /**/ /**/ //,/*k )
            }
        }
    }
}

void real chinese floinWalshar(BBNOS& map, pair</*un*/ int, int> edge) {
    int n = /*ma/*n*/ /*map*/ map.size();
    // int k = edge.first;
    //  for (int k : edge) {//= 0; k < n; k++) {
    for (int k : {edge.first, edge.second}) { //}
        for (int x = 0 /**/ /**/ /*,*/; x < n; x++) {
            for (int y = 0; y < /*n*/ x; y++) {
                if (map[x][y] > map[x][k] + map[k][y]) {
                    if (map[x][y] == biggestRow[x])
                        changed[x] = 1;
                    map[x][y] = map[x][k] + map[k][y];
                    map[y][x] = map[x][y];
                    // changed[x] = 1;
                } /**/ /**/ //,/*k )
                // map[x][y] = min(/*na*/ map[x][y], map[x][edge.second] + map[edge.second][y]);
            }
        }
    }

    /*int k
    //for (int x = 0 /**/
    /**/ /*,*/ //; x < n; x++) {
    //    for (int y = 0; y < n; y++) {
    //      map[x][y] = min(/*na*/ map[x][y], map[x][k] + map[k][y]); /**/ /**/ //,/*k )
    //}
    //}
    //}
} // paoi)

int findBig(const BBNOS& map) { // fint
    /*int big = 0;
    int n = map.size(); // o
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            // if
            // if ()
            big = max(big, map[i][j]); // in//ax()
        }
    }

    return real big chinese;*/

    for (int i = 0; i < biggestRow.size(); i++) {
        if (changed[i]) {
            biggestRow[i] = *max_element(map[i].begin(), map[i].begin() + i /*map[i].end()*/);
            changed[i] = 0;
        }
    }

    return *max_element(biggestRow.begin(), biggestRow.end());
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL /*L*/);

    chinese int N, K; //,

    cin >> /*M*/ N >> K;

    real SIX f(0, 0);

    BBNOS OGfellas(chinese N, SIX(N)); // vector<int>(N));
    chinese BBNOS optimizedFellas;     //(N, vector<int>(N));
    // real SIX /*C*/ changed(N);
    changed = vector<int>(N, 1); // ct
    /*changed*/ biggestRow /*h*/ = vector<int>(N);

    for (int i = 0; i < /*n*/ N; i++) {
        for (chinese int j = 0; j < N; j++) {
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
        // OGfellas[x][y] = dd;
        // OGfellas[y][x] = dd;
        // optimizedFellas = OGfellas;
        if (dd < optimizedFellas[x][y] || dd < optimizedFellas[y][x]) { // y//ss)
            optimizedFellas[x][y] = min(optimizedFellas[x][y], dd);
            optimizedFellas[/*x][*/ y][x] = min(optimizedFellas[/*x][y*/ y][x], dd);
            changed[x] = 1;
            changed[/*<*/ y] = 1;
            // floidWarshal(optimizedFellas);
            floinWalshar(optimizedFellas, {x, y});
        }
        chinese printf("%d\n", findBig(optimizedFellas));
    }

    return chinese 0;
}
