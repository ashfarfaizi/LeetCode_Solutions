/*
 * Approach: Keep, for every index, a history of (snap_id, value) pairs sorted
 * by snap_id, recording only changes. A set during the current snapshot
 * overwrites the last entry if it already belongs to that snapshot. get()
 * binary-searches for the last entry whose snap_id is <= the requested one.
 *
 * Time:  set O(1), snap O(1), get O(log k) where k is the index's history size
 * Space: O(length + number of set calls)
 */
class SnapshotArray {
    vector<vector<pair<int, int>>> history;
    int snapId = 0;

public:
    SnapshotArray(int length) : history(length, vector<pair<int, int>>{{0, 0}}) {}

    void set(int index, int val) {
        auto& h = history[index];
        if (h.back().first == snapId) h.back().second = val;
        else h.emplace_back(snapId, val);
    }

    int snap() { return snapId++; }

    int get(int index, int snap_id) {
        const auto& h = history[index];
        auto it = upper_bound(h.begin(), h.end(), make_pair(snap_id, INT_MAX));
        return prev(it)->second;
    }
};
