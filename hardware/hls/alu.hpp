#ifndef ALU_HPP
#define ALU_HPP

// Define operation codes
#define OP_ADD 0
#define OP_SUB 1

// Top-level function prototype
// a, b: operands
// op: operation selector
// res: result pointer (output)
void simple_alu(int a, int b, int op, int *res);

#endif