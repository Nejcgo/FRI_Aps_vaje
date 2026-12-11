#include <bits/stdc++.h>
#include <cstdio>

#define MAX (1 << 20)

using namespace std;

class Bag {
    public:
    vector<long long> sums;

    Bag() {
        sums.resize(2 * MAX);
    }

    void putIn(int num) {
        for (int i = 0; i < 21; i++) {
            sums[(1 << i) - 1 + ((num - 1) >> (20 - i))]++;
        }
    }

    void pullOut(int num) {
        int indexWhereTheNumIs = (1 << 20) - 1 + num - 1;
        if (!sums[indexWhereTheNumIs])
            return;
        for (int i = 0; i < 21; i++) {
            sums[(1 << i) - 1 + ((num - 1) >> (20 - i))]--;
        }
    }

    long long range(int a, int b, int layer, int offset) {
        int leftBound = 1 + offset * (MAX >> layer);
        int rightBound = leftBound + (MAX >> layer) - 1;

        if (a > b || a > rightBound || b < leftBound) {
            return 0;
        }

        if (a <= leftBound && b >= rightBound) {
            return sums[(1 << layer) - 1 + offset];
        }

        return range(a, b, layer + 1, 2 * offset) + range(a, b, layer + 1, 2 * offset + 1);
    }
};

int main() {
    iostream::sync_with_stdio(false);
    cin.tie(NULL);

    int n;
    cin >> n;

    long long count = 0;

    Bag* bag = new Bag();

    for (int i = 0; i < n; i++) {
        int s, x;
        cin >> s >> x;

        if (s < 0) {
            bag->putIn(x);
        } else if (s == 0) {
            bag->pullOut(x);
        } else {
            count += bag->range(min(s, x), max(s, x), 0, 0);
        }
    }

    cout << count << "\n";

    return 0;
}
