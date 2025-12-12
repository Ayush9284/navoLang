// tests/main.cpp
#include "test_framework.h"
#include <iostream>

int main() {
    std::cout << "Registered tests: " << __tests_funcs.size() << "\n";
    return run_all_tests();
}
