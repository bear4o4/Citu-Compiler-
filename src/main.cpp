// ─────────────────────────────────────────────────────────────────────────────
// Citu Compiler  — Phase 2 + 3 + 4 (Part 1 & 2):
//   Lexer + Parser + Semantic + TAC Gen 1 (1-1) + TAC Gen 2 (Optimized)
//
// Usage:
//   citu_compiler <source.citu>
//
// Outputs (all in the output/ directory adjacent to the executable):
//   output/Output of Lexer/<source>.tokens.json
//   output/Output of Parser/<source>.ast.json
//   output/Symbol Table File/<source>.symtab.json
//   output/Semantic Analysis/<source>.semantic.json
//   output/Intermediate Code/<source>.tac               (Code Gen 1: 1-1)
//   output/Intermediate Code/<source>.tac.json
//   output/Optimized Intermediate Code/<source>.opt.tac (Code Gen 2: Opt)
//   output/Optimized Intermediate Code/<source>.opt.tac.json
// ─────────────────────────────────────────────────────────────────────────────
#include "lexer.h"
#include "parser.h"
#include "ast.h"
#include "symbol_table.h"
#include "semantic_analyzer.h"
#include "tac_generator.h"
#include "tac_optimizer.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <string>
#include <vector>
#include <memory>
#include <algorithm>

namespace fs = std::filesystem;

// ─────────────────────────────────────────────────────────────────────────────
// File I/O helpers
// ─────────────────────────────────────────────────────────────────────────────
static std::string readFile(const fs::path& path) {
    std::ifstream f(path);
    if (!f) throw std::runtime_error("Cannot open input file: " + path.string());
    return { std::istreambuf_iterator<char>(f), {} };
}

static void writeFile(const fs::path& path, const std::string& content) {
    fs::create_directories(path.parent_path());
    std::ofstream f(path);
    if (!f) throw std::runtime_error("Cannot open output file: " + path.string());
    f << content;
}

// ─────────────────────────────────────────────────────────────────────────────
// JSON escape helper (handles \n \t \\ \")
// ─────────────────────────────────────────────────────────────────────────────
static std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out += c;
        }
    }
    return out;
}

// ─────────────────────────────────────────────────────────────────────────────
// Tokens → JSON
// ─────────────────────────────────────────────────────────────────────────────
static std::string tokensToJson(const std::string& sourceName,
                                const std::vector<Token>& tokens) {
    std::ostringstream j;
    j << "{\n\t\"source\": \"" << jsonEscape(sourceName) << "\",\n";
    j << "\t\"tokens\": [\n";

    for (size_t i = 0; i < tokens.size(); ++i) {
        const auto& t = tokens[i];
        j << "\t\t{\n";
        j << "\t\t\t\"type\": \""   << tokenTypeName(t.type)   << "\",\n";
        j << "\t\t\t\"lexeme\": \"" << jsonEscape(t.lexeme)    << "\",\n";
        j << "\t\t\t\"line\": "     << t.line                   << ",\n";
        j << "\t\t\t\"column\": "   << t.column                 << "\n";
        j << "\t\t}";
        if (i + 1 < tokens.size()) j << ",";
        j << "\n";
    }
    j << "\t]\n}\n";
    return j.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// AST → JSON  (recursive visitor, indent-aware)
// ─────────────────────────────────────────────────────────────────────────────
static std::string nodeToJson(const ASTNode* node, int indent);

static std::string ind(int n) { return std::string(n * 2, ' '); }

static std::string nodeToJson(const ASTNode* node, int indent) {
    if (!node) return "null";

    if (auto* n = dynamic_cast<const ProgramNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"Program\",\n";
        j << ind(indent+1) << "\"block\": " << nodeToJson(n->block.get(), indent+1) << "\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const BlockNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"Block\",\n";
        j << ind(indent+1) << "\"statements\": [\n";
        for (size_t i = 0; i < n->statements.size(); ++i) {
            j << ind(indent+2) << nodeToJson(n->statements[i].get(), indent+2);
            if (i + 1 < n->statements.size()) j << ",";
            j << "\n";
        }
        j << ind(indent+1) << "]\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const AssignmentNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"Assignment\",\n";
        j << ind(indent+1) << "\"target\": \"" << jsonEscape(n->target) << "\",\n";
        j << ind(indent+1) << "\"index\": "    << nodeToJson(n->index.get(), indent+1) << ",\n";
        j << ind(indent+1) << "\"value\": "    << nodeToJson(n->value.get(), indent+1) << ",\n";
        j << ind(indent+1) << "\"usesMielo\": " << (n->usesMielo ? "true" : "false") << "\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const WhileNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"While\",\n";
        j << ind(indent+1) << "\"condition\": " << nodeToJson(n->condition.get(), indent+1) << ",\n";
        j << ind(indent+1) << "\"body\": "      << nodeToJson(n->body.get(),      indent+1) << "\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const IfNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"If\",\n";
        j << ind(indent+1) << "\"condition\": " << nodeToJson(n->condition.get(), indent+1) << ",\n";
        j << ind(indent+1) << "\"thenBody\": "  << nodeToJson(n->thenBody.get(),  indent+1) << "\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const PrintNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"Print\",\n";
        j << ind(indent+1) << "\"expression\": " << nodeToJson(n->expression.get(), indent+1) << "\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const BinaryOpNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"BinaryOp\",\n";
        j << ind(indent+1) << "\"op\": \""    << jsonEscape(n->op) << "\",\n";
        j << ind(indent+1) << "\"left\": "    << nodeToJson(n->left.get(),  indent+1) << ",\n";
        j << ind(indent+1) << "\"right\": "   << nodeToJson(n->right.get(), indent+1) << "\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const ArrayAccessNode*>(node)) {
        std::ostringstream j;
        j << "{\n";
        j << ind(indent+1) << "\"node\": \"ArrayAccess\",\n";
        j << ind(indent+1) << "\"arrayName\": \"" << jsonEscape(n->arrayName) << "\",\n";
        j << ind(indent+1) << "\"index\": "        << nodeToJson(n->index.get(), indent+1) << "\n";
        j << ind(indent)   << "}";
        return j.str();
    }
    if (auto* n = dynamic_cast<const IdentifierNode*>(node)) {
        std::ostringstream j;
        j << "{ \"node\": \"Identifier\", \"name\": \"" << jsonEscape(n->name) << "\" }";
        return j.str();
    }
    if (auto* n = dynamic_cast<const NumberNode*>(node)) {
        std::ostringstream j;
        j << "{ \"node\": \"Number\", \"value\": " << n->value << " }";
        return j.str();
    }
    return "{ \"node\": \"Unknown\" }";
}

static std::string astToJson(const std::string& sourceName, const ProgramNode* prog) {
    std::ostringstream j;
    j << "{\n";
    j << "  \"source\": \"" << jsonEscape(sourceName) << "\",\n";
    j << "  \"ast\": " << nodeToJson(prog, 1) << "\n";
    j << "}\n";
    return j.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// Symbol table → JSON
// ─────────────────────────────────────────────────────────────────────────────
static std::string symtabToJson(const SymbolTable& st) {
    std::ostringstream j;
    j << "{\n  \"scopes\": [\n";

    const auto& scopes = st.scopes();
    for (size_t si = 0; si < scopes.size(); ++si) {
        j << "    {\n";
        j << "      \"level\": " << si << ",\n";
        j << "      \"symbols\": [\n";

        // Collect in a vector for deterministic output ordering
        std::vector<const SymbolEntry*> entries;
        for (const auto& [name, entry] : scopes[si])
            entries.push_back(&entry);
        // Sort by memoryLocation for stable output
        std::sort(entries.begin(), entries.end(),
            [](const SymbolEntry* a, const SymbolEntry* b){
                return a->memoryLocation < b->memoryLocation;
            });

        for (size_t ei = 0; ei < entries.size(); ++ei) {
            const auto* e = entries[ei];
            j << "        {\n";
            j << "          \"name\": \""     << jsonEscape(e->name)         << "\",\n";
            j << "          \"kind\": \""     << symbolKindName(e->kind)     << "\",\n";
            j << "          \"type\": \""     << jsonEscape(e->dataType)     << "\",\n";
            j << "          \"location\": "   << e->memoryLocation           << "";
            if (e->kind == SymbolKind::ARRAY) {
                j << ",\n          \"arraySize\": " << e->arraySize;
            }
            j << "\n        }";
            if (ei + 1 < entries.size()) j << ",";
            j << "\n";
        }

        j << "      ]\n    }";
        if (si + 1 < scopes.size()) j << ",";
        j << "\n";
    }
    j << "  ]\n}\n";
    return j.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// Semantic analysis result → JSON
// ─────────────────────────────────────────────────────────────────────────────
static std::string semanticToJson(const std::string& sourceName,
                                  const SemanticAnalyzer& sa) {
    const auto& issues = sa.issues();

    // Count errors and warnings
    int errorCount = 0, warnCount = 0;
    for (const auto& i : issues) {
        if (i.kind == SemanticIssue::Kind::ERROR)   ++errorCount;
        else                                         ++warnCount;
    }

    std::string status = errorCount > 0 ? "ERRORS"
                       : warnCount  > 0 ? "WARNINGS"
                       :                  "PASSED";

    std::ostringstream j;
    j << "{\n";
    j << "  \"source\": \""  << jsonEscape(sourceName) << "\",\n";
    j << "  \"status\": \""  << status << "\",\n";
    j << "  \"errorCount\": "   << errorCount << ",\n";
    j << "  \"warningCount\": " << warnCount  << ",\n";

    // Errors
    j << "  \"errors\": [\n";
    bool firstErr = true;
    for (const auto& i : issues) {
        if (i.kind != SemanticIssue::Kind::ERROR) continue;
        if (!firstErr) j << ",\n";
        firstErr = false;
        j << "    {\n";
        j << "      \"code\": \""    << jsonEscape(i.code)    << "\",\n";
        j << "      \"line\": "      << i.line                << ",\n";
        j << "      \"message\": \"" << jsonEscape(i.message) << "\"\n";
        j << "    }";
    }
    j << "\n  ],\n";

    // Warnings
    j << "  \"warnings\": [\n";
    bool firstWarn = true;
    for (const auto& i : issues) {
        if (i.kind != SemanticIssue::Kind::WARNING) continue;
        if (!firstWarn) j << ",\n";
        firstWarn = false;
        j << "    {\n";
        j << "      \"code\": \""    << jsonEscape(i.code)    << "\",\n";
        j << "      \"line\": "      << i.line                << ",\n";
        j << "      \"message\": \"" << jsonEscape(i.message) << "\"\n";
        j << "    }";
    }
    j << "\n  ]\n}\n";
    return j.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// TAC → human-readable text (.tac)
//
// Format per instruction type:
//   ASSIGN      →  dest = src
//   BINARY_OP   →  dest = arg1 op arg2
//   ARRAY_READ  →  dest = arr[idx]
//   ARRAY_WRITE →  arr[idx] = val
//   LABEL       →  Lx:
//   GOTO        →  goto Lx
//   IF_GOTO     →  if arg1 relop arg2 goto Lx
//   PRINT       →  print val
// ─────────────────────────────────────────────────────────────────────────────
static std::string tacToText(const TACProgram& prog) {
    std::ostringstream out;
    out << "# TAC for: " << prog.source << "\n\n";

    for (const auto& ins : prog.instructions) {
        switch (ins.op) {
            case TACOp::ASSIGN:
                out << "    " << ins.result << " = " << ins.arg1 << "\n";
                break;
            case TACOp::BINARY_OP:
                out << "    " << ins.result << " = " << ins.arg1
                    << " " << ins.extra << " " << ins.arg2 << "\n";
                break;
            case TACOp::ARRAY_READ:
                out << "    " << ins.result << " = " << ins.arg1
                    << "[" << ins.arg2 << "]\n";
                break;
            case TACOp::ARRAY_WRITE:
                out << "    " << ins.result << "[" << ins.arg2
                    << "] = " << ins.arg1 << "\n";
                break;
            case TACOp::LABEL:
                out << ins.result << ":\n";
                break;
            case TACOp::GOTO:
                out << "    goto " << ins.result << "\n";
                break;
            case TACOp::IF_GOTO:
                out << "    if " << ins.arg1 << " " << ins.extra
                    << " " << ins.arg2 << " goto " << ins.result << "\n";
                break;
            case TACOp::PRINT:
                out << "    print " << ins.arg1 << "\n";
                break;
        }
    }
    return out.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// TAC → JSON (.tac.json)
// ─────────────────────────────────────────────────────────────────────────────
static std::string tacToJson(const TACProgram& prog) {
    std::ostringstream j;
    j << "{\n";
    j << "  \"source\": \"" << jsonEscape(prog.source) << "\",\n";
    j << "  \"instructionCount\": " << prog.instructions.size() << ",\n";
    j << "  \"instructions\": [\n";

    for (size_t i = 0; i < prog.instructions.size(); ++i) {
        const auto& ins = prog.instructions[i];
        j << "    {\n";
        j << "      \"op\": \"" << tacOpName(ins.op) << "\"";

        // Emit only the fields that are non-empty for this op
        auto field = [&](const std::string& key, const std::string& val) {
            if (!val.empty())
                j << ",\n      \"" << key << "\": \"" << jsonEscape(val) << "\"";
        };

        switch (ins.op) {
            case TACOp::ASSIGN:
                field("result", ins.result);
                field("arg1",   ins.arg1);
                break;
            case TACOp::BINARY_OP:
                field("result",   ins.result);
                field("arg1",     ins.arg1);
                field("operator", ins.extra);
                field("arg2",     ins.arg2);
                break;
            case TACOp::ARRAY_READ:
                field("result",    ins.result);
                field("arrayName", ins.arg1);
                field("index",     ins.arg2);
                break;
            case TACOp::ARRAY_WRITE:
                field("arrayName", ins.result);
                field("value",     ins.arg1);
                field("index",     ins.arg2);
                break;
            case TACOp::LABEL:
                field("label", ins.result);
                break;
            case TACOp::GOTO:
                field("label", ins.result);
                break;
            case TACOp::IF_GOTO:
                field("arg1",  ins.arg1);
                field("relop", ins.extra);
                field("arg2",  ins.arg2);
                field("label", ins.result);
                break;
            case TACOp::PRINT:
                field("value", ins.arg1);
                break;
        }

        j << "\n    }";
        if (i + 1 < prog.instructions.size()) j << ",";
        j << "\n";
    }
    j << "  ]\n}\n";
    return j.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// Optimized TAC → human-readable text (.opt.tac) & JSON (.opt.tac.json)
// ─────────────────────────────────────────────────────────────────────────────
static std::string optTacToText(const TACProgram& optProg,
                                size_t origCount,
                                const OptimizationStats& stats) {
    std::ostringstream out;
    out << "# Optimized TAC for: " << optProg.source << "\n";
    out << "# Instructions: " << origCount << " -> " << optProg.instructions.size()
        << " (passes: " << stats.passesRun
        << ", optimizations applied: " << stats.totalOptimizations() << ")\n\n";

    for (const auto& ins : optProg.instructions) {
        switch (ins.op) {
            case TACOp::ASSIGN:
                out << "    " << ins.result << " = " << ins.arg1 << "\n";
                break;
            case TACOp::BINARY_OP:
                out << "    " << ins.result << " = " << ins.arg1
                    << " " << ins.extra << " " << ins.arg2 << "\n";
                break;
            case TACOp::ARRAY_READ:
                out << "    " << ins.result << " = " << ins.arg1
                    << "[" << ins.arg2 << "]\n";
                break;
            case TACOp::ARRAY_WRITE:
                out << "    " << ins.result << "[" << ins.arg2
                    << "] = " << ins.arg1 << "\n";
                break;
            case TACOp::LABEL:
                out << ins.result << ":\n";
                break;
            case TACOp::GOTO:
                out << "    goto " << ins.result << "\n";
                break;
            case TACOp::IF_GOTO:
                out << "    if " << ins.arg1 << " " << ins.extra
                    << " " << ins.arg2 << " goto " << ins.result << "\n";
                break;
            case TACOp::PRINT:
                out << "    print " << ins.arg1 << "\n";
                break;
        }
    }
    return out.str();
}

static std::string optTacToJson(const TACProgram& optProg,
                                size_t origCount,
                                const OptimizationStats& stats) {
    std::ostringstream j;
    j << "{\n";
    j << "  \"source\": \"" << jsonEscape(optProg.source) << "\",\n";
    j << "  \"originalInstructionCount\": " << origCount << ",\n";
    j << "  \"optimizedInstructionCount\": " << optProg.instructions.size() << ",\n";
    j << "  \"optimizations\": {\n";
    j << "    \"passesRun\": " << stats.passesRun << ",\n";
    j << "    \"constantFolds\": " << stats.constantFolds << ",\n";
    j << "    \"algebraicSimplifications\": " << stats.algebraicSimplifications << ",\n";
    j << "    \"copyPropagations\": " << stats.copyPropagations << ",\n";
    j << "    \"commonSubexprElims\": " << stats.commonSubexprElims << ",\n";
    j << "    \"tempCoalesces\": " << stats.tempCoalesces << ",\n";
    j << "    \"deadCodeElims\": " << stats.deadCodeElims << ",\n";
    j << "    \"controlFlowCleanups\": " << stats.controlFlowCleanups << "\n";
    j << "  },\n";
    j << "  \"instructions\": [\n";

    for (size_t i = 0; i < optProg.instructions.size(); ++i) {
        const auto& ins = optProg.instructions[i];
        j << "    {\n";
        j << "      \"op\": \"" << tacOpName(ins.op) << "\"";

        auto field = [&](const std::string& key, const std::string& val) {
            if (!val.empty())
                j << ",\n      \"" << key << "\": \"" << jsonEscape(val) << "\"";
        };

        switch (ins.op) {
            case TACOp::ASSIGN:
                field("result", ins.result);
                field("arg1",   ins.arg1);
                break;
            case TACOp::BINARY_OP:
                field("result",   ins.result);
                field("arg1",     ins.arg1);
                field("operator", ins.extra);
                field("arg2",     ins.arg2);
                break;
            case TACOp::ARRAY_READ:
                field("result",    ins.result);
                field("arrayName", ins.arg1);
                field("index",     ins.arg2);
                break;
            case TACOp::ARRAY_WRITE:
                field("arrayName", ins.result);
                field("value",     ins.arg1);
                field("index",     ins.arg2);
                break;
            case TACOp::LABEL:
            case TACOp::GOTO:
                field("label", ins.result);
                break;
            case TACOp::IF_GOTO:
                field("arg1",  ins.arg1);
                field("relop", ins.extra);
                field("arg2",  ins.arg2);
                field("label", ins.result);
                break;
            case TACOp::PRINT:
                field("value", ins.arg1);
                break;
        }

        j << "\n    }";
        if (i + 1 < optProg.instructions.size()) j << ",";
        j << "\n";
    }
    j << "  ]\n}\n";
    return j.str();
}

// ─────────────────────────────────────────────────────────────────────────────
// main()
// ─────────────────────────────────────────────────────────────────────────────
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: citu_compiler <source.citu>\n";
        return 1;
    }

    fs::path sourcePath(argv[1]);
    std::string baseName = sourcePath.filename().string();

    // ── 1. Read source ──────────────────────────────────────────────────────
    std::string source;
    try {
        source = readFile(sourcePath);
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    // ── 2. Lexer ────────────────────────────────────────────────────────────
    std::vector<Token> tokens;
    try {
        Lexer lexer(source);
        tokens = lexer.tokenize();
    } catch (const LexerError& e) {
        std::cerr << "[Lexer Error] " << e.what() << "\n";
        return 1;
    }

    // Determine output root (sibling "output" folder next to the exe,
    // falling back to CWD/output)
    fs::path exeDir = fs::path(argv[0]).parent_path();
    fs::path outputRoot = exeDir / "output";
    if (!fs::exists(outputRoot)) {
        // Try looking two levels up (common build layout: build/Release/exe)
        fs::path candidate = exeDir.parent_path().parent_path() / "output";
        if (fs::exists(candidate)) outputRoot = candidate;
        else                       outputRoot = fs::current_path() / "output";
    }

    // Write tokens JSON
    fs::path tokensPath = outputRoot / "Output of Lexer" / (baseName + ".tokens.json");
    try {
        writeFile(tokensPath, tokensToJson(baseName, tokens));
        std::cout << "[Lexer]  Tokens written to: " << tokensPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    // ── 3. Parser ───────────────────────────────────────────────────────────
    std::unique_ptr<ProgramNode> ast;
    Parser parser(tokens);
    try {
        ast = parser.parse();
    } catch (const ParseError& e) {
        std::cerr << "[Parser Error] " << e.what() << "\n";
        return 1;
    }

    // Write AST JSON
    fs::path astPath = outputRoot / "Output of Parser" / (baseName + ".ast.json");
    try {
        writeFile(astPath, astToJson(baseName, ast.get()));
        std::cout << "[Parser] AST written to:    " << astPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    // Write Symbol Table JSON
    fs::path symtabPath = outputRoot / "Symbol Table File" / (baseName + ".symtab.json");
    try {
        writeFile(symtabPath, symtabToJson(parser.symbolTable()));
        std::cout << "[Parser] Symbol table written to: " << symtabPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    // ── 4. Semantic Analyzer ────────────────────────────────────────────────
    SemanticAnalyzer semantic(parser.symbolTable());
    bool semOk = semantic.analyze(ast.get());

    // Write Semantic Analysis JSON
    fs::path semPath = outputRoot / "Semantic Analysis" / (baseName + ".semantic.json");
    try {
        writeFile(semPath, semanticToJson(baseName, semantic));
        std::cout << "[Semantic] Report written to: " << semPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    if (!semOk) {
        std::cerr << "\nSemantic analysis FAILED — "
                  << std::count_if(semantic.issues().begin(), semantic.issues().end(),
                        [](const SemanticIssue& i){ return i.kind == SemanticIssue::Kind::ERROR; })
                  << " error(s). See " << semPath << "\n";
        return 1;
    }

    // ── 5. TAC Code Generation ───────────────────────────────────────────────
    TACGenerator tacGen;
    TACProgram   tacProg = tacGen.generate(baseName, ast.get());

    // Write human-readable .tac
    fs::path tacTextPath = outputRoot / "Intermediate Code" / (baseName + ".tac");
    try {
        writeFile(tacTextPath, tacToText(tacProg));
        std::cout << "[CodeGen] TAC text written to:  " << tacTextPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    // Write structured .tac.json
    fs::path tacJsonPath = outputRoot / "Intermediate Code" / (baseName + ".tac.json");
    try {
        writeFile(tacJsonPath, tacToJson(tacProg));
        std::cout << "[CodeGen] TAC JSON written to:  " << tacJsonPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    // ── 6. Optimized TAC Code Generation (Code Gen 2) ────────────────────────
    TACOptimizer      tacOpt;
    OptimizationStats optStats;
    TACProgram        optProg = tacOpt.optimize(tacProg, &optStats);

    fs::path optTacTextPath = outputRoot / "Optimized Intermediate Code" / (baseName + ".opt.tac");
    try {
        writeFile(optTacTextPath, optTacToText(optProg, tacProg.instructions.size(), optStats));
        std::cout << "[CodeGen2] Optimized TAC text written to: " << optTacTextPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    fs::path optTacJsonPath = outputRoot / "Optimized Intermediate Code" / (baseName + ".opt.tac.json");
    try {
        writeFile(optTacJsonPath, optTacToJson(optProg, tacProg.instructions.size(), optStats));
        std::cout << "[CodeGen2] Optimized TAC JSON written to: " << optTacJsonPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "[Error] " << e.what() << "\n";
        return 1;
    }

    std::cout << "\nCompilation successful.\n";
    return 0;
}
