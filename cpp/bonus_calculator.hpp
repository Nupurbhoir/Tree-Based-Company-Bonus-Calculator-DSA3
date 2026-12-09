// ============================================================================
// Case Study 17: Tree-Based Company Bonus Calculator
// Data Structures and Algorithm - III (B.Tech CSE 2024-28, Semester V)
//
// Problem : A company hierarchy is a tree (manager -> direct reports). Select
//           employees for a bonus so that no directly connected manager-report
//           pair is selected together, maximising the total bonus value.
//           (Maximum Weight Independent Set on a tree.)
//
// DP states for every employee v (over the subtree rooted at v):
//     include[v] : best total bonus in subtree(v) when v IS selected
//     exclude[v] : best total bonus in subtree(v) when v is NOT selected
// Transitions:
//     include[v] = bonus[v] + sum( exclude[c]                    for c in children(v) )
//     exclude[v] =            sum( max(include[c], exclude[c])   for c in children(v) )
// Answer = max(include[root], exclude[root]); for a forest, the sum over roots.
//
// Traversal is an iterative DFS (explicit stack), so a hierarchy that is a
// million levels deep cannot overflow the call stack. Time O(N), space O(N).
// ============================================================================
#ifndef BONUS_CALCULATOR_HPP
#define BONUS_CALCULATOR_HPP

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace bonus {

using i64 = long long;

// Thrown when the input is not a valid company hierarchy.
struct HierarchyError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct Employee {
    i64 id;                         // unique identifier
    std::string name;
    i64 bonus;                      // bonus value (e.g. in paise); must be >= 0
    std::optional<i64> managerId;   // empty for a top-level manager
};

struct BonusResult {
    i64 maxBonus = 0;               // optimal total bonus
    std::vector<i64> selectedIds;   // ids of the selected employees
    std::vector<i64> include;       // DP table, indexed by position in the input
    std::vector<i64> exclude;       // DP table, indexed by position in the input
    std::vector<int> order;         // positions in the order the DP states were computed
};

struct Tree {
    std::vector<std::vector<int>> children;  // children[v] = positions of v's direct reports
    std::vector<int> roots;                  // positions of top-level managers
};

// Overflow-safe addition: the total must fit in 64 bits.
inline i64 addChecked(i64 a, i64 b) {
    i64 r;
    if (__builtin_add_overflow(a, b, &r))
        throw HierarchyError("Total bonus exceeds the 64-bit range");
    return r;
}

// ----------------------------------------------------------------------------
// Validate the input and build the adjacency list (O(N) expected time).
// ----------------------------------------------------------------------------
inline Tree buildTree(const std::vector<Employee>& employees) {
    const int n = static_cast<int>(employees.size());
    std::unordered_map<i64, int> index;
    index.reserve(static_cast<size_t>(n) * 2);
    for (int i = 0; i < n; ++i) {
        if (!index.emplace(employees[i].id, i).second)
            throw HierarchyError("Duplicate employee id: " + std::to_string(employees[i].id));
    }

    Tree t;
    t.children.assign(n, {});
    for (int i = 0; i < n; ++i) {
        const Employee& e = employees[i];
        if (!e.managerId) {
            t.roots.push_back(i);
            continue;
        }
        auto it = index.find(*e.managerId);
        if (it == index.end())
            throw HierarchyError("Employee " + std::to_string(e.id) + " reports to unknown manager " +
                                 std::to_string(*e.managerId));
        if (it->second == i)
            throw HierarchyError("Employee " + std::to_string(e.id) + " cannot be their own manager");
        t.children[it->second].push_back(i);
    }

    // Cycle check: every employee must be reachable from some top-level manager.
    int seen = 0;
    std::vector<int> stack(t.roots.begin(), t.roots.end());
    while (!stack.empty()) {
        int v = stack.back();
        stack.pop_back();
        ++seen;
        for (int c : t.children[v]) stack.push_back(c);
    }
    if (seen != n)
        throw HierarchyError(
            "Hierarchy contains a cycle (some employees are not reachable from a top-level manager)");
    return t;
}

// ----------------------------------------------------------------------------
// The algorithm: bottom-up DP (iterative post-order DFS) + top-down
// reconstruction. O(N) time, O(N) space.
// ----------------------------------------------------------------------------
inline BonusResult maxBonus(const std::vector<Employee>& employees) {
    const int n = static_cast<int>(employees.size());
    BonusResult res;
    if (n == 0) return res;

    const Tree t = buildTree(employees);
    std::vector<i64> inc(n, 0), exc(n, 0);
    res.order.reserve(n);

    // Iterative post-order DFS. Each stack entry is (node, visited-flag).
    std::vector<std::pair<int, bool>> stack;
    stack.reserve(n + 1);
    for (int k = static_cast<int>(t.roots.size()) - 1; k >= 0; --k) stack.push_back({t.roots[k], false});
    while (!stack.empty()) {
        auto [v, done] = stack.back();
        stack.pop_back();
        if (!done) {
            stack.push_back({v, true});                       // come back after the children
            for (int k = static_cast<int>(t.children[v].size()) - 1; k >= 0; --k)
                stack.push_back({t.children[v][k], false});
        } else {                                               // all children are solved
            i64 withV = employees[v].bonus;                    // include[v]
            i64 withoutV = 0;                                  // exclude[v]
            for (int c : t.children[v]) {
                withV = addChecked(withV, exc[c]);             // v chosen  -> child must be skipped
                withoutV = addChecked(withoutV, std::max(inc[c], exc[c]));  // v skipped -> child is free
            }
            inc[v] = withV;
            exc[v] = withoutV;
            res.order.push_back(v);
        }
    }

    // Reconstruction (top-down). parentChosen tells whether the manager was picked.
    std::vector<char> chosen(n, 0);
    std::vector<std::pair<int, bool>> work;
    work.reserve(n + 1);
    for (int r : t.roots) work.push_back({r, false});
    while (!work.empty()) {
        auto [v, parentChosen] = work.back();
        work.pop_back();
        bool take = !parentChosen && inc[v] > exc[v];
        chosen[v] = take;
        for (int c : t.children[v]) work.push_back({c, take});
    }

    for (int r : t.roots) res.maxBonus = addChecked(res.maxBonus, std::max(inc[r], exc[r]));
    for (int i = 0; i < n; ++i)
        if (chosen[i]) res.selectedIds.push_back(employees[i].id);
    res.include = std::move(inc);
    res.exclude = std::move(exc);
    return res;
}

// ----------------------------------------------------------------------------
// Exhaustive reference solution, used only by the tests (n <= ~24).
// ----------------------------------------------------------------------------
inline i64 bruteForce(const std::vector<Employee>& employees) {
    const int n = static_cast<int>(employees.size());
    std::unordered_map<i64, int> index;
    for (int i = 0; i < n; ++i) index[employees[i].id] = i;
    std::vector<std::pair<int, int>> edges;
    for (int i = 0; i < n; ++i)
        if (employees[i].managerId) edges.push_back({i, index.at(*employees[i].managerId)});
    i64 best = 0;
    for (unsigned long long mask = 0; mask < (1ULL << n); ++mask) {
        bool ok = true;
        for (auto [a, b] : edges)
            if (((mask >> a) & 1ULL) && ((mask >> b) & 1ULL)) { ok = false; break; }
        if (!ok) continue;
        i64 sum = 0;
        for (int i = 0; i < n; ++i)
            if ((mask >> i) & 1ULL) sum += employees[i].bonus;
        best = std::max(best, sum);
    }
    return best;
}

// ----------------------------------------------------------------------------
// I/O helpers.  Text format:   N
//                              id name bonus manager      (N lines; manager is "-" for none)
// ----------------------------------------------------------------------------
inline std::vector<Employee> loadEmployees(const std::string& path) {
    std::ifstream in(path);
    if (!in) throw HierarchyError("Cannot open file: " + path);
    long long n;
    if (!(in >> n) || n < 0) throw HierarchyError("First line must be the number of employees");
    std::vector<Employee> out;
    for (long long i = 0; i < n; ++i) {
        Employee e;
        std::string mgr;
        if (!(in >> e.id >> e.name >> e.bonus >> mgr))
            throw HierarchyError("Malformed employee record on line " + std::to_string(i + 2));
        if (e.bonus < 0) throw HierarchyError("Negative bonus for " + std::to_string(e.id));
        if (mgr != "-") e.managerId = std::stoll(mgr);
        out.push_back(std::move(e));
    }
    return out;
}

inline std::string formatResult(const std::vector<Employee>& employees, const BonusResult& r) {
    std::ostringstream os;
    os << "Maximum total bonus : " << r.maxBonus << "\nSelected employees  :\n";
    if (r.selectedIds.empty()) os << "  (none)\n";
    std::unordered_map<i64, int> pos;
    for (int i = 0; i < static_cast<int>(employees.size()); ++i) pos[employees[i].id] = i;
    for (i64 id : r.selectedIds) {
        const Employee& e = employees[pos[id]];
        os << "  - " << e.name << " (id=" << e.id << ") bonus=" << e.bonus << "\n";
    }
    os << "DP table (post-order):\n  " << std::left << std::setw(6) << "id" << std::setw(14) << "name"
       << std::right << std::setw(9) << "include" << std::setw(9) << "exclude" << "\n";
    for (int v : r.order)
        os << "  " << std::left << std::setw(6) << employees[v].id << std::setw(14) << employees[v].name
           << std::right << std::setw(9) << r.include[v] << std::setw(9) << r.exclude[v] << "\n";
    return os.str();
}

// CEO(10) -> CTO(8), CFO(7); CTO -> Dev1(6), Dev2(5); CFO -> Accountant(9)
inline std::vector<Employee> sampleCompany() {
    return {{1, "CEO", 10, std::nullopt}, {2, "CTO", 8, 1},        {3, "CFO", 7, 1},
            {4, "Dev1", 6, 2},            {5, "Dev2", 5, 2},       {6, "Accountant", 9, 3}};
}

}  // namespace bonus
#endif  // BONUS_CALCULATOR_HPP
