// ============================================================================
// filerift_highlighter.cpp — Implementation of FileRift Syntax Highlighter
// ============================================================================

#include "filerift_highlighter.h"
#include <QColor>
#include <QFont>
#include <algorithm>

namespace ruby::filerift {

enum BlockState {
    StateNormal = 0,
    StateInsideLuaChunk = 1,
    StateBytecode = 2,
    StateFencedLua = 3
};

FileRiftHighlighter::FileRiftHighlighter(QTextDocument* parent) : QSyntaxHighlighter(parent) {
    // ─── Formats Setup ───────────────────────────────────────────────────────
    // Dark Studio Theme Color Palette
    m_comment_format.setForeground(QColor("#5c6370"));
    m_comment_format.setFontItalic(true);

    m_tag_format.setForeground(QColor("#e5c07b")); // Golden yellow for structural tags: Object, Component
    m_tag_format.setFontWeight(QFont::Bold);

    m_property_format.setForeground(QColor("#61afef")); // Soft cyan for property keys
    m_property_format.setFontWeight(QFont::Medium);

    m_string_format.setForeground(QColor("#98c379")); // Emerald green for strings
    m_number_format.setForeground(QColor("#d19a66")); // Orange for floats & integers
    m_boolean_format.setForeground(QColor("#56b6c2")); // Cyan bold for booleans
    m_boolean_format.setFontWeight(QFont::Bold);

    m_macro_format.setForeground(QColor("#c678dd")); // Purple for $source[...] macros
    m_macro_format.setFontWeight(QFont::Bold);

    m_chunk_delimiter_format.setForeground(QColor("#e06c75")); // Crimson for $ and $end
    m_chunk_delimiter_format.setFontWeight(QFont::Bold);

    // Lua Formats
    m_lua_keyword_format.setForeground(QColor("#c678dd")); // Bright purple for keywords (local, function, if, end)
    m_lua_keyword_format.setFontWeight(QFont::Bold);

    m_lua_builtin_format.setForeground(QColor("#4ec9b0")); // Bright turquoise for Engine Modules & Globals
    m_lua_builtin_format.setFontWeight(QFont::DemiBold);

    m_lua_method_format.setForeground(QColor("#61afef"));  // Vibrant cyan for methods and function calls
    m_lua_self_format.setForeground(QColor("#e5c07b"));    // Golden amber for 'self' parameter
    m_lua_self_format.setFontItalic(true);

    m_lua_comment_format.setForeground(QColor("#5c6370")); // Gray italic
    m_lua_comment_format.setFontItalic(true);
    m_lua_string_format.setForeground(QColor("#98c379")); // Emerald green string
    m_lua_number_format.setForeground(QColor("#d19a66")); // Warm orange number

    // ─── FileRift Regex Rules ────────────────────────────────────────────────
    // Tags: Object {, Component {, Bounds {
    Rule tag_rule;
    tag_rule.pattern = QRegularExpression(QStringLiteral(R"(^\s*([A-Za-z_][A-Za-z0-9_]*)(?=\b.*\{\s*(?:#.*)?$))"));
    tag_rule.format = m_tag_format;
    tag_rule.capture_group = 1;
    m_filerift_rules.push_back(tag_rule);

    Rule component;
    component.pattern = QRegularExpression(QStringLiteral(R"(^\s*component\s+([A-Za-z_][A-Za-z0-9_]*))"));
    component.format = m_tag_format;
    component.capture_group = 1;
    m_filerift_rules.push_back(component);

    Rule extension;
    extension.pattern = QRegularExpression(QStringLiteral(R"(^\s*(\[[A-Za-z_][A-Za-z0-9_.]*\]))"));
    extension.format = m_tag_format;
    extension.capture_group = 1;
    m_filerift_rules.push_back(extension);

    // Key-Value with colon: Identifier: '...'
    Rule kv_rule;
    kv_rule.pattern = QRegularExpression(QStringLiteral(R"(^\s*([A-Za-z_][A-Za-z0-9_]*)\s*(:))"));
    kv_rule.format = m_property_format;
    kv_rule.capture_group = 1;
    m_filerift_rules.push_back(kv_rule);

    // Key-Value without colon: Key "..." or Key 123
    Rule kv_nocolon_rule;
    kv_nocolon_rule.pattern = QRegularExpression(QStringLiteral(R"(^\s*([A-Za-z_][A-Za-z0-9_]*)\s+(?!\{))"));
    kv_nocolon_rule.format = m_property_format;
    kv_nocolon_rule.capture_group = 1;
    m_filerift_rules.push_back(kv_nocolon_rule);

    // Strings: single and double quoted
    Rule str_single;
    str_single.pattern = QRegularExpression(QStringLiteral(R"('([^'\\]|\\.)*')"));
    str_single.format = m_string_format;
    m_filerift_rules.push_back(str_single);

    Rule str_double;
    str_double.pattern = QRegularExpression(QStringLiteral(R"("[^"\\]*(\\.[^"\\]*)*")"));
    str_double.format = m_string_format;
    m_filerift_rules.push_back(str_double);

    // Numeric constants
    Rule num_float;
    num_float.pattern = QRegularExpression(QStringLiteral(R"(-?\b[0-9]+\.[0-9]+\b)"));
    num_float.format = m_number_format;
    m_filerift_rules.push_back(num_float);

    Rule num_int;
    num_int.pattern = QRegularExpression(QStringLiteral(R"(-?\b[0-9]+\b)"));
    num_int.format = m_number_format;
    m_filerift_rules.push_back(num_int);

    // Booleans
    Rule bool_rule;
    bool_rule.pattern = QRegularExpression(QStringLiteral(R"(\b(true|false)\b)"));
    bool_rule.format = m_boolean_format;
    m_filerift_rules.push_back(bool_rule);

    // Macros: $source[file.lua]
    Rule macro_rule;
    macro_rule.pattern = QRegularExpression(QStringLiteral(R"(\$(\w+)\[([^\]]*)\])"));
    macro_rule.format = m_macro_format;
    m_filerift_rules.push_back(macro_rule);

    // Comments: # ...
    Rule comment_rule;
    comment_rule.pattern = QRegularExpression(QStringLiteral(R"(#.*$)"));
    comment_rule.format = m_comment_format;
    m_filerift_rules.push_back(comment_rule);

    // ─── Lua Rules ──────────────────────────────────────────────────────────
    // 1. Comments
    Rule lua_comment;
    lua_comment.pattern = QRegularExpression(QStringLiteral(R"(--.*$)"));
    lua_comment.format = m_lua_comment_format;
    m_lua_rules.push_back(lua_comment);

    // 2. Strings
    Rule lua_str1;
    lua_str1.pattern = QRegularExpression(QStringLiteral(R"('([^'\\]|\\.)*')"));
    lua_str1.format = m_lua_string_format;
    m_lua_rules.push_back(lua_str1);

    Rule lua_str2;
    lua_str2.pattern = QRegularExpression(QStringLiteral(R"("[^"\\]*(\\.[^"\\]*)*")"));
    lua_str2.format = m_lua_string_format;
    m_lua_rules.push_back(lua_str2);

    // 3. Numbers
    Rule lua_num;
    lua_num.pattern = QRegularExpression(QStringLiteral(R"(-?\b[0-9]+(\.[0-9]+)?\b)"));
    lua_num.format = m_lua_number_format;
    m_lua_rules.push_back(lua_num);

    // 4. Keywords
    const QString lua_keywords[] = {
        QStringLiteral("\\blocal\\b"), QStringLiteral("\\bfunction\\b"),
        QStringLiteral("\\bend\\b"), QStringLiteral("\\bif\\b"),
        QStringLiteral("\\bthen\\b"), QStringLiteral("\\belse\\b"),
        QStringLiteral("\\belseif\\b"), QStringLiteral("\\breturn\\b"),
        QStringLiteral("\\bfor\\b"), QStringLiteral("\\bwhile\\b"),
        QStringLiteral("\\bdo\\b"), QStringLiteral("\\btrue\\b"),
        QStringLiteral("\\bfalse\\b"), QStringLiteral("\\bnil\\b"),
        QStringLiteral("\\bbreak\\b"), QStringLiteral("\\bin\\b"),
        QStringLiteral("\\bnot\\b"), QStringLiteral("\\band\\b"),
        QStringLiteral("\\bor\\b"), QStringLiteral("\\brepeat\\b"),
        QStringLiteral("\\buntil\\b")
    };
    for (const auto& kw : lua_keywords) {
        Rule r; r.pattern = QRegularExpression(kw); r.format = m_lua_keyword_format;
        m_lua_rules.push_back(r);
    }

    // 5. 'self' parameter
    Rule self_rule;
    self_rule.pattern = QRegularExpression(QStringLiteral(R"(\bself\b)"));
    self_rule.format = m_lua_self_format;
    m_lua_rules.push_back(self_rule);

    // 6. Builtin Engine Modules & Standard Lua Tables
    const QString lua_builtins[] = {
        QStringLiteral("\\bScene\\b"), QStringLiteral("\\bCamera\\b"),
        QStringLiteral("\\bEntity\\b"), QStringLiteral("\\bGame\\b"),
        QStringLiteral("\\bSound\\b"), QStringLiteral("\\bMusic\\b"),
        QStringLiteral("\\bPlayer\\b"), QStringLiteral("\\bDoorController\\b"),
        QStringLiteral("\\bTransformController\\b"), QStringLiteral("\\bPhysicsObject\\b"),
        QStringLiteral("\\bProgram\\b"), QStringLiteral("\\bmath\\b"),
        QStringLiteral("\\bstring\\b"), QStringLiteral("\\btable\\b"),
        QStringLiteral("\\bpairs\\b"), QStringLiteral("\\bipairs\\b"),
        QStringLiteral("\\btonumber\\b"), QStringLiteral("\\btostring\\b"),
        QStringLiteral("\\btype\\b"), QStringLiteral("\\bassert\\b"),
        QStringLiteral("\\bpcall\\b"), QStringLiteral("\\bxpcall\\b"),
        QStringLiteral("\\berror\\b"), QStringLiteral("\\bselect\\b")
    };
    for (const auto& bi : lua_builtins) {
        Rule r; r.pattern = QRegularExpression(bi); r.format = m_lua_builtin_format;
        m_lua_rules.push_back(r);
    }

    // 7. Method calls: :methodName(
    Rule method_call_rule;
    method_call_rule.pattern = QRegularExpression(QStringLiteral(R"(:([A-Za-z_][A-Za-z0-9_]*))"));
    method_call_rule.format = m_lua_method_format;
    method_call_rule.capture_group = 1;
    m_lua_rules.push_back(method_call_rule);

    // 8. Function invocations: funcName(
    Rule func_call_rule;
    func_call_rule.pattern = QRegularExpression(QStringLiteral(R"(\b([A-Za-z_][A-Za-z0-9_]*)\s*(?=\())"));
    func_call_rule.format = m_lua_method_format;
    func_call_rule.capture_group = 1;
    m_lua_rules.push_back(func_call_rule);
}

void FileRiftHighlighter::set_light_theme(bool light) {
    if (m_light_theme == light) return;
    m_light_theme = light;
    constexpr QRgb colors[][2] = {
        {0x5c6370, 0x586577}, {0xe5c07b, 0x825209}, {0x61afef, 0x1c5c9e},
        {0x98c379, 0x367031}, {0xd19a66, 0x9b4717}, {0x56b6c2, 0x176e7d},
        {0xc678dd, 0x8242a1}, {0xe06c75, 0xa32945}, {0x4ec9b0, 0x087566}
    };
    const auto updateColor = [light, &colors](QTextCharFormat& format) {
        const auto previous = format.foreground().color().rgb() & 0x00ffffff;
        for (const auto& color : colors) {
            if (color[!light] != previous) continue;
            format.setForeground(QColor::fromRgb(color[light]));
            break;
        }
    };
    for (auto& rule : m_filerift_rules) updateColor(rule.format);
    for (auto& rule : m_lua_rules) updateColor(rule.format);
    updateColor(m_chunk_delimiter_format);
    updateColor(m_lua_comment_format);
    updateColor(m_lua_string_format);
    rehighlight();
}

void FileRiftHighlighter::set_diagnostics(const std::vector<Diagnostic>& diags) {
    std::unordered_map<int, std::vector<Diagnostic>> fresh;
    for (const auto& d : diags) {
        fresh[d.line].push_back(d);
    }
    set_diagnostics_map(std::move(fresh));
}

void FileRiftHighlighter::set_diagnostics_map(
    std::unordered_map<int, std::vector<Diagnostic>> map) {
    // Only re-highlight blocks whose squiggle set actually changed. This is
    // the hot path for huge files: rehighlight() would re-run the grammar over
    // every block, which is exactly what the perf charter forbids.
    std::unordered_set<int> dirty;
    for (const auto& kv : m_line_diagnostics) dirty.insert(kv.first);
    for (const auto& kv : map) dirty.insert(kv.first);
    m_line_diagnostics = std::move(map);

    QTextDocument* doc = document();
    if (!doc) return;
    const int max_block = doc->blockCount();
    for (int key : dirty) {
        if (key < 0 || key >= max_block) continue;
        rehighlightBlock(doc->findBlockByNumber(key));
    }
}

void FileRiftHighlighter::clear_diagnostics() {
    set_diagnostics_map({});
}

void FileRiftHighlighter::set_is_pure_lua(bool pure_lua) {
    if (m_is_pure_lua != pure_lua) {
        m_is_pure_lua = pure_lua;
        rehighlight();
    }
}

void FileRiftHighlighter::highlightBlock(const QString& text) {
    static const QRegularExpression fence(QStringLiteral(R"(^(`{3,})lua(?:[ \t]+crlf)?(?:[ \t]+no-final-newline)?$)"));
    static const QRegularExpression legacyStart(QStringLiteral(R"(^[\w.:]+.*\$\s*$)"));
    const auto trimmed = text.trimmed();
    const int previous = previousBlockState();
    const auto opener = fence.match(trimmed);
    int state = StateNormal;
    QTextCharFormat header = m_chunk_delimiter_format;
    header.setBackground(QColor(m_light_theme ? "#e4eef8" : "#1f3044"));
    header.setForeground(QColor(m_light_theme ? "#235d91" : "#9ac3ff"));

    if (m_is_pure_lua) {
        highlight_lua_line(text);
    } else if (previous >= StateFencedLua) {
        if (trimmed == QString(previous - StateFencedLua + 3, QLatin1Char('`'))) {
            setFormat(0, text.length(), header);
        } else {
            highlight_lua_line(text, true);
            state = previous;
        }
    } else if (previous == StateInsideLuaChunk) {
        if (trimmed == QStringLiteral("$end")) {
            setFormat(0, text.length(), header);
        } else {
            highlight_lua_line(text, true);
            state = StateInsideLuaChunk;
        }
    } else if (previous == StateBytecode) {
        QTextCharFormat opaque;
        opaque.setForeground(QColor(m_light_theme ? "#586577" : "#9aaac0"));
        opaque.setBackground(QColor(m_light_theme ? "#eef1f6" : "#1a2330"));
        setFormat(0, text.length(), trimmed == QStringLiteral("}") ? header : opaque);
        state = trimmed == QStringLiteral("}") ? StateNormal : StateBytecode;
    } else if (opener.hasMatch()) {
        setFormat(0, text.length(), header);
        state = StateFencedLua + opener.capturedLength(1) - 3;
    } else if (trimmed == QStringLiteral("bytecode {")) {
        setFormat(0, text.length(), header);
        state = StateBytecode;
    } else {
        highlight_filerift_line(text, currentBlock().blockNumber());
        if (legacyStart.match(trimmed).hasMatch()) {
            setFormat(text.lastIndexOf('$'), 1, header);
            state = StateInsideLuaChunk;
        }
    }
    setCurrentBlockState(state);

    const auto diagnostics = m_line_diagnostics.find(currentBlock().blockNumber());
    if (diagnostics == m_line_diagnostics.end() || text.isEmpty())
        return;
    for (const auto& diagnostic : diagnostics->second) {
        const int start = std::clamp(diagnostic.start_col, 0, static_cast<int>(text.length()) - 1);
        const int length = std::clamp(diagnostic.length, 1, static_cast<int>(text.length()) - start);
        QTextCharFormat error = format(start);
        error.setUnderlineStyle(QTextCharFormat::WaveUnderline);
        error.setUnderlineColor(diagnostic.severity == Diagnostic::Error ? QColor("#e06c75") : QColor("#e5c07b"));
        setFormat(start, length, error);
    }
}

void FileRiftHighlighter::highlight_filerift_line(const QString& text, int /* block_number */) {
    for (const auto& rule : m_filerift_rules) {
        auto it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            auto match = it.next();
            int start = match.capturedStart(rule.capture_group);
            int len = match.capturedLength(rule.capture_group);
            if (start >= 0 && len > 0) {
                setFormat(start, len, rule.format);
            }
        }
    }
}

void FileRiftHighlighter::highlight_lua_line(const QString& text, bool fenced) {
    const QColor background(m_light_theme ? "#eff5fc" : "#182435");
    if (fenced) {
        QTextCharFormat region;
        region.setBackground(background);
        setFormat(0, text.length(), region);
    }
    // Lexical regions take precedence over keyword rules inside them.
    static const QRegularExpression literals(QStringLiteral(R"re("(?:[^"\\]|\\.)*"|'(?:[^'\\]|\\.)*'|--.*$)re"));
    auto apply = [&](int start, int length, QTextCharFormat style) {
        if (fenced)
            style.setBackground(background);
        setFormat(start, length, style);
    };
    for (const auto& rule : m_lua_rules) {
        auto matches = rule.pattern.globalMatch(text);
        while (matches.hasNext()) {
            const auto match = matches.next();
            const int start = match.capturedStart(rule.capture_group);
            const int length = match.capturedLength(rule.capture_group);
            if (start >= 0 && length > 0)
                apply(start, length, rule.format);
        }
    }
    auto matches = literals.globalMatch(text);
    while (matches.hasNext()) {
        const auto match = matches.next();
        apply(match.capturedStart(), match.capturedLength(),
              match.capturedView().startsWith(QStringLiteral("--")) ? m_lua_comment_format : m_lua_string_format);
    }
}

} // namespace ruby::filerift
