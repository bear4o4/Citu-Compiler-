#pragma once
#include <string>
#include <vector>

// ─────────────────────────────────────────────────────────────────────────────
// TACOp — the operation kind for each Three-Address Code instruction
// ─────────────────────────────────────────────────────────────────────────────
enum class TACOp {
    ASSIGN,       //  result  = arg1
    BINARY_OP,    //  result  = arg1  <op>  arg2
    ARRAY_READ,   //  result  = arg1[arg2]
    ARRAY_WRITE,  //  result[arg2] = arg1       (result = arrayName)
    LABEL,        //  result:
    GOTO,         //  goto result
    IF_GOTO,      //  if arg1 <op> arg2  goto result
    PRINT,        //  print arg1
};

inline std::string tacOpName(TACOp op) {
    switch (op) {
        case TACOp::ASSIGN:      return "ASSIGN";
        case TACOp::BINARY_OP:   return "BINARY_OP";
        case TACOp::ARRAY_READ:  return "ARRAY_READ";
        case TACOp::ARRAY_WRITE: return "ARRAY_WRITE";
        case TACOp::LABEL:       return "LABEL";
        case TACOp::GOTO:        return "GOTO";
        case TACOp::IF_GOTO:     return "IF_GOTO";
        case TACOp::PRINT:       return "PRINT";
        default:                 return "UNKNOWN";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// TACInstr — one Three-Address Code instruction
//
//  op          | result       | arg1        | arg2        | extra(op)
//  ────────────┼──────────────┼─────────────┼─────────────┼──────────
//  ASSIGN      | dest         | src         |             |
//  BINARY_OP   | dest         | left        | right       | operator(+,-,*,/)
//  ARRAY_READ  | dest         | arrayName   | index       |
//  ARRAY_WRITE | arrayName    | value       | index       |
//  LABEL       | labelName    |             |             |
//  GOTO        | labelName    |             |             |
//  IF_GOTO     | labelName    | lhs         | rhs         | relop(<,>,==,<=,>=,!=)
//  PRINT       |              | value       |             |
// ─────────────────────────────────────────────────────────────────────────────
struct TACInstr {
    TACOp       op;
    std::string result;   // destination / label name / array name
    std::string arg1;     // source / LHS of condition / value to store
    std::string arg2;     // RHS of condition / array index
    std::string extra;    // arithmetic operator OR relational operator
    int         srcLine = 0;   // source line (for readability; not used in output)
};

// ─────────────────────────────────────────────────────────────────────────────
// TACProgram — the flat instruction list produced for one source file
// ─────────────────────────────────────────────────────────────────────────────
struct TACProgram {
    std::string              source;      // base filename
    std::vector<TACInstr>    instructions;
};
