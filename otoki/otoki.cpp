#include <algorithm>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

int V, S;
vector<int> map;

class UnionPivo {
    public:
    vector<int> king;

    UnionPivo(int n, int V, int S) {
        king.resize(n);

        for (int i = 0; i < n; i++) {
            king[i] = i;
        }
    }

    int findMyKing(int x) {
        if (king[x] == x)
            return x;
        int k = findMyKing(king[x]);
        king[x] = k; // I don't think I can use bro
        // I thought wrong
        return k;
    }

    bool youThinkYoureTheKing(int a, int b) {
        a = findMyKing(a);
        b = findMyKing(b);
        if (a == b)
            return false;
        if (a < b) {
            king[b] = a;
        } else {
            king[a] = b;
        }

        return true;
    }
};

bool checkNeighbour(int pos, int where, UnionPivo& set) {
    switch (where) {
    case 1:
        if (pos % S == S - 1 || map[pos + 1] < map[pos])
            return false;
        return set.youThinkYoureTheKing(pos, pos + 1);

    case 2:
        if (pos % S == 0 || map[pos - 1] < map[pos])
            return false;
        return set.youThinkYoureTheKing(pos, pos - 1);

    case 3:
        if (pos / S == 0 || map[pos - S] < map[pos])
            return false;
        return set.youThinkYoureTheKing(pos, pos - S);

    case 4:
        if (pos / S == V - 1 || map[pos + S] < map[pos])
            return false;
        return set.youThinkYoureTheKing(pos, pos + S);
    }

    return false;
}

void popUp(int pos, int& islandCount, UnionPivo& set) {
    islandCount++;

    islandCount -= checkNeighbour(pos, 1, set);
    islandCount -= checkNeighbour(pos, 2, set);
    islandCount -= checkNeighbour(pos, 3, set);
    islandCount -= checkNeighbour(pos, 4, set);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    cin >> V >> S;

    map.resize(V * S);

    int maxHeight = 0;

    for (int i = 0; i < V; i++) {
        for (int j = 0; j < S; j++) {
            cin >> map[i * S + j];
            maxHeight = max(maxHeight, map[i * S + j]);
        }
    }

    UnionPivo kvadrati(V * S, V, S);

    vector<int> cheating(maxHeight + 1);
    vector<pair<int, int>> sortedByHeight(S * V);

    for (int i = 0; i < V * S; i++) {
        sortedByHeight[i] = {map[i], i};
    }

    sort(sortedByHeight.begin(), sortedByHeight.end(), greater<>());

    int islands = 0;
    int place = 0;

    for (int i = maxHeight; i >= 0; i--) {
        while (place < V * S && sortedByHeight[place].first > i) {
            popUp(sortedByHeight[place].second, islands, kvadrati);
            place++;
        }

        cheating[i] = islands;
    }

    for (int i = 0; i <= maxHeight; i++) {
        printf("%d\n", cheating[i]);
    }

    return 0;
}
