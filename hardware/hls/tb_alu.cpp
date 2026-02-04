#include <iostream>
#include <vector>
#include "alu.hpp"

using namespace std;

// --------------------------------------------------------
// TESTBENCH UTILS
// --------------------------------------------------------
// Structure to hold test vectors
struct TestCase {
    int a;
    int b;
    int op;
    string name;
};

int main() {
    cout << "*******************************************" << endl;
    cout << "   STARTING HLS ALU C SIMULATION           " << endl;
    cout << "*******************************************" << endl;

    int res_hw = 0;   // Result from the HLS function
    int res_sw = 0;   // Expected result (Golden Reference)
    int fail_cnt = 0; // Error counter

    // Define a set of test vectors
    vector<TestCase> tests = {
        // A,   B,   OP,      Test Name
        {  10,   5,  OP_ADD, "Simple Addition"},
        {  20,  30,  OP_ADD, "Addition Accumulate"},
        {  50,  20,  OP_SUB, "Simple Subtraction"},
        {  10,  20,  OP_SUB, "Negative Result Sub"},
        {   0,   0,  OP_ADD, "Zero Addition"},
        { 100, 100,  OP_SUB, "Zero Result Sub"}
    };

    // ----------------------------------------------------
    // SIMULATION LOOP
    // ----------------------------------------------------
    for(size_t i = 0; i < tests.size(); i++) {
        int a = tests[i].a;
        int b = tests[i].b;
        int op = tests[i].op;
        
        // 1. Call the HLS Top-Level Function
        // This simulates the hardware execution
        simple_alu(a, b, op, &res_hw);

        // 2. Calculate Golden Reference (Software Logic)
        if (op == OP_ADD) {
            res_sw = a + b;
        } else if (op == OP_SUB) {
            res_sw = a - b;
        } else {
            res_sw = 0;
        }

        // 3. Verify Results
        cout << "Test " << i << " (" << tests[i].name << "): ";
        cout << "Op=" << (op == OP_ADD ? "ADD" : "SUB") << " | ";
        cout << "Inputs: " << a << ", " << b << " | ";
        
        if (res_hw != res_sw) {
            cout << "[FAIL]" << endl;
            cout << "    Expected: " << res_sw << endl;
            cout << "    Got:      " << res_hw << endl;
            fail_cnt++;
        } else {
            cout << "Result: " << res_hw << " [PASS]" << endl;
        }
    }

    cout << "-------------------------------------------" << endl;
    if (fail_cnt == 0) {
        cout << "   ALL TESTS PASSED" << endl;
        cout << "*******************************************" << endl;
        return 0; // Return 0 tells Vivado HLS the simulation succeeded
    } else {
        cout << "   SIMULATION FAILED: " << fail_cnt << " errors found." << endl;
        cout << "*******************************************" << endl;
        return 1; // Return non-zero halts the flow
    }
}