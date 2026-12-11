#include <algorithm>
#include <codecvt>
#include <iostream>
#include <ranges>
#include <regex>
#include <string>
#include <vector>

using namespace std;

vector<string> split(const string& str, char t) {
    vector<string> final;
    auto it1 = str.begin();

    while (it1 <= str.end()) {
        auto it2 = find(it1, str.end(), t);

        final.push_back(string(it1, it2));

        if (it2 == str.end())
            break;

        it1 = it2 + 1;
    }

    return final;
}

/*pair<int, int> findInString(vector<string>& splits, int index, string& T, int start) {
    int search = start;
    int pos;

    smatch result;
    while ((pos = T.find(splits[index], search)) != -1) {
        if (index == splits.size() - 1) {
            return {search, pos};
        }

        int next = findInString(splits, index + 1, T, pos + splits[index].size()).second;
        if (next != -1) {
            return {search, next};
        } else {
            search = pos + 1;
        }
    }

    return {-1, -1};
}*/

void printSplit(const vector<string>& them) {
    for (string i : them) {
        cout << i << " ";
    }
    cout << "\n";
    cout.flush();
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    string S, T;
    S.reserve(1000);
    T.reserve(1000);
    int n;

    cin >> n;

    for (int run = 0; run < n; run++) {
        cin >> S >> T;

        // cout << "Splitting string: " << S << "\n";

        vector<string> splitS = split(S, '*');

        // printSplit(splitS);

        /*pair<int, int> found = findInString(splitS, 0, T, 0);
        if (found.first != -1) {
            cout << found.first << " " << found.second << "\n";
        } else {
            cout << "-1\n";
        }*/

        int start = 0;

        for (int i = 0; i < T.size(); i++) {
            int curIndex = i;
            for (int j = 0; j < splitS.size(); j++) {
            tryAgain:
                for (int k = 0; k < splitS[j].size();) {
                    if (curIndex >= T.size()) {
                        if (j > 0)
                            goto bigOops;
                        goto oops;
                    }
                    // cout << j << " " << k << "\n";
                    if (splitS[j][k] == '?' || splitS[j][k] == T[curIndex]) {
                        k++;
                        curIndex++;
                    } else if (j == 0) {
                        goto oops;
                    } else {
                        curIndex -= k - 1;
                        goto tryAgain;
                    }
                }
            }

            cout << i << " " << (curIndex == 0 ? 0 : curIndex - 1) << "\n";
            goto winner;

        oops:;
        }
    bigOops:;

        cout << "-1\n";

    winner:;
    }
    return 0;
}