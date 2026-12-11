/*
 * Approach: Sliding window with a queue. Pings arrive in increasing order, so
 * push each new time and drop times older than t - 3000 from the front; the
 * queue size is the answer.
 *
 * Time:  O(1) amortized per ping
 * Space: O(w), where w is the number of pings inside the 3000 ms window
 */
class RecentCounter {
    queue<int> window;
public:
    RecentCounter() {}

    int ping(int t) {
        window.push(t);
        while (window.front() < t - 3000) window.pop();
        return (int)window.size();
    }
};
