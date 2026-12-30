/*
 * Approach: Trie where every node stores the sum of values of all keys that
 * pass through it, plus a hash map of current key values. On insert, apply
 * only the delta (new - old value) along the key's path so overwriting a key
 * works. sum(prefix) is the stored total at the prefix's node.
 * Time: O(L) per insert and sum, Space: O(total key length)
 */
class MapSum {
public:
    MapSum() : nodes(1) {}

    void insert(string key, int val) {
        int delta = val - values[key];
        values[key] = val;
        int cur = 0;
        nodes[cur].sum += delta;
        for (char ch : key) {
            int c = ch - 'a';
            if (nodes[cur].next[c] == 0) {
                nodes[cur].next[c] = nodes.size();
                nodes.emplace_back();
            }
            cur = nodes[cur].next[c];
            nodes[cur].sum += delta;
        }
    }

    int sum(string prefix) {
        int cur = 0;
        for (char ch : prefix) {
            cur = nodes[cur].next[ch - 'a'];
            if (cur == 0) return 0;
        }
        return nodes[cur].sum;
    }

private:
    struct Node {
        int next[26] = {};
        int sum = 0;
    };
    vector<Node> nodes;
    unordered_map<string, int> values;
};

/**
 * Your MapSum object will be instantiated and called as such:
 * MapSum* obj = new MapSum();
 * obj->insert(key,val);
 * int param_2 = obj->sum(prefix);
 */
