#include "alu.hpp"

void simple_alu(int a, int b, int op, int *res) {
    // --------------------------------------------------------
    // HLS INTERFACE PRAGMAS
    // --------------------------------------------------------
    // Map the function return (ap_start, ap_done, etc.) to the AXI-Lite control block
    #pragma HLS INTERFACE s_axilite port=return bundle=CRTL_BUS

    // Map function arguments to AXI-Lite registers
    #pragma HLS INTERFACE s_axilite port=a      bundle=CRTL_BUS
    #pragma HLS INTERFACE s_axilite port=b      bundle=CRTL_BUS
    #pragma HLS INTERFACE s_axilite port=op     bundle=CRTL_BUS
    #pragma HLS INTERFACE s_axilite port=res    bundle=CRTL_BUS

    // --------------------------------------------------------
    // ALU LOGIC
    // --------------------------------------------------------
    int temp_result = 0;

    switch(op) {
        case OP_ADD:
            temp_result = a + b;
            break;
        case OP_SUB:
            temp_result = a - b;
            break;
        default:
            temp_result = 0; // Default case for safety
            break;
    }

    // Write result to the output pointer
    *res = temp_result;
}