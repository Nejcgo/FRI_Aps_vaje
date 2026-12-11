#include <algorithm>
#include <iostream>
#include <set>
#include <string>
#include <vector>

using namespace std;

string S, T;

struct PointerTri {
    int curIndex;
    int first;
    int last;
};

vector<int> solutionStarts(1005, -1);

void tihiPrehod(vector<PointerTri>& solutions, int index) {
    if (solutions[index].curIndex == -1)
        return;
    int tempJump = 0;
    while (S[solutions[index].curIndex + tempJump] == '*') {
        solutions.push_back({solutions[index].curIndex + tempJump + 1, solutions[index].first, solutions[index].last});
        tempJump++;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(NULL);

    int n;
    cin >> n;

    S.reserve(1002);
    T.reserve(1001);

    vector<PointerTri> possibleSolutions;

    for (int i = 0; i < n; i++) {
        cin >> S >> T;

        S.push_back('\0');

        possibleSolutions = {};
        vector<PointerTri> winners;

        for (int j = 0; j < T.size(); j++) {
            int g = possibleSolutions.size();

            if (T[j] == S[0] || S[0] == '?' || S[0] == '*') {
                possibleSolutions.push_back({0, j, j});
                tihiPrehod(possibleSolutions, possibleSolutions.size() - 1);
            }

            g = possibleSolutions.size();

            for (int k = 0; k < g; k++) {
                if (S[possibleSolutions[k].curIndex] == '?' || S[possibleSolutions[k].curIndex] == T[j]) {
                    possibleSolutions[k].curIndex++;
                    possibleSolutions[k].last++;
                } else if (S[possibleSolutions[k].curIndex] == '*') {
                    possibleSolutions.push_back({possibleSolutions[k].curIndex, possibleSolutions[k].first, possibleSolutions[k].last + 1});
                    possibleSolutions[k].curIndex++;
                    possibleSolutions[k].last++;
                } else {
                    possibleSolutions[k].curIndex = -1;
                }
            }

            g = possibleSolutions.size();

            for (int k = 0; k < g; k++) {
                tihiPrehod(possibleSolutions, k);
            }

            for (int k = 0; k < possibleSolutions.size(); k++) {
                if (possibleSolutions[k].curIndex != -1 && (solutionStarts[possibleSolutions[k].curIndex] == -1 || possibleSolutions[solutionStarts[possibleSolutions[k].curIndex]].first > possibleSolutions[k].first)) {
                    solutionStarts[possibleSolutions[k].curIndex] = k;
                }
            }

            for (int k = 0; k < possibleSolutions.size(); k++) {
                if (possibleSolutions[k].curIndex != -1 && solutionStarts[possibleSolutions[k].curIndex] != k) {
                    possibleSolutions[k].curIndex = -1;
                }
            }

            solutionStarts.assign(1005, -1);

            for (int k = 0; k < possibleSolutions.size(); k++) {
                if (possibleSolutions[k].curIndex != -1 && S[possibleSolutions[k].curIndex] == '\0') {
                    winners.push_back(possibleSolutions[k]);
                }
            }

            erase_if(possibleSolutions, [](PointerTri a) {
                return a.curIndex == -1;
            });
        }

        if (!winners.empty()) {
            PointerTri bestBoy = *min_element(winners.begin(), winners.end(), [](const auto& a, const auto& b) {
                return a.first != b.first ? a.first < b.first : a.last - a.first < b.last - b.first;
            });

            cout << bestBoy.first << " " << bestBoy.last - 1 << "\n";
        } else {
            cout << "-1\n";
        }
    }

    return 0;
}
