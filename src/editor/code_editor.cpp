// ============================================================================
// code_editor.cpp — Professional Desktop Code Editor (Ruby GG Theme Edition)
// ============================================================================

#include "code_editor.h"
#include "studio/studio_theme.h"
#include "ruby/editor/filerift_highlighter.h"
#include <QPainter>
#include <QTextBlock>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QShortcut>
#include <QFontDatabase>

// ─── CodeEditorWidget ───────────────────────────────────────────────────────
CodeEditorWidget::CodeEditorWidget(QWidget* parent)
    : QPlainTextEdit(parent)
{
    m_line_number_area = new LineNumberArea(this);

    // Font setup: JetBrains Mono 13pt
    QFont mono("JetBrains Mono");
    mono.setStyleHint(QFont::Monospace);
    mono.setPointSize(13);
    setFont(mono);

    // Default tabs for indentation with compact 4-space equivalent tab stop width
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);

    // Styling
    setStyleSheet(
        "QPlainTextEdit { "
        "  background-color: #0C1018; "
        "  color: #F0F6FC; "
        "  border: 1px solid #1F2838; "
        "  border-radius: 4px; "
        "  padding: 4px; "
        "  selection-background-color: #E94560; "
        "  selection-color: #FFFFFF; "
        "}"
    );

    connect(this, &QPlainTextEdit::blockCountChanged, this, &CodeEditorWidget::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest, this, &CodeEditorWidget::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &CodeEditorWidget::highlightCurrentLine);

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

int CodeEditorWidget::lineNumberAreaWidth() {
    int digits = 1;
    int max_val = qMax(1, blockCount());
    while (max_val >= 10) {
        max_val /= 10;
        ++digits;
    }
    int space = 18 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
    return space;
}

void CodeEditorWidget::updateLineNumberAreaWidth(int /* newBlockCount */) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditorWidget::updateLineNumberArea(const QRect& rect, int dy) {
    if (dy) {
        m_line_number_area->scroll(0, dy);
    } else {
        m_line_number_area->update(0, rect.y(), m_line_number_area->width(), rect.height());
    }

    if (rect.contains(viewport()->rect())) {
        updateLineNumberAreaWidth(0);
    }
}

void CodeEditorWidget::resizeEvent(QResizeEvent* event) {
    QPlainTextEdit::resizeEvent(event);
    QRect cr = contentsRect();
    m_line_number_area->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditorWidget::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> extra_selections;

    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        selection.format.setBackground(QColor(0x14, 0x1A, 0x26));
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extra_selections.append(selection);
    }

    setExtraSelections(extra_selections);
}

void CodeEditorWidget::lineNumberAreaPaintEvent(QPaintEvent* event) {
    QPainter painter(m_line_number_area);
    painter.fillRect(event->rect(), QColor(0x0A, 0x0D, 0x14)); // deep obsidian gutter

    // Right border divider
    painter.setPen(QColor(0x1F, 0x28, 0x38));
    painter.drawLine(m_line_number_area->width() - 1, event->rect().top(),
                     m_line_number_area->width() - 1, event->rect().bottom());

    QTextBlock block = firstVisibleBlock();
    int block_num = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    int cur_line = textCursor().blockNumber();

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString num_str = QString::number(block_num + 1);
            if (block_num == cur_line) {
                painter.setPen(QColor(0xF0, 0xF6, 0xFC)); // active line number bold white
                QFont f = font();
                f.setBold(true);
                painter.setFont(f);
            } else {
                painter.setPen(QColor(0x55, 0x60, 0x70)); // inactive line number muted slate
                painter.setFont(font());
            }

            painter.drawText(0, top, m_line_number_area->width() - 8, fontMetrics().height(),
                             Qt::AlignRight, num_str);
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++block_num;
    }
}

void CodeEditorWidget::zoom_font(int delta) {
    if (delta > 0) zoomIn(delta);
    else if (delta < 0) zoomOut(-delta);
    QFont f = font();
    int cur = f.pointSize() > 0 ? f.pointSize() : 13;
    int target = std::clamp(cur + delta, 8, 40);
    if (target == cur) return;
    f.setPointSize(target);
    setFont(f);
    if (document()) {
        document()->setDefaultFont(f);
    }
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);
    updateLineNumberAreaWidth(0);
}

void CodeEditorWidget::wheelEvent(QWheelEvent* event) {
    if (event->modifiers() & Qt::ControlModifier) {
        int dy = event->angleDelta().y();
        if (dy != 0) {
            int steps = dy / 120;
            if (steps == 0) steps = (dy > 0 ? 1 : -1);
            zoom_font(steps);
            event->accept();
            return;
        }
    }
    QPlainTextEdit::wheelEvent(event);
}

void CodeEditorWidget::keyPressEvent(QKeyEvent* event) {
    // Tab key: insert tab character
    if (event->key() == Qt::Key_Tab && event->modifiers() == Qt::NoModifier) {
        insertPlainText("\t");
        return;
    }

    // Enter / Return: auto-indent to match previous line
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        QString line = textCursor().block().text();
        int indent_len = 0;
        while (indent_len < line.size() && line[indent_len].isSpace()) {
            ++indent_len;
        }
        QString indent = line.left(indent_len);

        // Extra indent after opening brace or keyword
        QString trimmed = line.trimmed();
        if (trimmed.endsWith('{') || trimmed.endsWith(':') || trimmed.endsWith("then") || trimmed.endsWith("do")) {
            indent += "\t";
        }

        QPlainTextEdit::keyPressEvent(event);
        insertPlainText(indent);
        return;
    }

    // Auto-close pairs: (), [], {}, "", ''
    const QString pairs = "()[]{}\"\"''";
    QString text = event->text();
    if (!text.isEmpty()) {
        for (int i = 0; i < pairs.size(); i += 2) {
            if (text[0] == pairs[i]) {
                QPlainTextEdit::keyPressEvent(event);
                insertPlainText(QString(pairs[i + 1]));
                moveCursor(QTextCursor::Left);
                return;
            }
        }
    }

    QPlainTextEdit::keyPressEvent(event);
}

// ─── TomlHighlighter ────────────────────────────────────────────────────────
TomlHighlighter::TomlHighlighter(QTextDocument* parent)
    : QSyntaxHighlighter(parent)
{
    // Section headers: [section] -> Ruby crimson bold
    Rule section;
    section.pattern = QRegularExpression(R"(^\[[\w.-]+\])");
    section.format.setForeground(QColor(0xE9, 0x45, 0x60));
    section.format.setFontWeight(QFont::Bold);
    m_rules.append(section);

    // Keys: key = -> Cyan neon bold
    Rule key;
    key.pattern = QRegularExpression(R"(^\s*([\w.-]+)\s*(?==))");
    key.format.setForeground(QColor(0x00, 0xD2, 0xFF));
    key.format.setFontWeight(QFont::Bold);
    m_rules.append(key);

    // Strings: "..." -> Emerald green
    Rule str;
    str.pattern = QRegularExpression(R"("""[\s\S]*?"""|"[^"\\]*(\\.[^"\\]*)*")");
    str.format.setForeground(QColor(0x3D, 0xB8, 0x4F));
    m_rules.append(str);

    // Numbers: -> Amber gold
    Rule num;
    num.pattern = QRegularExpression(R"(\b\d+(\.\d+)?\b)");
    num.format.setForeground(QColor(0xF5, 0x9E, 0x0B));
    m_rules.append(num);

    // Booleans: -> Amber gold bold
    Rule boolean;
    boolean.pattern = QRegularExpression(R"(\b(true|false)\b)");
    boolean.format.setForeground(QColor(0xF5, 0x9E, 0x0B));
    boolean.format.setFontWeight(QFont::Bold);
    m_rules.append(boolean);

    // Comments: # ... -> Muted slate italic
    Rule comment;
    comment.pattern = QRegularExpression(R"(#.*$)");
    comment.format.setForeground(QColor(0x6E, 0x76, 0x81));
    comment.format.setFontItalic(true);
    m_rules.append(comment);
}

void TomlHighlighter::highlightBlock(const QString& text) {
    for (const auto& rule : m_rules) {
        auto it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            auto match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }
}

// ─── StudioCodeEditor ───────────────────────────────────────────────────────
StudioCodeEditor::StudioCodeEditor(QWidget* parent)
    : QWidget(parent)
{
    setup_ui();
}

void StudioCodeEditor::setup_ui() {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(6, 6, 6, 4);
    root->setSpacing(4);

    // 1. Top Header Bar
    auto* header = new QHBoxLayout;
    header->setSpacing(8);

    m_lang_badge = new QLabel("[TXT]");
    m_lang_badge->setStyleSheet(
        "background: #141A26; color: #00D2FF; border: 1px solid #1F2838; "
        "border-radius: 3px; padding: 2px 6px; font-weight: bold; font-size: 10px;"
    );

    m_file_title = new QLabel("Untitled");
    m_file_title->setStyleSheet("font-size: 12px; font-weight: bold; color: #F0F6FC;");

    m_dirty_dot = new QLabel("");
    m_dirty_dot->setStyleSheet("color: #F59E0B; font-size: 14px; font-weight: bold;");

    header->addWidget(m_lang_badge);
    header->addWidget(m_file_title);
    header->addWidget(m_dirty_dot);
    header->addStretch();

    // Search button
    m_btn_search = new QPushButton(" Find");
    m_btn_search->setIcon(StudioTheme::fa_icon("\xef\x80\x82", QColor(0xF0, 0xF6, 0xFC), 12));
    m_btn_search->setFixedHeight(28);
    connect(m_btn_search, &QPushButton::clicked, this, &StudioCodeEditor::toggle_search_bar);
    header->addWidget(m_btn_search);

    // Save button
    m_btn_save = new QPushButton(" Save");
    m_btn_save->setIcon(StudioTheme::fa_icon("\xef\x83\x87", QColor(0xF0, 0xF6, 0xFC), 12));
    m_btn_save->setFixedHeight(28);
    m_btn_save->setToolTip("Save and push changes to device (Ctrl+S)");
    connect(m_btn_save, &QPushButton::clicked, this, &StudioCodeEditor::save_file);
    header->addWidget(m_btn_save);

    root->addLayout(header);

    // 2. Inline Search Bar (Hidden by default)
    m_search_bar = new QWidget(this);
    m_search_bar->setVisible(false);
    m_search_bar->setStyleSheet("background: #141A26; border: 1px solid #1F2838; border-radius: 4px; padding: 2px;");

    auto* s_layout = new QHBoxLayout(m_search_bar);
    s_layout->setContentsMargins(6, 4, 6, 4);
    s_layout->setSpacing(6);

    auto* s_lbl = new QLabel("Find:");
    s_lbl->setStyleSheet("color: #8B949E; font-size: 11px;");
    s_layout->addWidget(s_lbl);

    m_search_input = new QLineEdit;
    m_search_input->setPlaceholderText("Search text…");
    m_search_input->setFixedWidth(200);
    connect(m_search_input, &QLineEdit::returnPressed, this, &StudioCodeEditor::find_next);
    s_layout->addWidget(m_search_input);

    auto* btn_prev = new QPushButton("▲");
    btn_prev->setFixedSize(24, 24);
    connect(btn_prev, &QPushButton::clicked, this, &StudioCodeEditor::find_prev);
    s_layout->addWidget(btn_prev);

    auto* btn_next = new QPushButton("▼");
    btn_next->setFixedSize(24, 24);
    connect(btn_next, &QPushButton::clicked, this, &StudioCodeEditor::find_next);
    s_layout->addWidget(btn_next);

    m_match_case = new QCheckBox("Match Case");
    s_layout->addWidget(m_match_case);

    s_layout->addStretch();

    auto* btn_close = new QPushButton("✕");
    btn_close->setFixedSize(24, 24);
    btn_close->setStyleSheet("QPushButton { border: none; background: transparent; color: #8B949E; font-size: 12px; }"
                            "QPushButton:hover { color: #FFFFFF; }");
    connect(btn_close, &QPushButton::clicked, m_search_bar, &QWidget::hide);
    s_layout->addWidget(btn_close);

    root->addWidget(m_search_bar);

    // 3. Central Code Editor
    m_editor = new CodeEditorWidget(this);
    root->addWidget(m_editor, 1);

    // 4. Bottom Status Bar
    auto* status = new QHBoxLayout;
    status->setContentsMargins(4, 2, 4, 0);

    m_status_pos = new QLabel("Ln 1, Col 1");
    m_status_pos->setStyleSheet("color: #8B949E; font-size: 10px;");
    status->addWidget(m_status_pos);

    status->addStretch();

    m_status_info = new QLabel("UTF-8  |  Spaces: 4");
    m_status_info->setStyleSheet("color: #8B949E; font-size: 10px;");
    status->addWidget(m_status_info);

    root->addLayout(status);

    // Shortcuts
    auto* sc_find = new QShortcut(QKeySequence::Find, this);
    connect(sc_find, &QShortcut::activated, this, &StudioCodeEditor::toggle_search_bar);

    auto* sc_save = new QShortcut(QKeySequence::Save, this);
    connect(sc_save, &QShortcut::activated, this, &StudioCodeEditor::save_file);

    connect(m_editor, &QPlainTextEdit::textChanged, this, &StudioCodeEditor::on_text_changed);
    connect(m_editor, &QPlainTextEdit::cursorPositionChanged, this, &StudioCodeEditor::on_cursor_position_changed);
}

void StudioCodeEditor::toggle_search_bar() {
    bool show = !m_search_bar->isVisible();
    m_search_bar->setVisible(show);
    if (show) {
        m_search_input->setFocus();
        m_search_input->selectAll();
    } else {
        m_editor->setFocus();
    }
}

void StudioCodeEditor::find_next() {
    QString query = m_search_input->text();
    if (query.isEmpty()) return;

    QTextDocument::FindFlags flags;
    if (m_match_case->isChecked()) flags |= QTextDocument::FindCaseSensitively;

    bool found = m_editor->find(query, flags);
    if (!found) {
        // Wrap around from beginning
        m_editor->moveCursor(QTextCursor::Start);
        m_editor->find(query, flags);
    }
}

void StudioCodeEditor::find_prev() {
    QString query = m_search_input->text();
    if (query.isEmpty()) return;

    QTextDocument::FindFlags flags = QTextDocument::FindBackward;
    if (m_match_case->isChecked()) flags |= QTextDocument::FindCaseSensitively;

    bool found = m_editor->find(query, flags);
    if (!found) {
        // Wrap around from end
        m_editor->moveCursor(QTextCursor::End);
        m_editor->find(query, flags);
    }
}

void StudioCodeEditor::on_text_changed() {
    if (m_is_loading) return;
    if (!m_is_dirty) {
        m_is_dirty = true;
        m_dirty_dot->setText("●");
        emit dirtyChanged(true);
    }
}

void StudioCodeEditor::on_cursor_position_changed() {
    QTextCursor cursor = m_editor->textCursor();
    int line = cursor.blockNumber() + 1;
    int col = cursor.columnNumber() + 1;
    m_status_pos->setText(QString("Ln %1, Col %2").arg(line).arg(col));
}

void StudioCodeEditor::attach_highlighter() {
    if (m_highlighter) {
        delete m_highlighter;
        m_highlighter = nullptr;
    }

    QString ext = QFileInfo(m_file_path).suffix().toLower();
    if (ext == "lua") {
        m_lang_badge->setText("[LUA]");
        m_lang_badge->setStyleSheet(
            "background: #141A26; color: #00D2FF; border: 1px solid #1F2838; "
            "border-radius: 3px; padding: 2px 6px; font-weight: bold; font-size: 10px;"
        );
        auto* hl = new ruby::filerift::FileRiftHighlighter(m_editor->document());
        hl->set_is_pure_lua(true);
        m_highlighter = hl;
    }
    else if (ext == "toml") {
        m_lang_badge->setText("[TOML]");
        m_lang_badge->setStyleSheet(
            "background: #141A26; color: #E94560; border: 1px solid #1F2838; "
            "border-radius: 3px; padding: 2px 6px; font-weight: bold; font-size: 10px;"
        );
        m_highlighter = new TomlHighlighter(m_editor->document());
    }
    else if (ext == "scl" || ext == "filerift") {
        m_lang_badge->setText("[SCL]");
        m_lang_badge->setStyleSheet(
            "background: #141A26; color: #3DB84F; border: 1px solid #1F2838; "
            "border-radius: 3px; padding: 2px 6px; font-weight: bold; font-size: 10px;"
        );
        auto* hl = new ruby::filerift::FileRiftHighlighter(m_editor->document());
        hl->set_is_pure_lua(false);
        m_highlighter = hl;
    }
    else {
        m_lang_badge->setText("[TXT]");
        m_lang_badge->setStyleSheet(
            "background: #141A26; color: #8B949E; border: 1px solid #1F2838; "
            "border-radius: 3px; padding: 2px 6px; font-weight: bold; font-size: 10px;"
        );
    }
}

bool StudioCodeEditor::load_file(const QString& file_path) {
    m_file_path = file_path;
    QFileInfo fi(file_path);
    m_file_title->setText(fi.fileName());

    QFile f(file_path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return false;
    }

    m_is_loading = true;
    QTextStream in(&f);
    m_editor->setPlainText(in.readAll());
    f.close();
    m_is_loading = false;

    attach_highlighter();

    m_is_dirty = false;
    m_dirty_dot->setText("");
    emit dirtyChanged(false);
    return true;
}

bool StudioCodeEditor::save_file() {
    if (m_file_path.isEmpty()) return false;

    QFile f(m_file_path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        return false;
    }

    QTextStream out(&f);
    out << m_editor->toPlainText();
    f.close();

    m_is_dirty = false;
    m_dirty_dot->setText("");
    emit dirtyChanged(false);
    emit fileSaved(m_file_path);
    return true;
}
