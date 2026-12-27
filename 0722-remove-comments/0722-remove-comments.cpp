/*
 * Approach: Scan characters across all lines with an "inside block comment"
 * flag. Outside a block, a line-comment opener drops the rest of the line
 * and a block opener enters a block; inside a block, the closing token
 * leaves it. Characters are buffered, and the buffer is flushed as a line
 * only when we are outside a block at end of line, so a block comment can
 * join pieces of two lines together.
 * Time: O(total characters)  Space: O(total characters)
 */
class Solution {
public:
    vector<string> removeComments(vector<string>& source) {
        vector<string> result;
        string buf;
        bool inBlock = false;
        for (const string& line : source) {
            size_t i = 0, n = line.size();
            while (i < n) {
                if (inBlock) {
                    if (i + 1 < n && line[i] == '*' && line[i + 1] == '/') {
                        inBlock = false;
                        i += 2;
                    } else {
                        ++i;
                    }
                } else if (i + 1 < n && line[i] == '/' && line[i + 1] == '*') {
                    inBlock = true;
                    i += 2;
                } else if (i + 1 < n && line[i] == '/' && line[i + 1] == '/') {
                    break;
                } else {
                    buf += line[i++];
                }
            }
            if (!inBlock && !buf.empty()) {
                result.push_back(buf);
                buf.clear();
            }
        }
        return result;
    }
};
