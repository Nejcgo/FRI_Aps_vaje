#include <algorithm>
#include <climits>
#include <iostream>
#include <iterator>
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

pair<int, int> findInString(vector<string>& splits, int index, string& T, int start) {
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
}

void printSplit(vector<string> them) {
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

    string starPattern = "\\*";
    string questionPattern = "?";
    regex starRegex(starPattern);
    regex questionRegex(questionPattern);
    string starReplacement = "[a-z|_]*";
    string questionReplacement = "[a-z|_]";

    for (int run = 0; run < n; run++) {
        cin >> S >> T;

        S = regex_replace(S, starRegex, starReplacement);
        S = regex_replace(S, questionRegex, questionReplacement);

        regex SRegex(S);
        smatch where;
        regex_search(T, where, SRegex);

        if (where.empty()) {
            cout << "-1\n";
        } else {
            int pos = where.position(0);
            int size = INT_MAX;
            for (int i = 0; where.position(i) == pos; i++) {
                size = min(size, (int)where[i].length());
            }

            cout << pos << " " << pos + size - 1 << "\n";
        }
    }

    return 0;
}