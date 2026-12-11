#include <iostream>
#include <istream>
#include <set>

using namespace std;

multiset<int> bag{};

void putItem(int num) {
    bag.insert(num);
}

void takeItem(int num) {
    bag.extract(num);
}

int numItems(int a, int b) {
    int count = 0;

    for (int num : bag) {
        if (num >= a && num <= b) {
            count++;
        }
    }

    return count;
}

int main() {
    iostream::sync_with_stdio(false);
    cin.tie(NULL);

    int count = 0;

    int ops;
    cin >> ops;

    for (int i = 0; i < ops; i++) {
        int s, x;
        cin >> s >> x;

        if (s < 0) {
            putItem(x);
        } else if (s == 0) {
            takeItem(x);
        } else {
            if (s < x) {
                count += numItems(s, x);
            } else {
                count += numItems(x, s);
            }
        }
    }

    cout << count << "\n";

    return 0;
}
