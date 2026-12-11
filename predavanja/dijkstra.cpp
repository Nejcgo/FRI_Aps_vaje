#include <algorithm>
#include <climits>
#include <cstdio>
#include <iostream>
#include <queue>
#include <string>
#include <utility>
#include <vector>

using namespace std;

void showDist(const vector<pair<int, bool>>& dists) {
    for (int i = 0; i < dists.size(); i++) {
        printf("%d : %d\n", i, dists.at(i).first);
    }
}

int main() {
    int n, m;

    ios::sync_with_stdio(false);
    cin.tie(NULL);

    freopen("graph.in", "r", stdin);

    cin >> n >> m;

    vector<vector<pair<int, int>>> fellas;

    fellas.assign(n + 1, {});

    for (int i = 1; i <= m; i++) {
        int a, b, cost;
        cin >> a >> b >> cost;
        fellas[a].push_back({b, cost});
        fellas[b].push_back({a, cost});
    }

    vector<pair<int, bool>> distTo0(n, {100000, false});
    // priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> Q;
    distTo0[0] = {0, false};

    for (int i = 0; i < n; i++) {
        int j = distance(distTo0.begin(), min_element(distTo0.begin(), distTo0.end(), [](auto a, auto b) {
                             if (a.second) {
                                 return false;
                             } else {
                                 return b.second || a.first < b.first;
                             }
                         }));

        distTo0.at(j).second = true;

        for (auto k : fellas.at(j)) {
            distTo0.at(k.first).first = min(distTo0.at(k.first).first, distTo0.at(j).first + k.second);
        }
    }

    showDist(distTo0);

    return 0;
}
