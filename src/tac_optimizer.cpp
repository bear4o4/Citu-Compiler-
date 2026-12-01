#include "tac_optimizer.h"
#include <cctype>
#include <map>
#include <tuple>
#include <unordered_map>
#include <unordered_set>

// ─────────────────────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────────────────────

bool TACOptimizer::isTemp(const std::string& name) {
    if (name.size() < 2 || name[0] != 't') return false;
    for (size_t i = 1; i < name.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(name[i]))) return false;
    }
    return true;
}

bool TACOptimizer::isIntLiteral(const std::string& s, long long& outVal) {
    if (s.empty()) return false;
    size_t idx = 0;
    if (s[0] == '-' || s[0] == '+') {
        if (s.size() == 1) return false;
        idx = 1;
    }
    for (size_t i = idx; i < s.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    try {
        size_t parsed = 0;
        outVal = std::stoll(s, &parsed);
        return parsed == s.size();
    } catch (...) {
        return false;
    }
}

static bool evalBinaryInt(long long l, const std::string& op, long long r, long long& out) {
    if (op == "+") { out = l + r; return true; }
    if (op == "-") { out = l - r; return true; }
    if (op == "*") { out = l * r; return true; }
    if (op == "/") {
        if (r == 0) return false;   // preserve div-by-zero behavior
        out = l / r;
        return true;
    }
    return false;
}

static bool evalRelopInt(long long l, const std::string& op, long long r, bool& out) {
    if (op == "<")  { out = (l <  r); return true; }
    if (op == ">")  { out = (l >  r); return true; }
    if (op == "==") { out = (l == r); return true; }
    if (op == "!=") { out = (l != r); return true; }
    if (op == "<=") { out = (l <= r); return true; }
    if (op == ">=") { out = (l >= r); return true; }
    return false;
}

static int countReads(const std::vector<TACInstr>& instrs, const std::string& name) {
    int count = 0;
    for (const auto& ins : instrs) {
        switch (ins.op) {
            case TACOp::ASSIGN:
                if (ins.arg1 == name) ++count;
                break;
            case TACOp::BINARY_OP:
                if (ins.arg1 == name) ++count;
                if (ins.arg2 == name) ++count;
                break;
            case TACOp::ARRAY_READ:
                if (ins.arg1 == name) ++count;
                if (ins.arg2 == name) ++count;
                break;
            case TACOp::ARRAY_WRITE:
                if (ins.arg1 == name) ++count;
                if (ins.arg2 == name) ++count;
                break;
            case TACOp::IF_GOTO:
                if (ins.arg1 == name) ++count;
                if (ins.arg2 == name) ++count;
                break;
            case TACOp::PRINT:
                if (ins.arg1 == name) ++count;
                break;
            case TACOp::LABEL:
            case TACOp::GOTO:
                break;
        }
    }
    return count;
}

// ─────────────────────────────────────────────────────────────────────────────
// optimize() — fixed-point loop over local & peephole passes
// ─────────────────────────────────────────────────────────────────────────────
TACProgram TACOptimizer::optimize(const TACProgram& input, OptimizationStats* statsOut) {
    TACProgram out;
    out.source = input.source;
    out.instructions = input.instructions;

    OptimizationStats stats;
    constexpr int MAX_PASSES = 10;

    for (int pass = 0; pass < MAX_PASSES; ++pass) {
        bool changed = false;
        changed |= foldConstantsAndAlgebra(out.instructions, stats);
        changed |= propagateCopies(out.instructions, stats);
        changed |= eliminateCommonSubexprs(out.instructions, stats);
        changed |= coalesceTemps(out.instructions, stats);
        changed |= eliminateDeadAndCleanup(out.instructions, stats);
        ++stats.passesRun;
        if (!changed) break;
    }

    renumberTemps(out.instructions);

    if (statsOut) *statsOut = stats;
    return out;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 1: Constant Folding & Algebraic Simplification
// ─────────────────────────────────────────────────────────────────────────────
bool TACOptimizer::foldConstantsAndAlgebra(std::vector<TACInstr>& instrs,
                                           OptimizationStats& stats) {
    bool changed = false;
    std::vector<TACInstr> next;
    next.reserve(instrs.size());

    for (const auto& ins : instrs) {
        if (ins.op == TACOp::BINARY_OP) {
            long long lval = 0, rval = 0, res = 0;
            bool lConst = isIntLiteral(ins.arg1, lval);
            bool rConst = isIntLiteral(ins.arg2, rval);

            // Constant folding: both operands are integer literals
            if (lConst && rConst && evalBinaryInt(lval, ins.extra, rval, res)) {
                next.push_back({ TACOp::ASSIGN, ins.result, std::to_string(res), "", "", ins.srcLine });
                ++stats.constantFolds;
                changed = true;
                continue;
            }

            // Algebraic identities
            if (ins.extra == "+") {
                if (rConst && rval == 0) {
                    next.push_back({ TACOp::ASSIGN, ins.result, ins.arg1, "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
                if (lConst && lval == 0) {
                    next.push_back({ TACOp::ASSIGN, ins.result, ins.arg2, "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
            } else if (ins.extra == "-") {
                if (rConst && rval == 0) {
                    next.push_back({ TACOp::ASSIGN, ins.result, ins.arg1, "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
                if (ins.arg1 == ins.arg2) {
                    next.push_back({ TACOp::ASSIGN, ins.result, "0", "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
            } else if (ins.extra == "*") {
                if ((rConst && rval == 0) || (lConst && lval == 0)) {
                    next.push_back({ TACOp::ASSIGN, ins.result, "0", "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
                if (rConst && rval == 1) {
                    next.push_back({ TACOp::ASSIGN, ins.result, ins.arg1, "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
                if (lConst && lval == 1) {
                    next.push_back({ TACOp::ASSIGN, ins.result, ins.arg2, "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
            } else if (ins.extra == "/") {
                if (rConst && rval == 1) {
                    next.push_back({ TACOp::ASSIGN, ins.result, ins.arg1, "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
                if (lConst && lval == 0 && rConst && rval != 0) {
                    next.push_back({ TACOp::ASSIGN, ins.result, "0", "", "", ins.srcLine });
                    ++stats.algebraicSimplifications; changed = true; continue;
                }
            }
        } else if (ins.op == TACOp::IF_GOTO) {
            long long lval = 0, rval = 0;
            bool condVal = false;
            if (isIntLiteral(ins.arg1, lval) && isIntLiteral(ins.arg2, rval)
                && evalRelopInt(lval, ins.extra, rval, condVal)) {
                ++stats.constantFolds;
                changed = true;
                if (condVal) {
                    next.push_back({ TACOp::GOTO, ins.result, "", "", "", ins.srcLine });
                }
                // If false, branch is never taken — omit instruction
                continue;
            }
        }

        next.push_back(ins);
    }

    instrs = std::move(next);
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 2: Local Copy Propagation
// ─────────────────────────────────────────────────────────────────────────────
bool TACOptimizer::propagateCopies(std::vector<TACInstr>& instrs,
                                   OptimizationStats& stats) {
    bool changed = false;
    std::unordered_map<std::string, std::string> copies;

    auto resolve = [&](std::string& operand) {
        auto it = copies.find(operand);
        if (it != copies.end() && it->second != operand) {
            operand = it->second;
            ++stats.copyPropagations;
            changed = true;
        }
    };

    auto invalidate = [&](const std::string& written) {
        copies.erase(written);
        for (auto it = copies.begin(); it != copies.end(); ) {
            if (it->second == written) it = copies.erase(it);
            else ++it;
        }
    };

    for (auto& ins : instrs) {
        switch (ins.op) {
            case TACOp::LABEL:
            case TACOp::GOTO:
                copies.clear();
                break;

            case TACOp::ASSIGN:
                resolve(ins.arg1);
                invalidate(ins.result);
                if (ins.result != ins.arg1) {
                    copies[ins.result] = ins.arg1;
                }
                break;

            case TACOp::BINARY_OP:
                resolve(ins.arg1);
                resolve(ins.arg2);
                invalidate(ins.result);
                break;

            case TACOp::ARRAY_READ:
                resolve(ins.arg2);
                invalidate(ins.result);
                break;

            case TACOp::ARRAY_WRITE:
                resolve(ins.arg1);
                resolve(ins.arg2);
                break;

            case TACOp::IF_GOTO:
                resolve(ins.arg1);
                resolve(ins.arg2);
                break;

            case TACOp::PRINT:
                resolve(ins.arg1);
                break;
        }
    }

    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 3: Local Common Subexpression Elimination (CSE)
// ─────────────────────────────────────────────────────────────────────────────
bool TACOptimizer::eliminateCommonSubexprs(std::vector<TACInstr>& instrs,
                                           OptimizationStats& stats) {
    bool changed = false;

    using ExprKey = std::tuple<std::string, std::string, std::string>; // (op, arg1, arg2)
    using ArrKey  = std::pair<std::string, std::string>;               // (arrayName, index)

    std::map<ExprKey, std::string> availExpr;
    std::map<ArrKey,  std::string> availArr;

    auto invalidateVar = [&](const std::string& var) {
        for (auto it = availExpr.begin(); it != availExpr.end(); ) {
            const auto& [op, l, r] = it->first;
            if (it->second == var || l == var || r == var) it = availExpr.erase(it);
            else ++it;
        }
        for (auto it = availArr.begin(); it != availArr.end(); ) {
            const auto& [arr, idx] = it->first;
            if (it->second == var || idx == var) it = availArr.erase(it);
            else ++it;
        }
    };

    for (auto& ins : instrs) {
        switch (ins.op) {
            case TACOp::LABEL:
            case TACOp::GOTO:
                availExpr.clear();
                availArr.clear();
                break;

            case TACOp::ASSIGN:
                invalidateVar(ins.result);
                break;

            case TACOp::BINARY_OP: {
                ExprKey key{ ins.extra, ins.arg1, ins.arg2 };
                auto it = availExpr.find(key);
                if (it != availExpr.end()) {
                    std::string cached = it->second;
                    invalidateVar(ins.result);
                    ins = { TACOp::ASSIGN, ins.result, cached, "", "", ins.srcLine };
                    ++stats.commonSubexprElims;
                    changed = true;
                } else {
                    invalidateVar(ins.result);
                    if (ins.result != ins.arg1 && ins.result != ins.arg2) {
                        availExpr[key] = ins.result;
                    }
                }
                break;
            }

            case TACOp::ARRAY_READ: {
                ArrKey key{ ins.arg1, ins.arg2 };
                auto it = availArr.find(key);
                if (it != availArr.end()) {
                    std::string cached = it->second;
                    invalidateVar(ins.result);
                    ins = { TACOp::ASSIGN, ins.result, cached, "", "", ins.srcLine };
                    ++stats.commonSubexprElims;
                    changed = true;
                } else {
                    invalidateVar(ins.result);
                    if (ins.result != ins.arg2) {
                        availArr[key] = ins.result;
                    }
                }
                break;
            }

            case TACOp::ARRAY_WRITE:
                // Conservative invalidation of all reads from the written array
                for (auto it = availArr.begin(); it != availArr.end(); ) {
                    if (it->first.first == ins.result) it = availArr.erase(it);
                    else ++it;
                }
                break;

            case TACOp::IF_GOTO:
            case TACOp::PRINT:
                // Control-flow fall-through preserves available expressions
                break;
        }
    }

    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 4: Temporary Coalescing (Peephole)
//   Folds:
//     t0 = a[0]   ; max = t0    -->   max = a[0]
//     t3 = i + 1  ; i   = t3    -->   i   = i + 1
//     t4 = x      ; y   = t4    -->   y   = x
//   whenever t_k is a temporary whose sole read in the program is instr[i+1].
// ─────────────────────────────────────────────────────────────────────────────
bool TACOptimizer::coalesceTemps(std::vector<TACInstr>& instrs,
                                 OptimizationStats& stats) {
    bool changed = false;
    std::vector<TACInstr> next;
    next.reserve(instrs.size());

    size_t i = 0;
    while (i < instrs.size()) {
        if (i + 1 < instrs.size()) {
            const auto& cur = instrs[i];
            const auto& nxt = instrs[i + 1];

            bool curDefinesVal = (cur.op == TACOp::BINARY_OP ||
                                  cur.op == TACOp::ARRAY_READ ||
                                  cur.op == TACOp::ASSIGN);

            if (curDefinesVal &&
                isTemp(cur.result) &&
                nxt.op == TACOp::ASSIGN &&
                nxt.arg1 == cur.result &&
                countReads(instrs, cur.result) == 1) {
                TACInstr fused = cur;
                fused.result = nxt.result;
                next.push_back(fused);
                ++stats.tempCoalesces;
                changed = true;
                i += 2;
                continue;
            }
        }
        next.push_back(instrs[i]);
        ++i;
    }

    instrs = std::move(next);
    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 5: Dead Code & Control-Flow Cleanup
// ─────────────────────────────────────────────────────────────────────────────
bool TACOptimizer::eliminateDeadAndCleanup(std::vector<TACInstr>& instrs,
                                           OptimizationStats& stats) {
    bool changed = false;

    // 5a. Remove self-assignments (x = x) and dead temporary definitions
    {
        std::vector<TACInstr> next;
        next.reserve(instrs.size());
        for (const auto& ins : instrs) {
            if (ins.op == TACOp::ASSIGN && ins.result == ins.arg1) {
                ++stats.deadCodeElims;
                changed = true;
                continue;
            }
            bool definesTemp = (ins.op == TACOp::ASSIGN ||
                                ins.op == TACOp::BINARY_OP ||
                                ins.op == TACOp::ARRAY_READ) && isTemp(ins.result);
            if (definesTemp && countReads(instrs, ins.result) == 0) {
                ++stats.deadCodeElims;
                changed = true;
                continue;
            }
            next.push_back(ins);
        }
        instrs = std::move(next);
    }

    // 5b. Remove unreachable instructions immediately after GOTO up to next LABEL
    {
        std::vector<TACInstr> next;
        next.reserve(instrs.size());
        bool unreachable = false;
        for (const auto& ins : instrs) {
            if (ins.op == TACOp::LABEL) {
                unreachable = false;
                next.push_back(ins);
                continue;
            }
            if (unreachable) {
                ++stats.controlFlowCleanups;
                changed = true;
                continue;
            }
            next.push_back(ins);
            if (ins.op == TACOp::GOTO) {
                unreachable = true;
            }
        }
        instrs = std::move(next);
    }

    // 5c. Remove redundant `goto L` when `L:` is the very next instruction
    {
        std::vector<TACInstr> next;
        next.reserve(instrs.size());
        for (size_t i = 0; i < instrs.size(); ++i) {
            if (instrs[i].op == TACOp::GOTO &&
                i + 1 < instrs.size() &&
                instrs[i + 1].op == TACOp::LABEL &&
                instrs[i + 1].result == instrs[i].result) {
                ++stats.controlFlowCleanups;
                changed = true;
                continue;
            }
            next.push_back(instrs[i]);
        }
        instrs = std::move(next);
    }

    // 5d. Remove unused labels (no GOTO / IF_GOTO targets them)
    {
        std::unordered_set<std::string> usedLabels;
        for (const auto& ins : instrs) {
            if (ins.op == TACOp::GOTO || ins.op == TACOp::IF_GOTO) {
                usedLabels.insert(ins.result);
            }
        }
        std::vector<TACInstr> next;
        next.reserve(instrs.size());
        for (const auto& ins : instrs) {
            if (ins.op == TACOp::LABEL && !usedLabels.count(ins.result)) {
                ++stats.controlFlowCleanups;
                changed = true;
                continue;
            }
            next.push_back(ins);
        }
        instrs = std::move(next);
    }

    return changed;
}

// ─────────────────────────────────────────────────────────────────────────────
// Pass 6: Renumber surviving temporaries sequentially (t0, t1, ...)
// ─────────────────────────────────────────────────────────────────────────────
void TACOptimizer::renumberTemps(std::vector<TACInstr>& instrs) {
    std::unordered_map<std::string, std::string> remap;
    int nextId = 0;

    auto mapName = [&](std::string& name) {
        if (!isTemp(name)) return;
        auto it = remap.find(name);
        if (it == remap.end()) {
            std::string fresh = "t" + std::to_string(nextId++);
            remap[name] = fresh;
            name = fresh;
        } else {
            name = it->second;
        }
    };

    for (auto& ins : instrs) {
        switch (ins.op) {
            case TACOp::ASSIGN:
                mapName(ins.arg1);
                mapName(ins.result);
                break;
            case TACOp::BINARY_OP:
                mapName(ins.arg1);
                mapName(ins.arg2);
                mapName(ins.result);
                break;
            case TACOp::ARRAY_READ:
                mapName(ins.arg2);
                mapName(ins.result);
                break;
            case TACOp::ARRAY_WRITE:
                mapName(ins.arg1);
                mapName(ins.arg2);
                break;
            case TACOp::IF_GOTO:
                mapName(ins.arg1);
                mapName(ins.arg2);
                break;
            case TACOp::PRINT:
                mapName(ins.arg1);
                break;
            case TACOp::LABEL:
            case TACOp::GOTO:
                break;
        }
    }
}
