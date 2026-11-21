#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <optional>

// ─────────────────────────────────────────────────────────────────────────────
// Symbol kinds
// ─────────────────────────────────────────────────────────────────────────────
enum class SymbolKind { VARIABLE, ARRAY };

inline std::string symbolKindName(SymbolKind k) {
    switch (k) {
        case SymbolKind::VARIABLE: return "VARIABLE";
        case SymbolKind::ARRAY:    return "ARRAY";
        default:                   return "UNKNOWN";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// One entry in the symbol table
// ─────────────────────────────────────────────────────────────────────────────
struct SymbolEntry {
    std::string name;
    SymbolKind  kind;
    std::string dataType;      // "int" or "int[]"
    int         scopeLevel;    // 0 = global
    int         memoryLocation = -1;   // assigned during code-gen; -1 = unset
    int         arraySize      = 0;    // meaningful only for ARRAY kind
};

// ─────────────────────────────────────────────────────────────────────────────
// SymbolTable: a stack of scopes.
//   • enterScope() / exitScope() push/pop a scope frame.
//   • insert()  adds an entry to the current (innermost) scope.
//     Returns false if the name is already declared in that scope.
//   • lookup()  searches from innermost to outermost scope (lexical scoping).
// ─────────────────────────────────────────────────────────────────────────────
class SymbolTable {
public:
    SymbolTable();

    void enterScope();
    void exitScope();

    // Returns false if name already exists in the current scope.
    bool insert(SymbolEntry entry);

    // Returns nullptr if not found in any enclosing scope.
    SymbolEntry* lookup(const std::string& name);

    // Read-only view of all scope frames (for JSON serialisation).
    const std::vector<std::unordered_map<std::string, SymbolEntry>>& scopes() const;

    int currentLevel() const { return static_cast<int>(scopes_.size()) - 1; }

private:
    std::vector<std::unordered_map<std::string, SymbolEntry>> scopes_;
    int nextLocation_ = 0;   // monotonically increasing memory-location counter
};
