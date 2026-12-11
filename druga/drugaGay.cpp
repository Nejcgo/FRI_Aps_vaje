#include <algorithm>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>
using namespace std;

typedef pair<int, int> PII;

void DijkstraPQ(vector<vector<PII>>& adjw, int start, vector<int>& d, vector<int>& prev, PII forbidden) {
    int n = adjw.size();
    d = vector<int>(n, -1);
    prev = vector<int>(n, -1);
    priority_queue<PII, vector<PII>, greater<PII>> pq; // min-heap
    d[start] = 0;
    pq.push({0, start});
    while (!pq.empty()) {
        auto [dx, x] = pq.top();
        pq.pop();
        if (dx != d[x])
            continue; // stare vrednosti v vrsti
        for (auto [y, w] : adjw[x]) {
            if ((x == forbidden.first && y == forbidden.second) || (x == forbidden.second && y == forbidden.first))
                continue;
            int dist = d[x] + w;
            if (d[y] == -1 || dist < d[y]) {
                d[y] = dist;
                prev[y] = x;
                pq.push({dist, y});
            }
        }
    }
}

pair<PII*, PII*> findEdge(vector<vector<PII>>& adjw, int a, int b) {
    PII* frst;
    for (PII& e : adjw[a]) {
        if (e.first == b) {
            frst = &e;
        }
    }

    PII* scnd;
    for (PII& e : adjw[b]) {
        if (e.first == a) {
            scnd = &e;
        }
    }

    return {frst, scnd};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    int n, m;
    cin >> n >> m;
    vector<vector<pair<int, int>>> adjw(n);
    for (int i = 0; i < m; i++) {
        int a, b, w;
        cin >> a >> b >> w;
        adjw[a].push_back({b, w});
        adjw[b].push_back({a, w});
    }

    vector<int> d, prev;
    DijkstraPQ(adjw, n - 1, d, prev, {-2, -2});

    /*for (int i = 0; i < n; i++) {
        cout << i << ":" << d[i] << " ";
    }
    cout << endl;
    for (int i = 0; i < n; i++) {
        cout << i << ":" << prev[i] << " ";
    }
    cout << endl;*/

    if (d[0] == -1) {
        printf("-1\n");
        return 0;
    }

    vector<int> path;
    int cur = 0;
    while (cur != n - 1) {
        path.push_back(cur);
        cur = prev[cur];
    }
    path.push_back(cur);

    vector<int> maybes;

    for (int i = 0; i < path.size() - 1; i++) {
        /*pair<PII*, PII*> tmp = findEdge(adjw, path[i], path[i + 1]);
        int saved = tmp.first->second;
        tmp.first->second = 99999999;
        tmp.second->second = 99999999;*/

        DijkstraPQ(adjw, n - 1, d, prev, {path[i], path[i + 1]});

        if (d[0] != -1) {
            maybes.push_back(d[0]);
        }

        /*tmp.first->second = saved;
        tmp.second->second = saved;*/
    }

    if (maybes.empty()) {
        printf("-1\n");
    } else {
        int best = *min_element(maybes.begin(), maybes.end());
        printf("%d\n", best);
    }

    return 0;
}