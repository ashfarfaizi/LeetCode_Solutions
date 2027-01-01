/*
 * Approach: Stack evaluation. Push operators, '(' and t/f values, skipping
 * commas. On ')', pop values until '(' while tracking whether any true / any
 * false was seen, pop the '(' and its operator, then push the result:
 * '!' negates, '&' is true iff no false, '|' is true iff any true.
 *
 * Time:  O(n)
 * Space: O(n)
 */
class Solution {
public:
    bool parseBoolExpr(string expression) {
        vector<char> st;
        for (char c : expression) {
            if (c == ',') continue;
            if (c != ')') { st.push_back(c); continue; }
            bool anyT = false, anyF = false;
            while (st.back() != '(') {
                if (st.back() == 't') anyT = true; else anyF = true;
                st.pop_back();
            }
            st.pop_back();               // '('
            char op = st.back(); st.pop_back();
            bool v;
            if (op == '!') v = anyF;     // single operand: !f == t
            else if (op == '&') v = !anyF;
            else v = anyT;
            st.push_back(v ? 't' : 'f');
        }
        return st.back() == 't';
    }
};
