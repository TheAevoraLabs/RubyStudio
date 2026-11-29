#pragma once
// ============================================================================
// filerift_ls.h — High-Performance FileRift Language Server & Code Intelligence
//   Context-aware autocompletion, hover docs, signature help, and definition
//   navigation backed by the deterministic EngineCatalog (with explicit legacy
//   fallback only when the catalog resource is absent).
// ============================================================================

#include <string>
#include <vector>
#include <memory>
#include <optional>
#include "engine_catalog.h"
#include "swordigo_engine_db.h"
#include "../editor/filerift_analyzer.h"

namespace ruby::filerift {

enum class CompletionKind {
    Component,
    Field,
    EnumValue,
    LuaHook,
    LuaFunction,
    LuaMethod,
    LuaModule,
    Variable,
    Keyword,
    Template,
    CppPlugin
};

struct CompletionItem {
    std::string label;
    std::string insert_text;
    std::string snippet_suffix; // deterministic ghost-text suffix after prefix
    CompletionKind kind = CompletionKind::Field;
    std::string detail;         // verified signature or type
    std::string availability;   // e.g. "scene_lua, mod_lua"
    std::string documentation;  // HTML or plain summary
    int replace_start_col = -1; // -1 = use WordUnderCursor
    int replace_end_col = -1;
    int priority = 100;         // Higher = shown earlier
};

enum class ContextType {
    Unknown,
    RootScope,             // Top-level block declarations (Scene, Object, Component, etc.)
    InsideComponentClass,  // Immediately after "ClassName :"
    ComponentBody,         // Inside a Component { ... } block
    FieldValue,            // Right side of "field_name :" (could be enum or bool)
    InsideLuaChunk,        // Inside $ ... $end Lua script or .lua file
    ObjectBody             // Inside Object { ... } or ObjectLibrary { ... }
};

struct CursorContext {
    ContextType type = ContextType::Unknown;
    std::string current_component_class; // e.g. "Damage", "Health", "Model"
    std::string current_field_name;      // e.g. "DamageType", "SpecialDamageType"
    std::string current_token;           // Prefix being typed
    std::string current_scope;           // Scope name from analyzer scope_cache
    bool inside_lua = false;
    bool is_method_call = false;         // true when after ':' in Lua
    bool suppressed = false;             // true inside comments, strings, or bytecode
    std::string lua_module_prefix;       // e.g. "Camera3D", "Mini.Character", "SceneObject"
    int token_start_col = 0;
    int token_end_col = 0;
};

struct SymbolResolution {
    bool found = false;
    bool is_local = false;
    std::string symbol_name;
    std::string signature;
    std::string availability;
    std::string html_doc;
    int local_line = -1; // 0-based
    int local_col = 0;
    std::string registration_provenance;
    std::string implementation_provenance;
    QString engine_source_path; // non-empty if local checkout resolves it
    int engine_source_line = 1; // 1-based
};

struct SignatureHelpInfo {
    bool active = false;
    std::string full_name;
    std::string signature;
    std::vector<std::string> param_labels;
    int active_param = 0;
    std::string documentation;
};

class FileRiftLS {
public:
    static FileRiftLS& instance();

    CursorContext resolve_context(
        const std::vector<std::string>& lines,
        const AnalysisResult& analysis,
        int line_idx,
        int col_idx,
        const std::string& current_word);

    std::vector<CompletionItem> get_completions(
        const std::vector<std::string>& lines,
        const AnalysisResult& analysis,
        int line_idx,
        int col_idx,
        const std::string& current_word);

    std::string get_hover_documentation(
        const std::vector<std::string>& lines,
        const AnalysisResult& analysis,
        int line_idx,
        const std::string& word,
        int col_idx = -1);

    SymbolResolution resolve_symbol(
        const std::vector<std::string>& lines,
        const AnalysisResult& analysis,
        int line_idx,
        int col_idx,
        const std::string& word);

    SignatureHelpInfo get_signature_help(
        const std::vector<std::string>& lines,
        const AnalysisResult& analysis,
        int line_idx,
        int col_idx);

private:
    FileRiftLS() = default;

    std::string find_enclosing_component_class(
        const std::vector<std::string>& lines,
        int current_line);
};

} // namespace ruby::filerift
