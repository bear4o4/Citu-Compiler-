#pragma once
#include "tac.h"
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
// OptimizationStats — counts how many times each optimization fired
// ─────────────────────────────────────────────────────────────────────────────
struct OptimizationStats {
    int constantFolds          = 0;
    int algebraicSimplifications = 0;
    int copyPropagations       = 0;
    int commonSubexprElims     = 0;
    int tempCoalesces          = 0;
    int deadCodeElims          = 0;
    int controlFlowCleanups    = 0;
    int passesRun              = 0;

    int totalOptimizations() const {
        return constantFolds + algebraicSimplifications + copyPropagations
             + commonSubexprElims + tempCoalesces + deadCodeElims
             + controlFlowCleanups;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
// TACOptimizer — Phase 4 (Part 2): Code Gen 2 (Slightly Optimized)
//
// Transforms a 1-to-1 TACProgram into a slightly optimized TACProgram by
// running local & peephole optimization passes to a fixed point:
//   1. Constant Folding & Algebraic Simplification
//   2. Local Copy Propagation (within basic blocks)
//   3. Local Common Subexpression Elimination (CSE, incl. array reads)
//   4. Temporary Coalescing (e.g. t0 = a[0]; max = t0  -->  max = a[0])
//   5. Dead Code & Control-Flow Cleanup (unused temps, self-assigns,
//      unreachable code after goto, redundant goto-next, unused labels)
//   6. Temporary Renumbering (compact t0, t1, ... without gaps)
// ─────────────────────────────────────────────────────────────────────────────
class TACOptimizer {
public:
    TACProgram optimize(const TACProgram& input, OptimizationStats* statsOut = nullptr);

private:
    static bool isTemp(const std::string& name);
    static bool isIntLiteral(const std::string& s, long long& outVal);

    bool foldConstantsAndAlgebra(std::vector<TACInstr>& instrs, OptimizationStats& stats);
    bool propagateCopies(std::vector<TACInstr>& instrs, OptimizationStats& stats);
    bool eliminateCommonSubexprs(std::vector<TACInstr>& instrs, OptimizationStats& stats);
    bool coalesceTemps(std::vector<TACInstr>& instrs, OptimizationStats& stats);
    bool eliminateDeadAndCleanup(std::vector<TACInstr>& instrs, OptimizationStats& stats);
    void renumberTemps(std::vector<TACInstr>& instrs);
};
