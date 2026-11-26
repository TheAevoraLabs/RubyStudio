#pragma once
// ============================================================================
// code_editor.h — Professional Desktop Code Editor (Ruby GG Theme Edition)
//   Features line numbers gutter, current line highlight, syntax highlighting
//   for Lua / TOML / FileRift SCL, search/replace bar, smart auto-indent,
//   and direct Push-to-Device action.
// ============================================================================

#include <QWidget>
#include <QPlainTextEdit>
#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

class LineNumberArea;

// ─── CodeEditorWidget: PlainTextEdit with Line Numbers & Active Line Highlighting
class CodeEditorWidget : public QPlainTextEdit {
    Q_OBJECT

public:
    explicit CodeEditorWidget(QWidget* parent = nullptr);

    void lineNumberAreaPaintEvent(QPaintEvent* event);
    int lineNumberAreaWidth();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

public:
    void zoom_font(int delta);

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);
    void highlightCurrentLine();
    void updateLineNumberArea(const QRect& rect, int dy);

private:
    LineNumberArea* m_line_number_area;
};

// ─── LineNumberArea: Gutter Widget ──────────────────────────────────────────
class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(CodeEditorWidget* editor) : QWidget(editor), m_editor(editor) {}

    QSize sizeHint() const override {
        return QSize(m_editor->lineNumberAreaWidth(), 0);
    }

protected:
    void paintEvent(QPaintEvent* event) override {
        m_editor->lineNumberAreaPaintEvent(event);
    }

private:
    CodeEditorWidget* m_editor;
};

// ─── TomlHighlighter: Syntax Highlighting for TOML files ─────────────────────
class TomlHighlighter : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit TomlHighlighter(QTextDocument* parent = nullptr);

protected:
    void highlightBlock(const QString& text) override;

private:
    struct Rule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };
    QVector<Rule> m_rules;
};

// ─── StudioCodeEditor: Full Desktop Editor Component with Header & Status Bar ─
class StudioCodeEditor : public QWidget {
    Q_OBJECT

public:
    explicit StudioCodeEditor(QWidget* parent = nullptr);

    bool load_file(const QString& file_path);
    bool save_file();

    const QString& file_path() const { return m_file_path; }
    bool is_dirty() const { return m_is_dirty; }
    CodeEditorWidget* editor_widget() const { return m_editor; }

signals:
    void fileSaved(const QString& path);
    void pushRequested(const QString& path);
    void dirtyChanged(bool dirty);

private slots:
    void on_text_changed();
    void on_cursor_position_changed();
    void toggle_search_bar();
    void find_next();
    void find_prev();

private:
    void setup_ui();
    void attach_highlighter();

    QString m_file_path;
    bool m_is_dirty = false;
    bool m_is_loading = false;

    // Header widgets
    QLabel* m_lang_badge = nullptr;
    QLabel* m_file_title = nullptr;
    QLabel* m_dirty_dot = nullptr;
    QPushButton* m_btn_search = nullptr;
    QPushButton* m_btn_save = nullptr;

    // Search bar widgets
    QWidget* m_search_bar = nullptr;
    QLineEdit* m_search_input = nullptr;
    QCheckBox* m_match_case = nullptr;

    // Editor & status
    CodeEditorWidget* m_editor = nullptr;
    QLabel* m_status_pos = nullptr;
    QLabel* m_status_info = nullptr;

    QSyntaxHighlighter* m_highlighter = nullptr;
};
