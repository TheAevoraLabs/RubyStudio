#include "filerift_ls.h"
#include "../editor/filerift_schema.h"
#include <algorithm>
#include <cctype>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace ruby::filerift {

namespace {

bool available_in_context(const ruby::database::CatalogLuaApi& api, const AnalysisResult& analysis) {
    return !analysis.scene_lua_context || api.context == "scene_lua" || api.context == "shared_mod_scene";
}

inline std::string trim(const std::string& s) {
    auto wsfront = std::find_if_not(s.begin(), s.end(), [](int c){ return std::isspace(c); });
    auto wsback = std::find_if_not(s.rbegin(), s.rend(), [](int c){ return std::isspace(c); }).base();
    return (wsback <= wsfront ? std::string() : std::string(wsfront, wsback));
}

inline bool iequals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    }
    return true;
}

inline bool starts_with_icase(const std::string& str, const std::string& prefix) {
    if (prefix.empty()) return true;
    if (str.size() < prefix.size()) return false;
    for (size_t i = 0; i < prefix.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(str[i])) != std::tolower(static_cast<unsigned char>(prefix[i])))
            return false;
    }
    return true;
}

inline bool contains_icase(const std::string& str, const std::string& needle) {
    if (needle.empty()) return true;
    auto it = std::search(str.begin(), str.end(), needle.begin(), needle.end(),
                          [](char a, char b) {
                              return std::tolower(static_cast<unsigned char>(a)) ==
                                     std::tolower(static_cast<unsigned char>(b));
                          });
    return it != str.end();
}

int match_rank(const std::string& candidate, const std::string& prefix) {
    if (prefix.empty()) return 10;
    if (candidate.rfind(prefix, 0) == 0) return 100; // exact case prefix
    if (starts_with_icase(candidate, prefix)) return 75;
    if (contains_icase(candidate, prefix)) return 30;
    return 0;
}

std::string join_vec(const std::vector<std::string>& v, const char* sep) {
    std::string out;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) out += sep;
        out += v[i];
    }
    return out;
}

bool is_ident_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

bool is_inside_comment_or_string_lua(const std::string& line, size_t col) {
    bool in_sq = false;
    bool in_dq = false;
    for (size_t i = 0; i < col && i < line.size(); ++i) {
        char c = line[i];
        if (in_sq) {
            if (c == '\\' && i + 1 < line.size()) { ++i; continue; }
            if (c == '\'') in_sq = false;
        } else if (in_dq) {
            if (c == '\\' && i + 1 < line.size()) { ++i; continue; }
            if (c == '"') in_dq = false;
        } else {
            if (c == '-' && i + 1 < line.size() && line[i + 1] == '-') return true;
            if (c == '\'') in_sq = true;
            else if (c == '"') in_dq = true;
        }
    }
    return in_sq || in_dq;
}

bool is_inside_comment_or_string_filerift(const std::string& line, size_t col) {
    bool in_dq = false;
    for (size_t i = 0; i < col && i < line.size(); ++i) {
        char c = line[i];
        if (in_dq) {
            if (c == '\\' && i + 1 < line.size()) { ++i; continue; }
            if (c == '"') in_dq = false;
        } else {
            if (c == '#') return true;
            if (c == '/' && i + 1 < line.size() && line[i + 1] == '/') return true;
            if (c == '"') in_dq = true;
        }
    }
    return in_dq;
}

bool is_inside_bytecode(const std::vector<std::string>& lines, int line_idx) {
    int depth = 0;
    for (int i = line_idx; i >= 0 && i >= line_idx - 256; --i) {
        const std::string t = trim(lines[static_cast<size_t>(i)]);
        if (t == "}") ++depth;
        else if (t == "bytecode {") {
            return depth == 0;
        }
    }
    return false;
}

struct LocalLuaSymbol {
    std::string name;
    std::string inferred_type;
    int line = 0;
    int col = 0;
    bool is_function = false;
};

std::vector<LocalLuaSymbol> scan_local_lua_symbols(const std::vector<std::string>& lines,
                                                   const AnalysisResult& analysis,
                                                   int line_idx) {
    std::vector<LocalLuaSymbol> out;
    std::unordered_set<std::string> seen;

    int start_line = 0;
    if (!analysis.is_lua_file) {
        for (int i = line_idx; i >= 0; --i) {
            if (i < static_cast<int>(analysis.chunk_start.size()) && analysis.chunk_start[static_cast<size_t>(i)]) {
                start_line = i + 1;
                break;
            }
        }
    }

    int end_line = std::min(static_cast<int>(lines.size()) - 1, line_idx + 200);
    for (int i = start_line; i <= end_line; ++i) {
        if (!analysis.is_lua_file && i < static_cast<int>(analysis.chunk_end.size()) && analysis.chunk_end[static_cast<size_t>(i)])
            break;
        const std::string& l = lines[static_cast<size_t>(i)];
        const std::string t = trim(l);
        if (t.rfind("--", 0) == 0) continue;

        // function foo(...) or local function foo(...)
        size_t fpos = t.find("function ");
        if (fpos != std::string::npos) {
            size_t nstart = fpos + 9;
            while (nstart < t.size() && std::isspace(static_cast<unsigned char>(t[nstart]))) ++nstart;
            size_t nend = nstart;
            while (nend < t.size() && (is_ident_char(t[nend]) || t[nend] == '.' || t[nend] == ':')) ++nend;
            if (nend > nstart) {
                std::string fname = t.substr(nstart, nend - nstart);
                if (seen.insert(fname).second) {
                    out.push_back({fname, "function", i, static_cast<int>(l.find(fname)), true});
                }
            }
        }

        // local a, b = ...
        if (t.rfind("local ", 0) == 0 && t.rfind("local function ", 0) != 0) {
            size_t eq = t.find('=');
            std::string lhs = (eq == std::string::npos) ? t.substr(6) : t.substr(6, eq - 6);
            std::string rhs = (eq == std::string::npos) ? "" : trim(t.substr(eq + 1));
            std::string inferred;
            if (rhs.find("Vector3") != std::string::npos) inferred = "Vector3";
            else if (rhs.find("Vector2") != std::string::npos) inferred = "Vector2";
            else if (rhs.find("Quaternion") != std::string::npos) inferred = "Quaternion";
            else if (rhs.find("Matrix") != std::string::npos) inferred = "Matrix";
            else if (rhs.find("Fs.OpenDir") != std::string::npos) inferred = "Fs.Dir";
            else if (rhs.find("Button.") != std::string::npos || rhs.find("ButtonController.") != std::string::npos) inferred = "Button";
            else if (rhs.find("Scene.Find") != std::string::npos || rhs.find("Mini.SceneFind") != std::string::npos || rhs.find("self") != std::string::npos) inferred = "SceneObject";

            std::stringstream ss(lhs);
            std::string tok;
            while (std::getline(ss, tok, ',')) {
                tok = trim(tok);
                if (!tok.empty() && is_ident_char(tok[0]) && seen.insert(tok).second) {
                    size_t cpos = l.find(tok);
                    out.push_back({tok, inferred, i, cpos == std::string::npos ? 0 : static_cast<int>(cpos), false});
                }
            }
        }
    }
    return out;
}

std::string infer_receiver_type(const std::string& receiver_expr,
                                const std::vector<LocalLuaSymbol>& locals) {
    if (receiver_expr == "self" || receiver_expr == "target" ||
        receiver_expr == "hero" || receiver_expr == "hiro" ||
        receiver_expr == "attacker" || receiver_expr == "other") {
        return "SceneObject";
    }
    for (const auto& loc : locals) {
        if (loc.name == receiver_expr && !loc.inferred_type.empty()) {
            return loc.inferred_type;
        }
    }
    if (iequals(receiver_expr, "Vector3")) return "Vector3";
    if (iequals(receiver_expr, "Vector2")) return "Vector2";
    if (iequals(receiver_expr, "Quaternion")) return "Quaternion";
    if (iequals(receiver_expr, "Matrix")) return "Matrix";
    if (iequals(receiver_expr, "Fs.Dir")) return "Fs.Dir";
    return receiver_expr;
}

} // namespace

FileRiftLS& FileRiftLS::instance() {
    static FileRiftLS s_inst;
    return s_inst;
}

std::string FileRiftLS::find_enclosing_component_class(
    const std::vector<std::string>& lines,
    int current_line)
{
    if (current_line < 0 || current_line >= static_cast<int>(lines.size()))
        return "";

    int brace_depth = 0;
    for (int i = current_line; i >= 0; --i) {
        const std::string& l = lines[static_cast<size_t>(i)];
        for (auto it = l.rbegin(); it != l.rend(); ++it) {
            if (*it == '}') ++brace_depth;
            else if (*it == '{') --brace_depth;
        }

        if (brace_depth < 0) {
            std::string trimmed = trim(l);
            if (starts_with_icase(trimmed, "Component") || trimmed.find("Component") != std::string::npos) {
                for (int j = i; j <= current_line && j < static_cast<int>(lines.size()); ++j) {
                    auto opt = FileRiftAnalyzer::parse_field_line(lines[static_cast<size_t>(j)]);
                    if (opt && iequals(opt->key, "ClassName")) {
                        return FileRiftAnalyzer::strip_quotes(opt->value);
                    }
                }
                return "Component";
            }
        }
    }
    return "";
}

CursorContext FileRiftLS::resolve_context(
    const std::vector<std::string>& lines,
    const AnalysisResult& analysis,
    int line_idx,
    int col_idx,
    const std::string& current_word)
{
    CursorContext ctx;
    ctx.current_token = current_word;

    if (line_idx < 0 || line_idx >= static_cast<int>(lines.size()))
        return ctx;

    const std::string& line = lines[static_cast<size_t>(line_idx)];
    size_t safe_col = std::min(static_cast<size_t>(std::max(0, col_idx)), line.size());

    // Compute token boundaries around safe_col
    size_t tstart = safe_col;
    while (tstart > 0 && is_ident_char(line[tstart - 1])) --tstart;
    size_t tend = safe_col;
    while (tend < line.size() && is_ident_char(line[tend])) ++tend;
    ctx.token_start_col = static_cast<int>(tstart);
    ctx.token_end_col = static_cast<int>(tend);
    if (ctx.current_token.empty() && safe_col > tstart) {
        ctx.current_token = line.substr(tstart, safe_col - tstart);
    }

    const bool inside_lua = analysis.is_lua_file ||
        (line_idx < static_cast<int>(analysis.chunk_flag.size()) && analysis.chunk_flag[static_cast<size_t>(line_idx)]);

    if (inside_lua) {
        ctx.inside_lua = true;
        ctx.type = ContextType::InsideLuaChunk;
        if (is_inside_comment_or_string_lua(line, safe_col)) {
            ctx.suppressed = true;
            return ctx;
        }

        // Walk back across chained dot/colon expression before the typed prefix
        if (tstart > 0 && (line[tstart - 1] == '.' || line[tstart - 1] == ':')) {
            ctx.is_method_call = (line[tstart - 1] == ':');
            size_t expr_end = tstart - 1;
            size_t expr_start = expr_end;
            while (expr_start > 0 && (is_ident_char(line[expr_start - 1]) || line[expr_start - 1] == '.')) {
                --expr_start;
            }
            std::string raw_prefix = line.substr(expr_start, expr_end - expr_start);
            if (ctx.is_method_call) {
                auto locals = scan_local_lua_symbols(lines, analysis, line_idx);
                ctx.lua_module_prefix = infer_receiver_type(raw_prefix, locals);
            } else {
                ctx.lua_module_prefix = raw_prefix;
            }
        }
        return ctx;
    }

    // FileRift markup context
    if (is_inside_bytecode(lines, line_idx) || is_inside_comment_or_string_filerift(line, safe_col)) {
        // Allow ClassName/Enum completion inside quotes on FieldValue lines if needed?
        // Prompt: "Suppress suggestions inside comments, quoted strings, and preserved bytecode."
        ctx.suppressed = true;
        return ctx;
    }

    if (line_idx < static_cast<int>(analysis.scope_cache.size())) {
        ctx.current_scope = analysis.scope_cache[static_cast<size_t>(line_idx)];
    }

    size_t colon_pos = line.find(':');
    if (colon_pos != std::string::npos) {
        std::string left = trim(line.substr(0, colon_pos));
        if (iequals(left, "ClassName")) {
            ctx.type = ContextType::InsideComponentClass;
            return ctx;
        }
        if (safe_col > colon_pos) {
            ctx.type = ContextType::FieldValue;
            ctx.current_field_name = left;
            ctx.current_component_class = find_enclosing_component_class(lines, line_idx);
            return ctx;
        }
    }

    ctx.current_component_class = find_enclosing_component_class(lines, line_idx);
    if (!ctx.current_component_class.empty()) {
        ctx.type = ContextType::ComponentBody;
        return ctx;
    }

    ctx.type = (ctx.current_scope == "root" || ctx.current_scope.empty())
                   ? ContextType::RootScope
                   : ContextType::ObjectBody;
    return ctx;
}

std::vector<CompletionItem> FileRiftLS::get_completions(
    const std::vector<std::string>& lines,
    const AnalysisResult& analysis,
    int line_idx,
    int col_idx,
    const std::string& current_word)
{
    std::vector<CompletionItem> items;
    CursorContext ctx = resolve_context(lines, analysis, line_idx, col_idx, current_word);
    if (ctx.suppressed) return items;

    const auto& cat = ruby::database::EngineCatalog::instance();
    const bool use_catalog = cat.is_loaded();
    const std::string& prefix = ctx.current_token;

    if (ctx.inside_lua) {
        std::unordered_set<std::string> receivers;
        if (analysis.scene_lua_context && use_catalog) {
            for (const auto& api : cat.lua_apis()) {
                if (!available_in_context(api, analysis)) continue;
                auto receiver = api.receiver;
                while (!receiver.empty() && receivers.insert(receiver).second) {
                    const auto separator = receiver.rfind('.');
                    if (separator == std::string::npos) break;
                    receiver.resize(separator);
                }
            }
        }
        const auto receiverAvailable = [&](const std::string& receiver) {
            return !analysis.scene_lua_context || receivers.count(receiver) > 0;
        };
        if (!ctx.lua_module_prefix.empty()) {
            if (use_catalog) {
                auto apis = cat.find_lua_by_receiver(ctx.lua_module_prefix);
                std::unordered_set<std::string> seen;
                for (const auto* api : apis) {
                    if (!available_in_context(*api, analysis)) continue;
                    if (ctx.is_method_call && api->call_style != "method") continue;
                    int r = match_rank(api->name, prefix);
                    if (r == 0) continue;
                    if (!seen.insert(api->name).second) continue;

                    CompletionItem ci;
                    ci.label = api->name;
                    ci.insert_text = api->name + "()";
                    ci.snippet_suffix = (api->name.size() > prefix.size())
                                            ? (api->name.substr(prefix.size()) + "()")
                                            : "()";
                    ci.kind = (api->call_style == "method") ? CompletionKind::LuaMethod : CompletionKind::LuaFunction;
                    ci.detail = api->signature;
                    ci.availability = join_vec(api->availability, ", ");
                    ci.documentation = cat.format_lua_html(*api);
                    ci.replace_start_col = ctx.token_start_col;
                    ci.replace_end_col = ctx.token_end_col;
                    ci.priority = 200 + r;
                    items.push_back(std::move(ci));
                }

                // Also suggest nested sub-modules, e.g. "Mini." -> "Character", "Component." -> "Health"
                const std::string dot_prefix = ctx.lua_module_prefix + ".";
                for (const auto& rec : cat.lua_receivers()) {
                    if (receiverAvailable(rec) && starts_with_icase(rec, dot_prefix)) {
                        std::string sub = rec.substr(dot_prefix.size());
                        if (sub.find('.') != std::string::npos) continue;
                        int r = match_rank(sub, prefix);
                        if (r == 0) continue;
                        CompletionItem ci;
                        ci.label = sub;
                        ci.insert_text = sub;
                        ci.snippet_suffix = (sub.size() > prefix.size()) ? sub.substr(prefix.size()) : "";
                        ci.kind = CompletionKind::LuaModule;
                        ci.detail = rec + " (Module)";
                        ci.availability = analysis.scene_lua_context ? "scene_lua" : "scene_lua, mod_lua";
                        ci.replace_start_col = ctx.token_start_col;
                        ci.replace_end_col = ctx.token_end_col;
                        ci.priority = 220 + r;
                        items.push_back(std::move(ci));
                    }
                }
            } else {
                // Explicit legacy fallback
                const auto* mod = ruby::database::SwordigoEngineDB::instance().find_lua_module(ctx.lua_module_prefix);
                if (mod) {
                    for (const auto& fn : mod->functions) {
                        int r = match_rank(fn.name, prefix);
                        if (r == 0) continue;
                        CompletionItem ci;
                        ci.label = fn.name;
                        ci.insert_text = fn.name + "()";
                        ci.kind = CompletionKind::LuaFunction;
                        ci.detail = fn.signature + " [Legacy Fallback]";
                        ci.availability = "legacy";
                        ci.documentation = fn.description;
                        ci.replace_start_col = ctx.token_start_col;
                        ci.replace_end_col = ctx.token_end_col;
                        ci.priority = 150 + r;
                        items.push_back(std::move(ci));
                    }
                }
            }
        } else {
            // Local Lua symbols first (highest scope priority)
            auto locals = scan_local_lua_symbols(lines, analysis, line_idx);
            for (const auto& loc : locals) {
                int r = match_rank(loc.name, prefix);
                if (r == 0) continue;
                CompletionItem ci;
                ci.label = loc.name;
                ci.insert_text = loc.is_function ? (loc.name + "()") : loc.name;
                ci.snippet_suffix = (loc.name.size() > prefix.size()) ? loc.name.substr(prefix.size()) : "";
                ci.kind = loc.is_function ? CompletionKind::LuaFunction : CompletionKind::Variable;
                ci.detail = loc.inferred_type.empty() ? "local" : ("local : " + loc.inferred_type);
                ci.availability = "local";
                ci.replace_start_col = ctx.token_start_col;
                ci.replace_end_col = ctx.token_end_col;
                ci.priority = 300 + r;
                items.push_back(std::move(ci));
            }

            if (use_catalog) {
                // Global modules & nested root receivers
                for (const auto& rec : cat.lua_receivers()) {
                    if (!receiverAvailable(rec) || rec.find('.') != std::string::npos) continue;
                    int r = match_rank(rec, prefix);
                    if (r == 0) continue;
                    CompletionItem ci;
                    ci.label = rec;
                    ci.insert_text = rec;
                    ci.snippet_suffix = (rec.size() > prefix.size()) ? rec.substr(prefix.size()) : "";
                    ci.kind = CompletionKind::LuaModule;
                    ci.detail = "Engine Lua Module";
                    ci.availability = analysis.scene_lua_context ? "scene_lua" : "scene_lua, mod_lua";
                    ci.replace_start_col = ctx.token_start_col;
                    ci.replace_end_col = ctx.token_end_col;
                    ci.priority = 200 + r;
                    items.push_back(std::move(ci));
                }
                // Global functions (no receiver)
                for (const auto* api : cat.find_lua_by_receiver("")) {
                    if (!available_in_context(*api, analysis)) continue;
                    int r = match_rank(api->name, prefix);
                    if (r == 0) continue;
                    CompletionItem ci;
                    ci.label = api->name;
                    ci.insert_text = (api->call_style == "global") ? api->name : (api->name + "()");
                    ci.snippet_suffix = (api->name.size() > prefix.size()) ? api->name.substr(prefix.size()) : "";
                    ci.kind = (api->call_style == "global") ? CompletionKind::Variable : CompletionKind::LuaFunction;
                    ci.detail = api->signature;
                    ci.availability = join_vec(api->availability, ", ");
                    ci.documentation = cat.format_lua_html(*api);
                    ci.replace_start_col = ctx.token_start_col;
                    ci.replace_end_col = ctx.token_end_col;
                    ci.priority = 190 + r;
                    items.push_back(std::move(ci));
                }
            }

            static const char* kLuaKeywords[] = {
                "and", "break", "do", "else", "elseif", "end", "false", "for",
                "function", "if", "in", "local", "nil", "not", "or", "repeat",
                "return", "then", "true", "until", "while", "self", "target"
            };
            for (const char* kw : kLuaKeywords) {
                int r = match_rank(kw, prefix);
                if (r == 0) continue;
                CompletionItem ci;
                ci.label = kw;
                ci.insert_text = kw;
                ci.snippet_suffix = (std::string(kw).size() > prefix.size()) ? std::string(kw).substr(prefix.size()) : "";
                ci.kind = CompletionKind::Keyword;
                ci.detail = "Lua Keyword";
                ci.availability = "lua";
                ci.replace_start_col = ctx.token_start_col;
                ci.replace_end_col = ctx.token_end_col;
                ci.priority = 100 + r;
                items.push_back(std::move(ci));
            }
        }
    } else if (ctx.type == ContextType::InsideComponentClass) {
        if (use_catalog) {
            for (const auto& comp : cat.components()) {
                for (const auto& alias : comp.aliases) {
                    int r = match_rank(alias, prefix);
                    if (r == 0) continue;
                    CompletionItem ci;
                    ci.label = alias;
                    ci.insert_text = "\"" + alias + "\"";
                    ci.kind = CompletionKind::Component;
                    ci.detail = comp.short_name + " (" + comp.class_name + ")";
                    ci.availability = "filerift";
                    ci.documentation = cat.format_component_html(comp);
                    ci.replace_start_col = ctx.token_start_col;
                    ci.replace_end_col = ctx.token_end_col;
                    ci.priority = (alias == comp.short_name ? 250 : 210) + r;
                    items.push_back(std::move(ci));
                }
            }
        } else {
            for (const auto& comp : ruby::database::SwordigoEngineDB::instance().all_components()) {
                int r = match_rank(comp.class_name, prefix);
                if (r == 0) continue;
                CompletionItem ci;
                ci.label = comp.class_name;
                ci.insert_text = "\"" + comp.class_name + "\"";
                ci.kind = CompletionKind::Component;
                ci.detail = comp.category + " [Legacy Fallback]";
                ci.availability = "legacy";
                ci.replace_start_col = ctx.token_start_col;
                ci.replace_end_col = ctx.token_end_col;
                ci.priority = 200 + r;
                items.push_back(std::move(ci));
            }
        }
    } else if (ctx.type == ContextType::FieldValue) {
        if (use_catalog && !ctx.current_component_class.empty()) {
            const auto* comp = cat.find_component(ctx.current_component_class);
            if (comp) {
                for (const auto& fld : comp->fields) {
                    if (iequals(fld.name, ctx.current_field_name)) {
                        if (fld.proto_type == "bool") {
                            for (const char* b : {"true", "false"}) {
                                int r = match_rank(b, prefix);
                                if (r == 0) continue;
                                CompletionItem ci;
                                ci.label = b;
                                ci.insert_text = b;
                                ci.kind = CompletionKind::EnumValue;
                                ci.detail = "bool";
                                ci.replace_start_col = ctx.token_start_col;
                                ci.replace_end_col = ctx.token_end_col;
                                ci.priority = 250 + r;
                                items.push_back(std::move(ci));
                            }
                        } else if (fld.proto_type == "enum" && !fld.type_name.empty()) {
                            const auto* en = cat.find_enum(fld.type_name);
                            if (en) {
                                for (const auto& val : en->values) {
                                    int r = match_rank(val.name, prefix);
                                    if (r == 0) continue;
                                    CompletionItem ci;
                                    ci.label = val.name;
                                    ci.insert_text = val.name;
                                    ci.kind = CompletionKind::EnumValue;
                                    ci.detail = en->name + " = " + std::to_string(val.number);
                                    ci.documentation = cat.format_enum_html(*en);
                                    ci.replace_start_col = ctx.token_start_col;
                                    ci.replace_end_col = ctx.token_end_col;
                                    ci.priority = 250 + r;
                                    items.push_back(std::move(ci));
                                }
                            }
                        }
                        break;
                    }
                }
            }
        }
    } else if (ctx.type == ContextType::ComponentBody) {
        if (use_catalog && !ctx.current_component_class.empty()) {
            const auto* comp = cat.find_component(ctx.current_component_class);
            if (comp) {
                for (const auto& fld : comp->fields) {
                    int r = match_rank(fld.name, prefix);
                    if (r == 0) continue;
                    CompletionItem ci;
                    ci.label = fld.name;
                    ci.insert_text = fld.name + " : ";
                    ci.kind = CompletionKind::Field;
                    ci.detail = fld.type_name.empty() ? fld.proto_type : fld.type_name;
                    ci.availability = "filerift";
                    ci.documentation = cat.format_field_html(*comp, fld);
                    ci.replace_start_col = ctx.token_start_col;
                    ci.replace_end_col = ctx.token_end_col;
                    ci.priority = 230 + r;
                    items.push_back(std::move(ci));
                }
            }
        }
        // Fallback/additional FileRiftSchema fields for the current scope
        const auto* scope_def = FileRiftSchema::instance().get_scope(ctx.current_scope);
        if (scope_def) {
            for (const auto& fn : scope_def->field_names_ordered) {
                int r = match_rank(fn, prefix);
                if (r == 0) continue;
                CompletionItem ci;
                ci.label = fn;
                ci.insert_text = fn + " : ";
                ci.kind = CompletionKind::Field;
                ci.detail = "FileRift Field";
                ci.replace_start_col = ctx.token_start_col;
                ci.replace_end_col = ctx.token_end_col;
                ci.priority = 150 + r;
                items.push_back(std::move(ci));
            }
        }
    } else {
        // RootScope / ObjectBody
        const auto* scope_def = FileRiftSchema::instance().get_scope(
            ctx.current_scope.empty() ? "root" : ctx.current_scope);
        if (scope_def) {
            for (const auto& fn : scope_def->field_names_ordered) {
                int r = match_rank(fn, prefix);
                if (r == 0) continue;
                CompletionItem ci;
                ci.label = fn;
                ci.insert_text = fn;
                ci.kind = CompletionKind::Keyword;
                ci.detail = "FileRift Block/Field";
                ci.replace_start_col = ctx.token_start_col;
                ci.replace_end_col = ctx.token_end_col;
                ci.priority = 180 + r;
                items.push_back(std::move(ci));
            }
        }
        for (const auto& kv : analysis.template_index) {
            int r = match_rank(kv.first, prefix);
            if (r == 0) continue;
            CompletionItem ci;
            ci.label = kv.first;
            ci.insert_text = kv.first;
            ci.kind = CompletionKind::Template;
            ci.detail = "Template (line " + std::to_string(kv.second + 1) + ")";
            ci.replace_start_col = ctx.token_start_col;
            ci.replace_end_col = ctx.token_end_col;
            ci.priority = 160 + r;
            items.push_back(std::move(ci));
        }
    }

    std::sort(items.begin(), items.end(), [](const CompletionItem& a, const CompletionItem& b) {
        if (a.priority != b.priority) return a.priority > b.priority;
        return a.label < b.label;
    });
    return items;
}

SymbolResolution FileRiftLS::resolve_symbol(
    const std::vector<std::string>& lines,
    const AnalysisResult& analysis,
    int line_idx,
    int col_idx,
    const std::string& word)
{
    SymbolResolution res;
    if (word.empty() || line_idx < 0 || line_idx >= static_cast<int>(lines.size()))
        return res;

    CursorContext ctx = resolve_context(lines, analysis, line_idx, col_idx, word);
    const auto& cat = ruby::database::EngineCatalog::instance();

    if (ctx.inside_lua) {
        // 1. Check dotted/colon qualified expression e.g. Camera3D.SetPosition or Mini.Character.GetHealth
        std::string full_lookup = word;
        if (!ctx.lua_module_prefix.empty()) {
            full_lookup = ctx.lua_module_prefix + (ctx.is_method_call ? ":" : ".") + word;
        }
        if (cat.is_loaded()) {
            auto apis = cat.find_lua_by_full_name(full_lookup);
            const auto keepAvailable = [&](auto& candidates) {
                candidates.erase(std::remove_if(candidates.begin(), candidates.end(), [&](const auto* candidate) {
                    return !available_in_context(*candidate, analysis);
                }), candidates.end());
            };
            keepAvailable(apis);
            if (apis.empty() && !ctx.lua_module_prefix.empty()) {
                apis = cat.find_lua_by_receiver(ctx.lua_module_prefix);
                apis.erase(std::remove_if(apis.begin(), apis.end(), [&](const auto* api) {
                    return !iequals(api->name, word) || !available_in_context(*api, analysis);
                }), apis.end());
            }
            if (apis.empty() && (!analysis.scene_lua_context || ctx.lua_module_prefix.empty())) {
                apis = cat.find_lua_by_name(word);
                keepAvailable(apis);
            }
            if (!apis.empty()) {
                const auto* api = apis.front();
                res.found = true;
                res.symbol_name = api->full_name;
                res.signature = api->signature;
                res.availability = join_vec(api->availability, ", ");
                res.html_doc = cat.format_lua_html(*api);
                res.registration_provenance = api->registration_provenance;
                res.implementation_provenance = api->implementation_provenance;
                const std::string& pref = !api->implementation_provenance.empty()
                                              ? api->implementation_provenance
                                              : api->registration_provenance;
                cat.resolve_provenance_location(pref, res.engine_source_path, res.engine_source_line);
                return res;
            }
        }

        // 2. Check local Lua symbol definitions
        auto locals = scan_local_lua_symbols(lines, analysis, line_idx);
        for (const auto& loc : locals) {
            if (loc.name == word) {
                res.found = true;
                res.is_local = true;
                res.symbol_name = loc.name;
                res.signature = loc.is_function ? ("function " + loc.name + "()") : ("local " + loc.name);
                res.availability = "local";
                res.local_line = loc.line;
                res.local_col = loc.col;
                res.html_doc = "<b>" + res.signature + "</b><br/>Defined at line " + std::to_string(loc.line + 1);
                return res;
            }
        }
    } else {
        // FileRift markup: check template index, component aliases, fields, enums
        auto tit = analysis.template_index.find(word);
        if (tit != analysis.template_index.end()) {
            res.found = true;
            res.is_local = true;
            res.symbol_name = word;
            res.local_line = tit->second;
            res.html_doc = "<b>Template</b> <code>" + word + "</code> (line " + std::to_string(tit->second + 1) + ")";
            return res;
        }
        if (cat.is_loaded()) {
            if (const auto* comp = cat.find_component(word)) {
                res.found = true;
                res.symbol_name = comp->short_name;
                res.signature = comp->class_name;
                res.availability = "filerift";
                res.html_doc = cat.format_component_html(*comp);
                res.registration_provenance = comp->provenance;
                cat.resolve_provenance_location(comp->provenance, res.engine_source_path, res.engine_source_line);
                return res;
            }
            if (!ctx.current_component_class.empty()) {
                if (const auto* comp = cat.find_component(ctx.current_component_class)) {
                    for (const auto& fld : comp->fields) {
                        if (iequals(fld.name, word)) {
                            res.found = true;
                            res.symbol_name = comp->short_name + "." + fld.name;
                            res.signature = fld.type_name.empty() ? fld.proto_type : fld.type_name;
                            res.availability = "filerift";
                            res.html_doc = cat.format_field_html(*comp, fld);
                            res.registration_provenance = comp->provenance;
                            cat.resolve_provenance_location(comp->provenance, res.engine_source_path, res.engine_source_line);
                            return res;
                        }
                    }
                }
            }
            if (const auto* en = cat.find_enum(word)) {
                res.found = true;
                res.symbol_name = en->name;
                res.html_doc = cat.format_enum_html(*en);
                return res;
            }
        }
    }

    return res;
}

std::string FileRiftLS::get_hover_documentation(
    const std::vector<std::string>& lines,
    const AnalysisResult& analysis,
    int line_idx,
    const std::string& word,
    int col_idx)
{
    int c = col_idx;
    if (c < 0 && line_idx >= 0 && line_idx < static_cast<int>(lines.size())) {
        size_t pos = lines[static_cast<size_t>(line_idx)].find(word);
        c = (pos == std::string::npos) ? 0 : static_cast<int>(pos + word.size());
    }
    auto res = resolve_symbol(lines, analysis, line_idx, c, word);
    if (res.found) return res.html_doc;

    // Fallback to FileRiftSchema
    std::string scope = (line_idx >= 0 && line_idx < static_cast<int>(analysis.scope_cache.size()))
                            ? analysis.scope_cache[static_cast<size_t>(line_idx)]
                            : "root";
    return FileRiftSchema::instance().get_hover_doc(scope, word);
}

SignatureHelpInfo FileRiftLS::get_signature_help(
    const std::vector<std::string>& lines,
    const AnalysisResult& analysis,
    int line_idx,
    int col_idx)
{
    SignatureHelpInfo info;
    if (line_idx < 0 || line_idx >= static_cast<int>(lines.size())) return info;
    const bool inside_lua = analysis.is_lua_file ||
        (line_idx < static_cast<int>(analysis.chunk_flag.size()) && analysis.chunk_flag[static_cast<size_t>(line_idx)]);
    if (!inside_lua) return info;

    const std::string& line = lines[static_cast<size_t>(line_idx)];
    size_t safe_col = std::min(static_cast<size_t>(std::max(0, col_idx)), line.size());
    int paren_depth = 0;
    int commas = 0;
    size_t open_paren = std::string::npos;
    for (size_t i = safe_col; i > 0; --i) {
        char c = line[i - 1];
        if (c == ')') ++paren_depth;
        else if (c == '(') {
            if (paren_depth == 0) {
                open_paren = i - 1;
                break;
            }
            --paren_depth;
        } else if (c == ',' && paren_depth == 0) {
            ++commas;
        }
    }
    if (open_paren == std::string::npos || open_paren == 0) return info;

    size_t expr_start = open_paren;
    while (expr_start > 0 && (is_ident_char(line[expr_start - 1]) || line[expr_start - 1] == '.' || line[expr_start - 1] == ':')) {
        --expr_start;
    }
    std::string expr = line.substr(expr_start, open_paren - expr_start);
    if (expr.empty()) return info;

    const auto& cat = ruby::database::EngineCatalog::instance();
    if (!cat.is_loaded()) return info;
    auto apis = cat.find_lua_by_full_name(expr);
    const auto match = std::find_if(apis.begin(), apis.end(), [&](const auto* api) {
        return available_in_context(*api, analysis);
    });
    if (match == apis.end()) return info;

    const auto* api = *match;
    info.active = true;
    info.full_name = api->full_name;
    info.signature = api->signature;
    info.active_param = commas;
    for (const auto& p : api->params) {
        info.param_labels.push_back(p.name + ": " + p.type + (p.optional ? "?" : ""));
    }
    info.documentation = api->summary;
    return info;
}

} // namespace ruby::filerift
