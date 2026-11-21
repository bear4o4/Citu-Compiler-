#include "symbol_table.h"

SymbolTable::SymbolTable() {
    enterScope();   // global scope is always present
}

void SymbolTable::enterScope() {
    scopes_.push_back({});
}

void SymbolTable::exitScope() {
    if (scopes_.size() > 1)   // never remove the global scope
        scopes_.pop_back();
}

bool SymbolTable::insert(SymbolEntry entry) {
    auto& frame = scopes_.back();
    if (frame.count(entry.name)) return false;   // already declared here

    entry.scopeLevel    = currentLevel();
    entry.memoryLocation = nextLocation_++;
    frame.emplace(entry.name, std::move(entry));
    return true;
}

SymbolEntry* SymbolTable::lookup(const std::string& name) {
    // Search from innermost to outermost
    for (auto it = scopes_.rbegin(); it != scopes_.rend(); ++it) {
        auto found = it->find(name);
        if (found != it->end()) return &found->second;
    }
    return nullptr;
}

const std::vector<std::unordered_map<std::string, SymbolEntry>>&
SymbolTable::scopes() const {
    return scopes_;
}
