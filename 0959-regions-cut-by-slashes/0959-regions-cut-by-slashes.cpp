/*
 * Approach: Split every cell into 4 triangles (0=top, 1=right, 2=bottom,
 * 3=left) and union them with a disjoint-set:
 *   ' '  -> join all four triangles
 *   '/'  -> join top+left and right+bottom
 *   '\\' -> join top+right and bottom+left
 * Then join each cell's right triangle with the left triangle of the cell to
 * its right, and its bottom triangle with the top triangle of the cell below.
 * The answer is the number of disjoint sets.
 *
 * Time:  O(n^2 * alpha(n^2))
 * Space: O(n^2)
 */
class Solution {
public:
    int regionsBySlashes(vector<string>& grid) {
        int n = grid.size();
        parent.resize(4 * n * n);
        iota(parent.begin(), parent.end(), 0);
        components = 4 * n * n;

        for (int r = 0; r < n; ++r) {
            for (int c = 0; c < n; ++c) {
                int base = 4 * (r * n + c);
                char ch = grid[r][c];
                if (ch == ' ') {
                    unite(base + 0, base + 1);
                    unite(base + 1, base + 2);
                    unite(base + 2, base + 3);
                } else if (ch == '/') {
                    unite(base + 0, base + 3);
                    unite(base + 1, base + 2);
                } else {
                    unite(base + 0, base + 1);
                    unite(base + 2, base + 3);
                }
                if (c + 1 < n) unite(base + 1, 4 * (r * n + c + 1) + 3);
                if (r + 1 < n) unite(base + 2, 4 * ((r + 1) * n + c) + 0);
            }
        }
        return components;
    }

private:
    vector<int> parent;
    int components = 0;

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a != b) {
            parent[a] = b;
            --components;
        }
    }
};
