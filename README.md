# Tree-Based Company Bonus Calculator

**Case Study 17 · Data Structures and Algorithm – III · B.Tech CSE (2024–28), Semester V**
ITM Skills University · School of Future Tech

**Student:** Nupur Vijay Bhoir  ·  **Roll No.:** 150096724180  ·  **Cohort:** Elon Musk

> A company hierarchy is a tree. Choose employees for a bonus so that **no manager and direct report are chosen together** and the **total bonus is as large as possible**.
> Solved exactly in **O(N) time and O(N) space** with **Tree DP (DFS + include/exclude states)** in C++17.

| Result | |
|---|---|
| Algorithm | Tree DP, two states per employee, iterative post-order DFS |
| Time / space | O(N) / O(N) |
| Tests | **24 / 24 pass**, including 500 random trees checked against brute force |
| Memory safety | Test suite is clean under AddressSanitizer + UndefinedBehaviorSanitizer |
| Largest run | 1,000,000 employees in 0.14 s (star), 0.16 s (chain), 0.68 s (random tree) |

---

## Contents
1. [The problem](#1-the-problem)
2. [The idea in 60 seconds](#2-the-idea-in-60-seconds)
3. [Worked example](#3-worked-example)
4. [Why not greedy or brute force?](#4-why-not-greedy-or-brute-force)
5. [How the program works](#5-how-the-program-works)
6. [Build and run](#6-build-and-run)
7. [Input format and output](#7-input-format-and-output)
8. [Testing](#8-testing)
9. [Complexity and performance](#9-complexity-and-performance)
10. [Interactive visualiser](#10-interactive-visualiser)
11. [Project structure](#11-project-structure)
12. [Limitations and extensions](#12-limitations-and-extensions)

---

## 1. The problem

Every employee has one manager (except the top manager), so the company is a **tree**. Each employee has a bonus value. We pick a group of employees so that:

* no **directly connected** manager–report pair is picked together, and
* the **sum of the picked bonuses is maximum**.

Model: employee = node, "reports to" = edge, bonus = weight of the node. The rule says the picked nodes form an **independent set**, so this is the **Maximum Weight Independent Set on a tree**. It is hard for general graphs, but a tree has no cycles, so Dynamic Programming solves it quickly.

## 2. The idea in 60 seconds

Give every employee **v** two numbers, calculated for the team made of v and everyone below v:

| Number | Meaning |
|---|---|
| **I(v)** (include) | best total bonus of v's team **if v gets the bonus** |
| **E(v)** (exclude) | best total bonus of v's team **if v does not get the bonus** |

```
I(v) = bonus(v) + sum of E(child)              // v chosen  -> every child must be skipped
E(v) = sum of max( I(child), E(child) )        // v skipped -> every child takes its better option
leaf :  I = bonus,  E = 0
answer = max( I(root), E(root) )               // several top managers (a forest): add the answers
```

Solve the small teams first (bottom-up), then combine. After that, walk **top-down** to find *who* is selected: skip an employee if the manager was selected, otherwise select when `I(v) > E(v)`.

![Program flow](images/program_flow.png)

## 3. Worked example

CEO(10) manages CTO(8) and CFO(7). CTO manages Dev1(6) and Dev2(5). CFO manages Accountant(9).

![Worked example tree](images/tree_example.png)

| Employee | Calculation | (I, E) |
|---|---|---|
| Dev1, Dev2, Accountant | leaves: I = own bonus, E = 0 | (6,0) (5,0) (9,0) |
| CTO | I = 8 + 0 + 0 = 8, E = 6 + 5 = 11 | (8, 11) |
| CFO | I = 7 + 0 = 7, E = 9 | (7, 9) |
| CEO | I = 10 + 11 + 9 = **30**, E = 11 + 9 = 20 | (30, 20) |

Top-down: CEO is chosen (30 > 20), so CTO and CFO are forced out; Dev1, Dev2 and Accountant are chosen.
**Answer: CEO + Dev1 + Dev2 + Accountant = 10 + 6 + 5 + 9 = 30.**

Other results produced by the program:

| Case | Max bonus | Selected |
|---|---|---|
| Startup, 12 people | 127 | Founder, Backend, Frontend, Mobile, Support, Logistics |
| Chain of 7 (5, 9, 4, 8, 3, 7, 6) | 24 | L2, L4, L6 |
| Boss(20) + 6 reports (6, 5, 4, 7, 3, 2) | 27 | all 6 reports |
| Boss(100) + reports (10, 20, 15, 30) | 100 | only the boss |
| Two separate divisions (forest) | 45 | 5 employees |

## 4. Why not greedy or brute force?

**Greedy** (take the biggest bonus first) is wrong:

![Greedy versus DP](images/greedy_vs_dp.png)

**Brute force** (try every group) is correct but needs 2^N checks — about 10^12 for just 40 employees (see the chart in [section 9](#9-complexity-and-performance)). It is used here only as a **test oracle** on small trees.

## 5. How the program works

1. **Read** the employees.
2. **Validate**: duplicate ID, unknown manager, own manager, cycle, negative bonus, malformed file, 64-bit overflow all give a clear error.
3. **Build** a list of direct reports for each employee (`vector<vector<int>>`).
4. **DFS bottom-up** with an explicit stack (no recursion) to compute I and E.
5. **Answer** = max(I, E) of each root.
6. **Reconstruct** the selected employees top-down.

The DFS is **iterative**, so a hierarchy a million levels deep cannot overflow the call stack.

Core of the DP (from `cpp/bonus_calculator.hpp`):

```cpp
while (!stack.empty()) {
    auto [v, done] = stack.back();  stack.pop_back();
    if (!done) {                                   // first visit: come back after the children
        stack.push_back({v, true});
        for (int c : children[v]) stack.push_back({c, false});
    } else {                                       // all children already solved
        long long withV = employees[v].bonus;      // I(v)
        long long withoutV = 0;                    // E(v)
        for (int c : children[v]) {
            withV    += exc[c];                    // v chosen  -> child skipped
            withoutV += std::max(inc[c], exc[c]);  // v skipped -> child is free
        }
        inc[v] = withV;  exc[v] = withoutV;
    }
}
```

## 6. Build and run

Requires a C++17 compiler (g++ or clang++). No other libraries.

```bash
cd cpp

# build and run the built-in sample company
g++ -std=c++17 -O2 -Wall -Wextra -o bonus_calculator main.cpp
./bonus_calculator

# run on your own file; --check also compares with brute force (N <= 24)
./bonus_calculator company.txt --check

# build and run the test suite
g++ -std=c++17 -O2 -Wall -Wextra -o test_bonus test_bonus.cpp
./test_bonus

# optional: tests under AddressSanitizer + UndefinedBehaviorSanitizer
g++ -std=c++17 -O1 -g -fsanitize=address,undefined -o test_san test_bonus.cpp && ./test_san
```

> The overflow check uses `__builtin_add_overflow` (GCC / Clang). With MSVC it must be replaced by a manual check.

## 7. Input format and output

**Input (`company.txt`)** — first line is N, then N lines `id name bonus manager`. Use `-` as manager for a top-level manager. Names contain no spaces.

```
6
1 CEO 10 -
2 CTO 8 1
3 CFO 7 1
4 Dev1 6 2
5 Dev2 5 2
6 Accountant 9 3
```

**Output**

```
Maximum total bonus : 30
Selected employees  :
  - CEO (id=1) bonus=10
  - Dev1 (id=4) bonus=6
  - Dev2 (id=5) bonus=5
  - Accountant (id=6) bonus=9
DP table (post-order):
  id    name            include  exclude
  4     Dev1                  6        0
  5     Dev2                  5        0
  2     CTO                   8       11
  6     Accountant            9        0
  3     CFO                   7        9
  1     CEO                  30       20
Brute-force check   : 30
```

Bad input prints a message and exits with code 1, for example
`Invalid input: Hierarchy contains a cycle (some employees are not reachable from a top-level manager)`.

## 8. Testing

**24 of 24 tests pass** in under a second. Every returned selection is also checked to contain **no manager–report pair** and to **add up to the reported total**.

| Group | What is tested |
|---|---|
| Normal (3) | sample company; selection valid; DP values of CEO, CTO, CFO |
| Boundary (10) | empty company; one employee; two employees (bigger report, tie); all bonuses 0; boss bigger than team and the reverse; bonuses of 10^18; non-contiguous IDs; forest |
| Invalid (6) | duplicate ID; unknown manager; own manager; cycle; cycle beside a valid tree; total above 64 bits |
| Brute force (1) | **500 random trees** (1–14 employees; random, chain, star shapes) must match the brute-force answer |
| Large (4) | chain of **1,000,000**; chain of 100,001 equal bonuses (answer ⌈N/2⌉); star of 200,000; random tree of 300,000 |

Tree shapes covered: **chain** (deepest), **star** (widest), **random**, **forest**, **single node**, **empty**.

## 9. Complexity and performance

| | Complexity | Reason |
|---|---|---|
| Time | **O(N)** | each employee and each of the N − 1 manager–report links is handled a constant number of times |
| Space | **O(N)** | list of reports, two DP numbers per employee, the stack |
| Brute force | O(2^N · N) | tries every group |

![Performance charts](images/performance.png)

Measured with g++ 13.3, `-O2`, Linux x86-64 (2 vCPUs), best of three runs:

| Shape | N = 1,000 | 10,000 | 100,000 | 1,000,000 |
|---|---|---|---|---|
| Star | 0.06 ms | 0.58 ms | 7.0 ms | 142 ms |
| Chain | 0.09 ms | 0.95 ms | 10.5 ms | 162 ms |
| Random | 0.12 ms | 1.57 ms | 31.6 ms | 683 ms |

Time per employee rises a little for big inputs because of CPU-cache effects, not extra work. Your machine will give different numbers.

## 10. Interactive visualiser

Open **`index.html`** in any browser (works offline, no libraries, black-and-white design).

![Visualiser](images/ui_visualiser.png)

* Edit the hierarchy; mistakes (duplicate ID, unknown manager, cycle, negative bonus) are flagged on the row.
* Step through the DP: Phase 1 solves each team bottom-up (I and E appear under each box), Phase 2 decides who is selected top-down.
* A side panel shows the real formula with real numbers at every step.
* 10 built-in examples, JSON import/export, and a stress test up to 1,000,000 employees.
* Shortcuts: **←** / **→** step, **Space** play or pause.

The page is a JavaScript port of the algorithm for demonstration; the graded, fully tested solution is the C++ code.

## 11. Project structure

```
.
├── README.md                          this file
├── index.html                         interactive visualiser (open in a browser)
├── images/                            diagrams and charts used in this README
├── cpp/
│   ├── bonus_calculator.hpp           the algorithm (header-only library)
│   ├── main.cpp                       command-line program
│   ├── test_bonus.cpp                 24 automated tests
│   └── company.txt                    sample input
├── Report_Case_Study_17.docx          6-page project report
└── Viva_Questions_Case_Study_17.docx  viva question bank with model answers
```

## 12. Limitations and extensions

* Works only on a **tree** (one manager each). Two managers per person makes it a general graph, which is NP-hard.
* Only **direct** manager–report pairs are blocked. Blocking grandchildren too needs a 3-state DP.
* "At most K employees" needs tables `I[v][k]` and `E[v][k]` (tree knapsack, O(N·K)).
* A budget limit is a tree knapsack as well.
* Totals must fit in 64 bits (about 9.2 × 10^18); larger totals are reported as an error.
* On ties the program returns one optimal answer, not all of them.

---

*References: Cormen et al., Introduction to Algorithms ("planning a company party" exercise); Dasgupta, Papadimitriou, Vazirani, Algorithms (independent sets in trees).*
# Tree-Based-Company-Bonus-Calculator-DSA3
