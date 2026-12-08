/*
 * Approach: level-order scan of the initial tree keeps a queue of nodes that
 * still have a free child slot (in BFS order). Inserting attaches the new node
 * to the front candidate, pops it once both children are filled, and pushes
 * the new node as a future parent.
 *
 * Time:  O(n) constructor, O(1) insert and get_root
 * Space: O(n)
 */
/**
 * Definition for a binary tree node.
 * struct TreeNode {
 *     int val;
 *     TreeNode *left;
 *     TreeNode *right;
 *     TreeNode() : val(0), left(nullptr), right(nullptr) {}
 *     TreeNode(int x) : val(x), left(nullptr), right(nullptr) {}
 *     TreeNode(int x, TreeNode *left, TreeNode *right) : val(x), left(left), right(right) {}
 * };
 */
class CBTInserter {
public:
    CBTInserter(TreeNode* root) : root_(root) {
        queue<TreeNode*> bfs;
        bfs.push(root);
        while (!bfs.empty()) {
            TreeNode* node = bfs.front();
            bfs.pop();
            if (node->left) bfs.push(node->left);
            if (node->right) bfs.push(node->right);
            if (!node->left || !node->right) open_.push_back(node);
        }
    }

    int insert(int val) {
        TreeNode* parent = open_.front();
        TreeNode* node = new TreeNode(val);
        if (!parent->left) {
            parent->left = node;
        } else {
            parent->right = node;
            open_.pop_front();
        }
        open_.push_back(node);
        return parent->val;
    }

    TreeNode* get_root() { return root_; }

private:
    TreeNode* root_;
    deque<TreeNode*> open_;
};

/**
 * Your CBTInserter object will be instantiated and called as such:
 * CBTInserter* obj = new CBTInserter(root);
 * int param_1 = obj->insert(val);
 * TreeNode* param_2 = obj->get_root();
 */
