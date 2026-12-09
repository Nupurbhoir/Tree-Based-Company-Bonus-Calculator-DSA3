// Test suite for the Tree-Based Company Bonus Calculator (no external libraries).
// Build: g++ -std=c++17 -O2 -Wall -Wextra -o test_bonus test_bonus.cpp && ./test_bonus
#include <chrono>
#include <functional>
#include <iostream>
#include <random>
#include <set>

#include "bonus_calculator.hpp"

using namespace bonus;

// ---------------------------------------------------------------- mini framework
struct TestCase { std::string name; std::function<void()> fn; };
static std::vector<TestCase>& registry() { static std::vector<TestCase> r; return r; }
struct Registrar { Registrar(const std::string& n, std::function<void()> f) { registry().push_back({n, std::move(f)}); } };
struct Failure { std::string msg; };

#define TEST(group, name)                                                     \
    static void group##_##name();                                             \
    static Registrar reg_##group##_##name(#group "." #name, group##_##name);  \
    static void group##_##name()
#define CHECK(cond) do { if (!(cond)) throw Failure{std::string("CHECK failed: ") + #cond + " (line " + std::to_string(__LINE__) + ")"}; } while (0)
#define CHECK_EQ(a, b) do { auto _a = (a); auto _b = (b); if (!(_a == _b)) throw Failure{std::string("CHECK_EQ failed: ") + #a + " == " + #b + " (got " + std::to_string(_a) + " vs " + std::to_string(_b) + ", line " + std::to_string(__LINE__) + ")"}; } while (0)
#define CHECK_THROWS(expr) do { bool _t = false; try { expr; } catch (const HierarchyError&) { _t = true; } if (!_t) throw Failure{std::string("expected HierarchyError: ") + #expr}; } while (0)

// ---------------------------------------------------------------- helpers
static bool isValid(const std::vector<Employee>& emps, const std::vector<i64>& selected) {
    std::set<i64> s(selected.begin(), selected.end());
    for (const auto& e : emps)
        if (e.managerId && s.count(e.id) && s.count(*e.managerId)) return false;
    return true;
}
static i64 totalOf(const std::vector<Employee>& emps, const std::vector<i64>& selected) {
    std::set<i64> s(selected.begin(), selected.end());
    i64 t = 0;
    for (const auto& e : emps) if (s.count(e.id)) t += e.bonus;
    return t;
}
enum class Shape { Random, Chain, Star };
static std::vector<Employee> randomTree(int n, std::mt19937_64& rng, Shape shape, i64 maxBonusValue = 100) {
    std::vector<Employee> v;
    v.reserve(n);
    for (int i = 0; i < n; ++i) {
        std::optional<i64> m;
        if (i > 0) {
            if (shape == Shape::Chain) m = i - 1;
            else if (shape == Shape::Star) m = 0;
            else m = static_cast<i64>(rng() % static_cast<unsigned long long>(i));
        }
        v.push_back({i, "E" + std::to_string(i), static_cast<i64>(rng() % (static_cast<unsigned long long>(maxBonusValue) + 1)), m});
    }
    return v;
}
static std::vector<i64> sorted(std::vector<i64> v) { std::sort(v.begin(), v.end()); return v; }

// ---------------------------------------------------------------- Normal cases
TEST(Normal, sample_company) {
    auto emps = sampleCompany();
    auto r = maxBonus(emps);
    CHECK_EQ(r.maxBonus, 30);
    CHECK(sorted(r.selectedIds) == (std::vector<i64>{1, 4, 5, 6}));
}
TEST(Normal, reconstruction_matches_value_and_is_valid) {
    auto emps = sampleCompany();
    auto r = maxBonus(emps);
    CHECK(isValid(emps, r.selectedIds));
    CHECK_EQ(totalOf(emps, r.selectedIds), r.maxBonus);
}
TEST(Normal, dp_states_of_root_and_children) {
    auto r = maxBonus(sampleCompany());   // positions: 0 CEO, 1 CTO, 2 CFO
    CHECK_EQ(r.include[1], 8);  CHECK_EQ(r.exclude[1], 11);   // CTO
    CHECK_EQ(r.include[2], 7);  CHECK_EQ(r.exclude[2], 9);    // CFO
    CHECK_EQ(r.include[0], 30); CHECK_EQ(r.exclude[0], 20);   // CEO
}

// ---------------------------------------------------------------- Edge cases
TEST(Edge, empty) {
    auto r = maxBonus({});
    CHECK_EQ(r.maxBonus, 0);
    CHECK(r.selectedIds.empty());
}
TEST(Edge, single_employee) {
    auto r = maxBonus({{7, "A", 7, std::nullopt}});
    CHECK_EQ(r.maxBonus, 7);
    CHECK(r.selectedIds == std::vector<i64>{7});
}
TEST(Edge, two_employees_picks_larger) {
    auto r = maxBonus({{1, "M", 5, std::nullopt}, {2, "R", 9, 1}});
    CHECK_EQ(r.maxBonus, 9);
    CHECK(r.selectedIds == std::vector<i64>{2});
}
TEST(Edge, two_employees_tie_still_valid) {
    std::vector<Employee> emps = {{1, "M", 5, std::nullopt}, {2, "R", 5, 1}};
    auto r = maxBonus(emps);
    CHECK_EQ(r.maxBonus, 5);
    CHECK(isValid(emps, r.selectedIds));
}
TEST(Edge, all_zero_bonuses) {
    std::mt19937_64 rng(1);
    CHECK_EQ(maxBonus(randomTree(20, rng, Shape::Random, 0)).maxBonus, 0);
}
TEST(Edge, manager_much_larger_than_team) {
    std::vector<Employee> emps = {{0, "Boss", 1000, std::nullopt}};
    for (int i = 1; i <= 5; ++i) emps.push_back({i, "R" + std::to_string(i), 1, 0});
    auto r = maxBonus(emps);
    CHECK_EQ(r.maxBonus, 1000);
    CHECK(r.selectedIds == std::vector<i64>{0});
}
TEST(Edge, team_much_larger_than_manager) {
    std::vector<Employee> emps = {{0, "Boss", 3, std::nullopt}};
    for (int i = 1; i <= 5; ++i) emps.push_back({i, "R" + std::to_string(i), 2, 0});
    auto r = maxBonus(emps);
    CHECK_EQ(r.maxBonus, 10);
    for (i64 id : r.selectedIds) CHECK(id != 0);
}
TEST(Edge, very_large_bonuses_no_overflow) {
    const i64 big = 1000000000000000000LL;   // 10^18; best of a 5-chain is three of them = 3*10^18 < 2^63
    std::vector<Employee> emps;
    for (int i = 0; i < 5; ++i) emps.push_back({i, "E", big, i == 0 ? std::nullopt : std::optional<i64>(i - 1)});
    CHECK_EQ(maxBonus(emps).maxBonus, 3 * big);
}
TEST(Edge, non_contiguous_ids) {
    std::vector<Employee> emps = {{1000, "CEO", 4, std::nullopt}, {7, "Dev", 6, 1000}, {42, "Ops", 1, 1000}};
    auto r = maxBonus(emps);
    CHECK_EQ(r.maxBonus, 7);
    CHECK(sorted(r.selectedIds) == (std::vector<i64>{7, 42}));
}
TEST(Edge, forest_two_roots) {
    std::vector<Employee> emps = {{1, "A", 5, std::nullopt}, {2, "B", 3, 1}, {3, "C", 4, std::nullopt}, {4, "D", 8, 3}};
    CHECK_EQ(maxBonus(emps).maxBonus, 13);
}

// ---------------------------------------------------------------- Invalid input
TEST(Invalid, duplicate_id) { CHECK_THROWS(maxBonus({{1, "A", 1, std::nullopt}, {1, "B", 1, std::nullopt}})); }
TEST(Invalid, unknown_manager) { CHECK_THROWS(maxBonus({{1, "A", 1, 99}})); }
TEST(Invalid, self_manager) { CHECK_THROWS(maxBonus({{1, "A", 1, 1}})); }
TEST(Invalid, cycle) { CHECK_THROWS(maxBonus({{1, "A", 1, 2}, {2, "B", 1, 1}})); }
TEST(Invalid, cycle_beside_valid_root) {
    CHECK_THROWS(maxBonus({{0, "R", 1, std::nullopt}, {1, "A", 1, 2}, {2, "B", 1, 1}}));
}
TEST(Invalid, total_overflow_is_detected) {
    const i64 huge = 9000000000000000000LL;   // two unrelated employees sum past 2^63
    CHECK_THROWS(maxBonus({{1, "A", huge, std::nullopt}, {2, "B", huge, std::nullopt}}));
}

// ---------------------------------------------------------------- Brute-force cross-check
TEST(BruteForce, random_small_trees) {
    std::mt19937_64 rng(2026);
    for (int trial = 0; trial < 500; ++trial) {
        int n = 1 + static_cast<int>(rng() % 14);
        Shape shape = static_cast<Shape>(rng() % 3);
        auto emps = randomTree(n, rng, shape);
        auto r = maxBonus(emps);
        CHECK_EQ(r.maxBonus, bruteForce(emps));
        CHECK(isValid(emps, r.selectedIds));
        CHECK_EQ(totalOf(emps, r.selectedIds), r.maxBonus);
    }
}

// ---------------------------------------------------------------- Large inputs
TEST(Large, chain_1M_no_stack_overflow) {
    std::mt19937_64 rng(5);
    auto emps = randomTree(1000000, rng, Shape::Chain);
    auto r = maxBonus(emps);
    CHECK(isValid(emps, r.selectedIds));
    CHECK_EQ(totalOf(emps, r.selectedIds), r.maxBonus);
}
TEST(Large, chain_all_ones_is_ceil_half) {
    const int n = 100001;
    std::vector<Employee> emps;
    for (int i = 0; i < n; ++i) emps.push_back({i, "E", 1, i == 0 ? std::nullopt : std::optional<i64>(i - 1)});
    CHECK_EQ(maxBonus(emps).maxBonus, (n + 1) / 2);
}
TEST(Large, star_200k) {
    std::mt19937_64 rng(6);
    auto emps = randomTree(200000, rng, Shape::Star);
    auto r = maxBonus(emps);
    CHECK(isValid(emps, r.selectedIds));
    CHECK_EQ(totalOf(emps, r.selectedIds), r.maxBonus);
}
TEST(Large, random_300k_is_fast) {
    std::mt19937_64 rng(7);
    auto emps = randomTree(300000, rng, Shape::Random);
    auto t0 = std::chrono::steady_clock::now();
    auto r = maxBonus(emps);
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    CHECK_EQ(totalOf(emps, r.selectedIds), r.maxBonus);
    CHECK(sec < 5.0);
}

// ---------------------------------------------------------------- runner
int main() {
    auto t0 = std::chrono::steady_clock::now();
    int failed = 0;
    for (auto& t : registry()) {
        try { t.fn(); std::cout << t.name << " ... ok\n"; }
        catch (const Failure& f) { ++failed; std::cout << t.name << " ... FAIL: " << f.msg << "\n"; }
        catch (const std::exception& e) { ++failed; std::cout << t.name << " ... ERROR: " << e.what() << "\n"; }
    }
    double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::cout << "\n----------------------------------------------------------------------\n"
              << "Ran " << registry().size() << " tests in " << std::fixed << std::setprecision(3) << sec << "s\n\n"
              << (failed ? "FAILED (failures=" + std::to_string(failed) + ")" : std::string("OK")) << "\n";
    return failed ? 1 : 0;
}
