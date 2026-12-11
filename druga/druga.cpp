#include <algorithm>
#include <climits>
#include <iostream>
#include <optional>
#include <queue>
#include <utility>
#include <vector>

using namespace std;

struct Connection {
    int dest;
    int len;

    bool operator<(Connection a) {
        return len < a.len;
    }

    bool operator==(Connection a) {
        return len == a.len && dest == a.dest;
    }

    bool operator!=(Connection a) {
        return !operator==(a);
    }
};

vector<vector<Connection>> fellas;
vector<pair<Connection, Connection>> shorts;

void calcConnection(int root, Connection c) {
    pair<Connection, Connection>& rootSize = shorts[root];
    pair<Connection, Connection> cSize = shorts[c.dest];
    cSize.first.len += c.len;
    cSize.second.len += c.len;

    if (cSize.first.len < rootSize.first.len) {
        rootSize.second = rootSize.first;
        rootSize.first = cSize.first;
    } else if (cSize.first.len < rootSize.second.len && (cSize.first.len != rootSize.first.len || cSize.first.dest != rootSize.first.dest)) {
        rootSize.second = cSize.first;
    }

    if (cSize.second.len < rootSize.second.len) {
        rootSize.second = cSize.second;
    }
}

int main() {
    int n, m;

    ios::sync_with_stdio(false);
    cin.tie(NULL);

    cin >> n >> m;

    fellas.assign(n + 1, {});

    for (int i = 1; i <= m; i++) {
        int a, b, d;
        cin >> a >> b >> d;
        fellas[a].push_back({b, d});
        fellas[b].push_back({a, d});
    }

    shorts.assign(n, {{-1, -1}, {-1, -1}});
    shorts[n - 1].first = {n - 1, 0};

    for (int i = 0; i < 2 * n; i++) {
        for (int j = 0; j < n; j++) {
            for (Connection c : fellas[j]) {
                calcConnection(j, c);
            }
        }
    }

    printf("%d, %d\n", shorts[0].first.len, shorts[0].second.len);

    return 0;
}
