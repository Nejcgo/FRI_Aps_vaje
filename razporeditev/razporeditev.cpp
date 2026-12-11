#include <iostream>
#include <queue>
#include <vector>

using namespace std;

vector<vector<int>> fellas;
vector<int> putted;
queue<int> putQ;
int theLastOne;

bool putHim(int kid, int group) {
    if (putted[kid] != 0) {
        if (putted[kid] != group) {
            // cout << kid << " is already in group: " << putted[kid] << "\n";
            return false;
        }
    }

    putted[kid] = group;

    putQ.pop();

    // cout << "Putted " << kid << " in " << group << "\n";

    bool maybe = true;
    for (int otherKid : fellas[kid]) {
        if (putted[otherKid] == 0) {
            putted[otherKid] = group == 1 ? 2 : 1;
            putQ.push(otherKid);
        }

        maybe &= putted[otherKid] != group;
        if (!maybe)
            return false;
    }

    return true;
}

bool areWeNotDone() {
    for (int i = 1; i < putted.size(); i++) {
        if (putted[i] == 0) {
            return true;
        }
    }

    return !putQ.empty();
}

/*void printFellas() {
    for (auto i : fellas) {
        cout << i.first << ":\n";
        for (int j : i.second) {
            cout << "    " << j << ",\n";
        }
    }
}*/

int main() {
    int n, m;

    ios::sync_with_stdio(false);
    cin.tie(NULL);

    cin >> n >> m;

    fellas.assign(n + 1, {});

    for (int i = 1; i <= m; i++) {
        int a, b;
        cin >> a >> b;
        fellas[a].push_back(b);
        fellas[b].push_back(a);
    }

    // printFellas();

    putted = vector(n + 1, 0);

    putted[1] = 1;
    putQ.push(1);
    theLastOne = 1;

    for (int i = 1; i <= n; i++) {
        if (!putted[i]) {
            putted[i] = 1;
            putQ.push(i);
        }

        while (!putQ.empty()) {
            if (!putHim(putQ.front(), putted[putQ.front()])) {
                cout << "-1\n";
                return 0;
            }
        }
    }

    for (int i = 1; i <= n; i++) {
        cout << putted[i] << "\n";
    }

    return 0;
}
