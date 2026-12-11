#include <cstdlib>
#include <iostream>
#include <string>

using namespace std;

class Node {
    public:
    // char c;
    int val;
    int index;
    Node* childs[26]{};

    Node(char c, int val, int index) {
        // this->c = c;
        this->val = val;
        this->index = index;
    }

    Node* getChild(char c) {
        return childs[c - 'a'];
    }

    void putChild(char c, Node* child) {
        childs[c - 'a'] = child;
    }

    int getVal(const string& word, int depth) {
        /*if (depth == word.size())
            return index;
        Node* next = getChild(word[depth]);

        if (next) {
            return next->getVal(word, depth + 1);
        }*/

        Node* curNode = this;

        for (char c : word) {
            curNode = curNode->getChild(c);
            if (!curNode)
                return 0;
        }

        return curNode->index;
    }

    /*void print(int depth) {
        for (int i = 0; i < depth; i++) {
            cout << "  ";
        }

        cout << c << ": " << val << "\n";

        Node* n;
        for (int i = 0; i < 26; i++) {
            if ((n = childs[i])) {
                n->print(depth + 1);
            }
        }
    }*/
};

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int n;
    cin >> n;

    Node* tree = new Node('\0', 0, 0);
    // map<int, int> valToIndex{{0, 0}};

    string word;
    word.reserve(1e5 + 10);

    for (int i = 0; i < n; i++) {
        int val;
        cin >> word >> val;

        // valToIndex.insert({val, i+1});

        Node* branch = tree;
        Node* curChild;

        for (char c : word) {
            if (!(curChild = branch->getChild(c))) {
                curChild = new Node(c, val, i + 1);
                branch->putChild(c, curChild);
            } else if (curChild->val < val) {
                curChild->val = val;
                curChild->index = i + 1;
            }

            branch = curChild;
        }
    }

    cin >> n;

    for (int i = 0; i < n; i++) {
        cin >> word;

        printf("%d\n", tree->getVal(word, 0));
        // printf("%d\n", tree -> getVal(word, 0));
    }

    // freopen("out.txt", "w", stdout);

    // tree -> print(0);

    // cin >> n;

    return 0;
}
