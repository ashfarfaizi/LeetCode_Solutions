/*
 * Approach: Keep freq[x] and a stack per frequency level. Pushing x bumps its
 * frequency f and pushes x onto level f (x stays on lower levels too). Pop
 * takes from the highest non-empty level, which is both the most frequent and,
 * within that level, the most recent; then decrement its frequency.
 * Time: O(1) per operation  Space: O(n)
 */
class FreqStack {
    unordered_map<int, int> freq;
    unordered_map<int, vector<int>> levels;
    int maxFreq = 0;
public:
    FreqStack() {}

    void push(int val) {
        int f = ++freq[val];
        maxFreq = max(maxFreq, f);
        levels[f].push_back(val);
    }

    int pop() {
        auto& top = levels[maxFreq];
        int val = top.back();
        top.pop_back();
        --freq[val];
        if (top.empty()) --maxFreq;
        return val;
    }
};
