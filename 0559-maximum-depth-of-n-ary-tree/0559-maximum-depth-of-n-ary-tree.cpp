#include <bits/stdc++.h>
using namespace std;


class Solution {
public:
    int maxDepth(Node* root) {
        if (!root) {
            return 0;
        }

        int deepest = 0;
        stack<pair<Node*, int>> dfsStack;
        dfsStack.push({root, 1});

        while (!dfsStack.empty()) {
            auto [curr, currentDepth] = dfsStack.top();
            dfsStack.pop();

            if (curr->children.empty()) {
                deepest = max(deepest, currentDepth);
            } else {
                for (Node* child : curr->children) {
                    if (child) {
                        dfsStack.push({child, currentDepth + 1});
                    }
                }
            }
        }

        return deepest;
    }
};
