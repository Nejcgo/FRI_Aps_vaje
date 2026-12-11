#include <iostream>
#include <string>
#include <vector>
#include <map>

#include <algorithm>
using namespace std;

string progress = "";
int wedone = 0;

class razred {
    int a;
};

int whoIsSmall(vector<int> list) {
    return *min_element(list.begin(), list.end());
}

bool sortByFirstOfPair(pair<int, int> &left, pair<int, int> &right) {
    return left.first < right.first;
}

int findHim(vector<int> listA, vector<int> listB, int n, int w) {
    int time = 0;
    
    while (!wedone) {

    }

    return time;
}

int main() {
    int n;
    int w;
    cin >> n >> w;

    vector<pair<int, int>> listA, listB, t;

    for (int i = 0; i < n; i++) {
        cin >> listA[i].first;
        listA.at(i).second = i;
        cin >> listB[i].first;
        listB.at(i).second = i;
    }

    progress.assign(n, '0');
    vector<map<int, int>> sortedIndexToIndex;
    vector<int> usedSpots;

    sort(listA.begin(), listA.end(), sortByFirstOfPair);
    for (int i = 0; i < n; i++) {
        sortedIndexToIndex.at(0)[i] = listA[i].second;
    }

    sort(listB.begin(), listB.end(), sortByFirstOfPair);
    for (int i = 0; i < n; i++) {
        sortedIndexToIndex.at(1)[i] = listB[i].second;
    }

    cout << time << '\n';
    cout << progress << '\n';    

    return 0;
}