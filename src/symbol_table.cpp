enum class SymbolKind { VARIABLE, ARRAY, CONSTANT };

struct SymbolEntry {
    std::string name;
    SymbolKind kind;
    std::string dataType;      // e.g., "int", "int[]"
    int scopeLevel;            // 0 = global
    int memoryLocation;        // assigned during code generation
    // For arrays:
    int arraySize = 0;
};

class SymbolTable {
    std::vector<std::unordered_map<std::string, SymbolEntry>> scopes;
public:
    void enterScope();
    void exitScope();
    bool insert(const SymbolEntry& entry);
    SymbolEntry* lookup(const std::string& name);
};