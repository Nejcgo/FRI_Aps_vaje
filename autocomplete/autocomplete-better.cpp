#include <cstdio>
#include <cstdlib>

using namespace std;

class Node {
    public:
    char c;
    int val;
    int index;
    Node* childs[26]{};

    Node(char c, int val, int index) {
        this->c = c;
        this->val = val;
        this->index = index;
    }

    Node* getChild(char c) {
        return childs[c - 'a'];
    }

    void putChild(char c, Node* child) {
        childs[c - 'a'] = child;
    }

    int getVal(char* word) {
        Node* curNode = this;

        for (int i = 0; word[i] != 0; i++) {
            char c = word[i];
            curNode = curNode->getChild(c);
            if (!curNode)
                return 0;
        }

        return curNode->index;
    }

    void print(int depth) {
        for (int i = 0; i < depth; i++) {
            printf("  ");
        }

        printf("%c: %d -> %d\n", c, val, index);

        Node* n;
        for (int i = 0; i < 26; i++) {
            if ((n = childs[i])) {
                n->print(depth + 1);
            }
        }
    }
};

int main() {
    int n;
    scanf("%d", &n);

    Node* tree = new Node('\0', 0, 0);
    // map<int, int> valToIndex{{0, 0}};

    char word[100005];

    for (int i = 0; i < n; i++) {
        int val;
        scanf("%s %d", word, &val);

        // valToIndex.insert({val, i+1});

        Node* branch = tree;

        for (int j = 0; word[j]; j++) {
            char c = word[j];
            Node*& curChild = branch->childs[c - 'a'];
            if (!curChild) {
                curChild = new Node(c, val, i + 1);
            } else if (curChild->val < val) {
                curChild->val = val;
                curChild->index = i + 1;
            }

            branch = curChild;
        }
    }

    // tree->print(0);

    scanf("%d", &n);

    for (int i = 0; i < n; i++) {
        scanf("%s", word);

        printf("%d\n", tree->getVal(word));
        // printf("%d\n", tree -> getVal(word, 0));
    }

    // freopen("out.txt", "w", stdout);

    // cin >> n;

    return 0;
}
