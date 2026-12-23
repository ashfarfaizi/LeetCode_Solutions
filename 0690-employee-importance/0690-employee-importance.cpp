/*
 * Approach: Index every employee by id in a hash map, then run a DFS from
 * the requested id, adding each visited employee's importance and recursing
 * into their direct subordinates.
 *
 * Time:  O(n)  - each employee is looked up and visited once.
 * Space: O(n)  - the id map plus recursion depth in the worst case.
 */
/*
// Definition for Employee.
class Employee {
public:
    int id;
    int importance;
    vector<int> subordinates;
};
*/

class Solution {
public:
    int getImportance(vector<Employee*> employees, int id) {
        unordered_map<int, Employee*> byId;
        for (Employee* e : employees) byId[e->id] = e;
        return dfs(byId, id);
    }

private:
    int dfs(const unordered_map<int, Employee*>& byId, int id) {
        Employee* e = byId.at(id);
        int total = e->importance;
        for (int sub : e->subordinates) total += dfs(byId, sub);
        return total;
    }
};
