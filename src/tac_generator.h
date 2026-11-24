#pragma once
#include "tac.h"
#include "ast.h"
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
// TACGenerator
//
// Performs a single-pass recursive walk of the AST and emits a flat list of
// Three-Address Code (TAC) instructions into a TACProgram.
//
// Key conventions
// ───────────────
//  • Temporaries   : t0, t1, t2, ...  (new one per sub-expression result)
//  • Labels        : L0, L1, L2, ...  (new pair per control-flow construct)
//  • While pattern :
//        L_start:
//        if NOT(cond) goto L_end
//        <body>
//        goto L_start
//        L_end:
//  • If pattern    :
//        if NOT(cond) goto L_end
//        <body>
//        L_end:
//  • Array read    :  t = a[i]   → ARRAY_READ t, a, i
//  • Array write   :  a[i] = v   → ARRAY_WRITE a, v, i
//  • mielo         :  syntactic sugar — handled identically to plain assign
// ─────────────────────────────────────────────────────────────────────────────
class TACGenerator {
public:
    TACGenerator() : tempCount_(0), labelCount_(0) {}

    // Walk the AST and return the generated TAC program.
    TACProgram generate(const std::string& sourceName,
                        const ProgramNode* program);

private:
    int tempCount_;
    int labelCount_;
    TACProgram prog_;

    // ── Name generators ───────────────────────────────────────────────────
    std::string newTemp()  { return "t" + std::to_string(tempCount_++);  }
    std::string newLabel() { return "L" + std::to_string(labelCount_++); }

    // ── Instruction emitters ──────────────────────────────────────────────
    void emit(const TACInstr& instr) { prog_.instructions.push_back(instr); }

    void emitAssign    (const std::string& dest, const std::string& src);
    void emitBinaryOp  (const std::string& dest, const std::string& l,
                        const std::string& op,   const std::string& r);
    void emitArrayRead (const std::string& dest, const std::string& arr,
                        const std::string& idx);
    void emitArrayWrite(const std::string& arr,  const std::string& val,
                        const std::string& idx);
    void emitLabel     (const std::string& lbl);
    void emitGoto      (const std::string& lbl);
    void emitIfGoto    (const std::string& l, const std::string& relop,
                        const std::string& r, const std::string& lbl);
    void emitPrint     (const std::string& val);

    // ── AST visitors ──────────────────────────────────────────────────────
    void genBlock     (const BlockNode*      block);
    void genStatement (const ASTNode*        stmt);
    void genAssignment(const AssignmentNode* node);
    void genWhile     (const WhileNode*      node);
    void genIf        (const IfNode*         node);
    void genPrint     (const PrintNode*      node);

    // Generates code for an expression and returns the name of the temp /
    // variable / literal that holds its result.
    std::string genExpr(const ASTNode* expr);

    // Returns the logical negation of a relational operator.
    // Used to convert "if (cond) body" → "if NOT(cond) goto end; body"
    static std::string negateRelop(const std::string& op);
};
