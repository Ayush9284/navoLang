#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <stdexcept>

// Use inline variables so there's a single instance across translation units (C++17+)
inline std::vector<std::function<void()>> __tests_funcs;
inline std::vector<std::string> __tests_names;

#define TEST(name) \
    void __testfn_##name(); \
    struct __reg_##name { __reg_##name(){ __tests_funcs.push_back(__testfn_##name); __tests_names.push_back(#name);} }; \
    static __reg_##name __reginst_##name; \
    void __testfn_##name()

#define REQUIRE(cond) do { if (!(cond)) { \
    std::string msg = std::string("Assertion failed: ") + #cond + " at " + __FILE__ + ":" + std::to_string(__LINE__); \
    throw std::runtime_error(msg); } } while(0)

inline int run_all_tests() {
    int passed = 0;
    int total = (int)__tests_funcs.size();
    for (size_t i = 0; i < __tests_funcs.size(); ++i) {
        const std::string &name = __tests_names[i];
        try {
            __tests_funcs[i]();
            std::cout << "[PASS] " << name << "\n";
            ++passed;
        } catch (std::exception &e) {
            std::cout << "[FAIL] " << name << " -> " << e.what() << "\n";
        } catch (...) {
            std::cout << "[FAIL] " << name << " -> unknown exception\n";
        }
    }
    std::cout << "Tests: " << passed << " / " << total << " passed.\n";
    return (passed == total) ? 0 : 1;
}
