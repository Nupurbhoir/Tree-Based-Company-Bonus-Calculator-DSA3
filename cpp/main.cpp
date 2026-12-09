// Command-line front end.
//   ./bonus_calculator                 -> runs the built-in sample company
//   ./bonus_calculator company.txt     -> reads a hierarchy from a text file
//   ./bonus_calculator company.txt --check   -> also compares with brute force (N <= 24)
#include <iostream>

#include "bonus_calculator.hpp"

int main(int argc, char** argv) {
    try {
        std::vector<bonus::Employee> employees;
        bool check = false;
        std::string path;
        for (int i = 1; i < argc; ++i) {
            std::string a = argv[i];
            if (a == "--check") check = true;
            else path = a;
        }
        employees = path.empty() ? bonus::sampleCompany() : bonus::loadEmployees(path);
        bonus::BonusResult r = bonus::maxBonus(employees);
        std::cout << bonus::formatResult(employees, r);
        if (check) {
            if (employees.size() > 24) std::cout << "Brute-force check   : skipped (N > 24)\n";
            else std::cout << "Brute-force check   : " << bonus::bruteForce(employees) << "\n";
        }
        return 0;
    } catch (const bonus::HierarchyError& e) {
        std::cerr << "Invalid input: " << e.what() << "\n";
        return 1;
    }
}
