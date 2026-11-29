// ============================================================================
// script_ide_widget.cpp — Implementation of the Script IDE & Code Editor
//
// Performance charter (src/ruby/RUBY_PERF_CHARTER.md):
//   - Whole-file decode / analysis / indexing never runs on the GUI thread.
//   - Small files load synchronously; medium files stream into the document in
//     bounded time-slices; huge files are virtualized (visible window only,
//     full text stays in the RAM VirtualTextBuffer).
//   - Semantic analysis runs in background workers guarded by a generation
//     counter; results are cached per-session and persisted under ~/.ruby.
//   - Ctrl+F searches the RAM text with background occurrence counting.
// ============================================================================

#include "script_ide_widget.h"
#include "ruby/theme/ruby_theme.h"
#include <algorithm>
#include <thread>
#include <chrono>
#include <cstdio>
#include <QKeyEvent>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QScopedValueRollback>
#include <QPainter>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QFile>
#include <QTextStream>
#include <QFontDatabase>
#include <QAbstractItemView>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QVBoxLayout>
#include <QScrollBar>
#include <QFileInfo>
#include <QShortcut>
#include <QElapsedTimer>
#include <QLineEdit>
#include <QCheckBox>
#include <QToolButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSaveFile>
#include <QPushButton>
#include "tools/scene_loader.h"
#include <QCryptographicHash>
#include <QInputDialog>
#include <climits>
#include "filerift_document.h"

#include <cstdio>
#include "../database/engine_catalog.h"
#include "../database/swordigo_engine_db.h"
#include "../database/filerift_ls.h"

namespace ruby::editor {

QHash<QString, QSet<qsizetype>> ScriptIDEWidget::s_saved_folds_by_path;

// ─── Tunables (Charter thresholds) ─────────────────────────────────────────
namespace {
constexpr qsizetype kSyncMaxLines = 6000;                 // sync materialize + small analysis
constexpr qsizetype kSyncMaxChars = 3 * 1024 * 1024;      // 3 MB UTF-16 (~1.5 MB text)
constexpr qsizetype kStreamChunkChars = 4 * 1024 * 1024;  // per time-slice budget
constexpr qsizetype kStreamMaxChars = 64 * 1024 * 1024;   // 64 MB UTF-16 => virtualize
constexpr qsizetype kAnalysisCapLines = 250000;           // above: skip semantic analysis
constexpr qsizetype kLSMaxLines = 50000;                  // above: disable completer/LS
constexpr qsizetype kWindowCapacity = 6000;               // virtual window lines
constexpr int kFindCountSyncMaxChars = 8 * 1024 * 1024;   // count off-thread above this

qsizetype env_lines(const char* var, qsizetype fallback) {
    const QByteArray v = qgetenv(var);
    if (v.isEmpty()) return fallback;
    bool ok = false;
    const qlonglong n = v.toLongLong(&ok);
    return (ok && n > 0) ? static_cast<qsizetype>(n) : fallback;
}

// Verbose worker/load tracing; off unless RUBY_GG_DEBUG=1 is set.
bool gg_debug() {
    static const bool on = qEnvironmentVariableIntValue("RUBY_GG_DEBUG") != 0;
    return on;
}
} // namespace

qsizetype ScriptIDEWidget::virtual_min_lines() {
    return env_lines("RUBY_GG_VIRTUAL_MIN_LINES", 200000);
}

qsizetype ScriptIDEWidget::stream_max_lines() {
    return env_lines("RUBY_GG_STREAM_MAX_LINES", 200000);
}

// ─── Line Number Area ───────────────────────────────────────────────────────
LineNumberArea::LineNumberArea(ScriptIDEWidget* editor) : QWidget(editor), m_editor(editor) {}

QSize LineNumberArea::sizeHint() const {
    return QSize(m_editor->lineNumberAreaWidth(), 0);
}

void LineNumberArea::paintEvent(QPaintEvent* event) {
    m_editor->lineNumberAreaPaintEvent(event);
}

void LineNumberArea::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton)
        m_editor->lineNumberAreaClick(qRound(event->position().x()), qRound(event->position().y()));
    else
        QWidget::mousePressEvent(event);
}

namespace {
enum class FoldKind { None, Bytecode, LuaFence, BraceBlock, LuaFunc };

FoldKind ClassifyFoldOpener(const QString& line) {
    const auto text = line.trimmed();
    if (text == QStringLiteral("bytecode {"))
        return FoldKind::Bytecode;
    static const QRegularExpression lua(QStringLiteral(R"(^(`{3,})lua(?:[ \t]+crlf)?(?:[ \t]+no-final-newline)?$)"));
    if (lua.match(text).hasMatch())
        return FoldKind::LuaFence;
    if (text.endsWith(QLatin1Char('{')) && !text.startsWith(QLatin1Char('#')) && !text.startsWith(QStringLiteral("//")))
        return FoldKind::BraceBlock;
    if (text.startsWith(QStringLiteral("function ")) || text.startsWith(QStringLiteral("local function ")))
        return FoldKind::LuaFunc;
    return FoldKind::None;
}

QString FoldTerminator(const QString& line) {
    const auto text = line.trimmed();
    if (text == QStringLiteral("bytecode {"))
        return QStringLiteral("}");
    static const QRegularExpression lua(QStringLiteral(R"(^(`{3,})lua(?:[ \t]+crlf)?(?:[ \t]+no-final-newline)?$)"));
    return lua.match(text).captured(1);
}

// Bytecode can fit on one visible header row. Keep the closing fence for Lua/blocks.
QTextBlock LastFoldedBlock(const QTextBlock& opener) {
    const FoldKind kind = ClassifyFoldOpener(opener.text());
    if (kind == FoldKind::None)
        return {};
    if (kind == FoldKind::Bytecode) {
        for (auto block = opener.next(); block.isValid(); block = block.next()) {
            const auto text = block.text().trimmed();
            if (text == QStringLiteral("}"))
                return block;
            if (!text.isEmpty() && !text.startsWith(QLatin1Char('"')) && !text.startsWith(QLatin1Char('#')))
                break;
        }
        return {};
    }
    if (kind == FoldKind::LuaFence) {
        const auto terminator = FoldTerminator(opener.text());
        for (auto block = opener.next(); block.isValid(); block = block.next()) {
            if (block.text().trimmed() == terminator)
                return block.previous();
        }
        return {};
    }
    if (kind == FoldKind::BraceBlock) {
        int depth = 0;
        int checked = 0;
        for (auto block = opener; block.isValid() && checked < 2000; block = block.next(), ++checked) {
            const QString t = block.text();
            for (const QChar c : t) {
                if (c == QLatin1Char('{')) ++depth;
                else if (c == QLatin1Char('}')) --depth;
            }
            if (depth <= 0 && block != opener)
                return block.previous();
        }
        return {};
    }
    if (kind == FoldKind::LuaFunc) {
        int depth = 1;
        int checked = 0;
        for (auto block = opener.next(); block.isValid() && checked < 1000; block = block.next(), ++checked) {
            const QString t = block.text().trimmed();
            if (t.startsWith(QStringLiteral("function ")) || t.startsWith(QStringLiteral("local function ")) ||
                t.startsWith(QStringLiteral("if ")) || t.startsWith(QStringLiteral("for ")) ||
                t.startsWith(QStringLiteral("while ")) || t.endsWith(QStringLiteral(" do")) ||
                t.endsWith(QStringLiteral(" then"))) {
                ++depth;
            }
            if (t == QStringLiteral("end") || t.startsWith(QStringLiteral("end ")) || t.startsWith(QStringLiteral("end)"))) {
                --depth;
                if (depth <= 0)
                    return block.previous();
            }
        }
        return {};
    }
    return {};
}

void SetFoldVisibility(QTextBlock first, const QTextBlock& last, bool fold) {
    for (auto block = first; block.isValid(); block = block.next()) {
        block.setVisible(!fold);
        block.setLineCount(fold ? 0 : 1);
        if (block == last)
            break;
    }
}
} // namespace

// ─── Script IDE Widget ──────────────────────────────────────────────────────
ScriptIDEWidget::~ScriptIDEWidget() {
    if (m_poll_timer) m_poll_timer->stop();
    if (m_analysis_timer) m_analysis_timer->stop();
    if (m_stream_timer) m_stream_timer->stop();
    if (m_find_debounce) m_find_debounce->stop();
    cancel_pending_workers();

    // Never stall GUI thread on dialog close
    std::unique_lock<std::mutex> lk(m_worker_mutex);
    m_worker_cv.wait_for(lk, std::chrono::milliseconds(50),
                         [this]() { return m_worker_count == 0; });
}

void ScriptIDEWidget::spawn_worker(std::function<void()> fn) {
    if (gg_debug()) fprintf(stderr, "[spawn_worker] count++\n");
    {
        std::lock_guard<std::mutex> lk(m_worker_mutex);
        ++m_worker_count;
    }
    std::thread worker([this, fn = std::move(fn)]() {
        if (gg_debug()) fprintf(stderr, "[spawn_worker] thread running\n");
        try {
            fn();
        } catch (...) {
            fprintf(stderr, "[spawn_worker] fn threw\n");
        }
        if (gg_debug()) fprintf(stderr, "[spawn_worker] thread done\n");
        notify_worker_done();
    });
    worker.detach();
}

void ScriptIDEWidget::notify_worker_done() {
    {
        std::lock_guard<std::mutex> lk(m_worker_mutex);
        --m_worker_count;
    }
    m_worker_cv.notify_all();
}

void ScriptIDEWidget::poke_poll_timer() {
    // The poll timer is always running (cheap empty checks); nothing to do.
}

void ScriptIDEWidget::deliver_decode_result() {
    std::shared_ptr<DecodeResult> r;
    {
        std::lock_guard<std::mutex> lk(m_result_mutex);
        r = std::move(m_decode_result);
        m_decode_result.reset();
    }
    if (!r) return;
    if (gg_debug())
        fprintf(stderr, "[deliverDecode] ok=%d gen=%llu cur=%llu\n",
                (int)r->ok, (unsigned long long)r->gen, (unsigned long long)m_gen);
    m_busy_loading = false;               // always release the loading latch
    if (r->gen != m_gen) return;          // superseded before decode finished
    if (!r->ok) return;
    adopt_loaded_text(std::move(r->content), r->path, r->type, !r->type.isEmpty());
}

void ScriptIDEWidget::deliver_analysis_result() {
    std::shared_ptr<AnalysisPack> p;
    {
        std::lock_guard<std::mutex> lk(m_result_mutex);
        p = std::move(m_analysis_pack);
        m_analysis_pack.reset();
    }
    if (!p) return;
    m_analysis_running = false;
    if (p->gen != m_gen) return;          // stale — a newer document replaced this
    m_analysis_result = *p->res;
    m_diagnostics = *p->diags;
    report_diagnostics_to_highlighter();
    emit analysisCompleted(p->errors, p->warnings);
}

void ScriptIDEWidget::deliver_find_result() {
    std::shared_ptr<FindPack> p;
    {
        std::lock_guard<std::mutex> lk(m_result_mutex);
        p = std::move(m_find_pack);
        m_find_pack.reset();
    }
    if (!p) return;
    m_find_counting = false;
    if (p->gen != m_gen) return;
    m_find_last_count = p->count;
    if (m_find_count) m_find_count->setText(QString("0 / %1").arg(p->count));
}

void ScriptIDEWidget::poll_worker_results() {
    if (gg_debug()) fprintf(stderr, "[poll]\n");
    deliver_decode_result();
    deliver_analysis_result();
    deliver_find_result();
}

ScriptIDEWidget::ScriptIDEWidget(QWidget* parent) : QPlainTextEdit(parent) {
    m_line_number_area = new LineNumberArea(this);

    // JetBrains Mono font, 13pt default
    QFont font("JetBrains Mono");
    font.setStyleHint(QFont::Monospace);
    font.setPointSize(13);
    setFont(font);
    document()->setDocumentMargin(10.0);

    // Default tabs for indentation with compact 4-space equivalent tab stop width
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);

    // Virtualization-friendly layout: no wrap keeps per-line layout O(1).
    setLineWrapMode(QPlainTextEdit::NoWrap);

    // FileRift TextMate-fidelity syntax highlighter
    m_highlighter = new ruby::filerift::FileRiftHighlighter(document());
    m_highlighter->set_light_theme(ruby::theme::get_current_theme() == ruby::theme::ThemeId::LightStudio);

    // Breadcrumb outline bar
    m_breadcrumb_bar = new QLabel(this);
    m_breadcrumb_bar->setObjectName(QStringLiteral("EditorBreadcrumb"));
    m_breadcrumb_bar->setText(QStringLiteral("  Ready"));
    m_breadcrumb_bar->setStyleSheet(
        QStringLiteral("background-color: #1a1d23; color: #8b949e; border-bottom: 1px solid #2b303a; padding: 2px 10px; font-size: 11px;"));

    // Structured autocompletion model & popup (KTextEditor-inspired)
    m_completion_model = new CompletionModel(this);
    m_completion_popup = new QListView(this);
    m_completion_popup->setWindowFlags(Qt::ToolTip);
    m_completion_popup->setObjectName(QStringLiteral("SourceCompletion"));
    m_completion_popup->setModel(m_completion_model);
    m_completion_popup->setItemDelegate(new CompletionDelegate(m_completion_popup));
    m_completion_popup->setFont(QFont(QStringLiteral("JetBrains Mono"), 10));
    m_completion_popup->setUniformItemSizes(true);
    m_completion_popup->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_completion_popup->setFocusPolicy(Qt::NoFocus);
    m_completion_popup->setStyleSheet(
        QStringLiteral("QListView { background-color: #1c2026; border: 1px solid #3e4451; border-radius: 4px; outline: 0; }"));
    m_completion_popup->hide();

    m_completion_doc = new QLabel(this, Qt::ToolTip);
    m_completion_doc->setWordWrap(true);
    m_completion_doc->setTextFormat(Qt::RichText);
    m_completion_doc->setMaximumWidth(360);
    m_completion_doc->setStyleSheet(
        QStringLiteral("QLabel { background-color: #1e2227; color: #abb2bf; border: 1px solid #3e4451; border-radius: 6px; padding: 8px 10px; font-size: 11px; }"));
    m_completion_doc->hide();

    connect(m_completion_popup, &QListView::clicked, this, &ScriptIDEWidget::insertCompletionIndex);
    connect(m_completion_popup->selectionModel(), &QItemSelectionModel::currentChanged,
            this, [this](const QModelIndex&, const QModelIndex&) { update_completion_doc_popup(); });

    // Debounced semantic analysis timer (150ms)
    m_analysis_timer = new QTimer(this);
    m_analysis_timer->setSingleShot(true);
    m_analysis_timer->setInterval(150);
    connect(m_analysis_timer, &QTimer::timeout, this, &ScriptIDEWidget::start_background_analysis);
    connect(this, &QPlainTextEdit::textChanged, this, &ScriptIDEWidget::onDocumentTextChanged);
    connect(document(), &QTextDocument::contentsChange, this, [this](int position, int removed, int) {
        if (m_materializing || m_busy_loading || !m_foldedSourceBlocks)
            return;
        const auto block = document()->findBlock(position);
        const auto next = block.next();
        const auto previous = block.previous();
        if (!block.isValid() || (block.isVisible() && (!next.isValid() || next.isVisible()) &&
                                (!removed || !previous.isValid() || previous.isVisible())))
            return;
        QTimer::singleShot(0, this, [this, generation = m_gen] {
            if (generation == m_gen && !load_in_progress()) {
                unfold_source_blocks();
                collapse_bytecode_blocks();
            }
        });
    });

    connect(this, &QPlainTextEdit::blockCountChanged, this, &ScriptIDEWidget::updateLineNumberAreaWidth);
    connect(this, &QPlainTextEdit::updateRequest, this, &ScriptIDEWidget::updateLineNumberArea);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &ScriptIDEWidget::highlightCurrentLine);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &ScriptIDEWidget::update_breadcrumb);
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, [this]() {
        if (!m_ghost_text.isEmpty() && textCursor().position() != m_ghost_pos) {
            dismiss_ghost_text();
        }
    });

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();

    auto* goto_def_sc = new QShortcut(QKeySequence(Qt::Key_F12), this);
    connect(goto_def_sc, &QShortcut::activated, this, &ScriptIDEWidget::go_to_definition);
    auto* peek_def_sc = new QShortcut(QKeySequence(Qt::ALT | Qt::Key_F12), this);
    connect(peek_def_sc, &QShortcut::activated, this, &ScriptIDEWidget::peek_definition);
    auto* sig_help_sc = new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Space), this);
    connect(sig_help_sc, &QShortcut::activated, this, &ScriptIDEWidget::show_signature_help);

    // Progressive stream loader
    m_stream_timer = new QTimer(this);
    m_stream_timer->setSingleShot(false);
    m_stream_timer->setInterval(0);
    connect(m_stream_timer, &QTimer::timeout, this, &ScriptIDEWidget::stream_more);

    // Virtual-mode window paging (whole-file scrollbar mapping)
    connect(verticalScrollBar(), &QScrollBar::valueChanged,
            this, &ScriptIDEWidget::on_slider_value_changed);
    connect(verticalScrollBar(), &QScrollBar::sliderPressed,
            this, &ScriptIDEWidget::on_slider_pressed);
    connect(verticalScrollBar(), &QScrollBar::sliderReleased,
            this, &ScriptIDEWidget::on_slider_released);

    // JetBrains-style Quick Documentation: Ctrl+Q and F1
    auto* quick_doc_shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quick_doc_shortcut, &QShortcut::activated, this, &ScriptIDEWidget::showQuickDoc);
    auto* f1_shortcut = new QShortcut(QKeySequence(Qt::Key_F1), this);
    connect(f1_shortcut, &QShortcut::activated, this, &ScriptIDEWidget::showQuickDoc);

    // Ctrl+F find bar, Ctrl+G go-to-line
    auto* find_shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F), this);
    connect(find_shortcut, &QShortcut::activated, this, &ScriptIDEWidget::toggle_find_bar);
    auto* goto_shortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_G), this);
    connect(goto_shortcut, &QShortcut::activated, this, [this]() {
        const int cur = textCursor().blockNumber() + 1 + (m_virtual_mode ? static_cast<int>(m_win_start) : 0);
        bool ok = false;
        const int line = QInputDialog::getInt(this, "Go to Line", "Line number (1-based):",
                                              cur, 1, 2000000000, 1, &ok);
        if (ok) jump_to_line(line);
    });
    connect(goto_shortcut, &QShortcut::activatedAmbiguously, this, [this]() {
        const int cur = textCursor().blockNumber() + 1 + (m_virtual_mode ? static_cast<int>(m_win_start) : 0);
        bool ok = false;
        const int line = QInputDialog::getInt(this, "Go to Line", "Line number (1-based):",
                                              cur, 1, 2000000000, 1, &ok);
        if (ok) jump_to_line(line);
    });

    // Find bar UI (hidden until Ctrl+F)
    m_find_bar = new QWidget(this);
    m_find_bar->setObjectName("RubyFindBar");
    auto* find_layout = new QHBoxLayout(m_find_bar);
    find_layout->setContentsMargins(6, 4, 6, 4);
    find_layout->setSpacing(4);
    auto* find_label = new QLabel("Find:", m_find_bar);
    find_layout->addWidget(find_label);
    m_find_edit = new QLineEdit(m_find_bar);
    m_find_edit->setMinimumWidth(180);
    m_find_edit->setClearButtonEnabled(true);
    find_layout->addWidget(m_find_edit, 1);
    m_find_case = new QCheckBox("Aa", m_find_bar);
    m_find_case->setToolTip("Match case");
    find_layout->addWidget(m_find_case);
    m_find_prev = new QToolButton(m_find_bar);
    m_find_prev->setText("▲");
    m_find_prev->setToolTip("Previous (Shift+Enter)");
    find_layout->addWidget(m_find_prev);
    m_find_next = new QToolButton(m_find_bar);
    m_find_next->setText("▼");
    m_find_next->setToolTip("Next (Enter)");
    find_layout->addWidget(m_find_next);
    m_find_count = new QLabel("", m_find_bar);
    m_find_count->setMinimumWidth(56);
    find_layout->addWidget(m_find_count);
    m_find_close = new QToolButton(m_find_bar);
    m_find_close->setText("✕");
    m_find_close->setToolTip("Close (Esc)");
    find_layout->addWidget(m_find_close);
    m_find_bar->hide();
    layout_find_bar();

    m_find_debounce = new QTimer(this);
    m_find_debounce->setSingleShot(true);
    m_find_debounce->setInterval(220);
    connect(m_find_debounce, &QTimer::timeout, this, &ScriptIDEWidget::schedule_find_count);
    connect(m_find_edit, &QLineEdit::textChanged, this, [this](const QString&) {
        m_find_last_needle.clear();          // force re-jump on next Enter
        if (m_find_debounce) m_find_debounce->start();
    });
    connect(m_find_edit, &QLineEdit::returnPressed, this, [this]() { find_next(false); });
    connect(m_find_next, &QToolButton::clicked, this, [this]() { find_next(false); });
    connect(m_find_prev, &QToolButton::clicked, this, [this]() { find_next(true); });
    connect(m_find_close, &QToolButton::clicked, this, &ScriptIDEWidget::toggle_find_bar);
    connect(m_find_case, &QCheckBox::toggled, this, [this](bool) {
        if (m_find_debounce) m_find_debounce->start();
    });

    // Result hand-off timer: drains worker payloads onto the GUI thread.
    m_poll_timer = new QTimer(this);
    m_poll_timer->setInterval(15);
    connect(m_poll_timer, &QTimer::timeout, this, &ScriptIDEWidget::poll_worker_results);
    m_poll_timer->start();
    if (gg_debug()) fprintf(stderr, "[ctor] poll timer id=%d\n", m_poll_timer->timerId());
}

int ScriptIDEWidget::breadcrumbHeight() const {
    return m_breadcrumb_bar ? 22 : 0;
}

int ScriptIDEWidget::lineNumberAreaWidth() {
    int digits = 2;
    int max_blocks = std::max(1, blockCount());
    if (m_virtual_mode && m_vbuf) {
        const qsizetype total = m_vbuf->line_count();
        if (total > max_blocks) max_blocks = static_cast<int>(std::min<qsizetype>(total, INT_MAX));
    }
    digits = 1;
    while (max_blocks >= 10) { max_blocks /= 10; ++digits; }
    if (digits < 2) digits = 2;
    // 3 separate gutter lanes: [diag 14px] + [line numbers] + [fold 18px] + padding
    const int numW = fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits;
    return 14 + 6 + numW + 6 + 18;
}

void ScriptIDEWidget::updateLineNumberAreaWidth(int /* newBlockCount */) {
    setViewportMargins(lineNumberAreaWidth(), breadcrumbHeight(), 0, 0);
}

void ScriptIDEWidget::updateLineNumberArea(const QRect& rect, int dy) {
    if (dy) {
        m_line_number_area->scroll(0, dy);
        highlightCurrentLine();
    } else {
        m_line_number_area->update(0, rect.y(), m_line_number_area->width(), rect.height());
    }

    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void ScriptIDEWidget::changeEvent(QEvent* event) {
    QPlainTextEdit::changeEvent(event);
    if (event->type() != QEvent::PaletteChange && event->type() != QEvent::StyleChange) return;
    if (!m_highlighter) return;
    const int theme = qApp->property(ruby::theme::kAppliedThemeProperty).toInt();
    m_highlighter->set_light_theme(theme == static_cast<int>(ruby::theme::ThemeId::LightStudio));
    highlightCurrentLine();
    if (m_line_number_area) m_line_number_area->update();
}

void ScriptIDEWidget::resizeEvent(QResizeEvent* e) {
    QPlainTextEdit::resizeEvent(e);
    QRect cr = contentsRect();
    const int gw = lineNumberAreaWidth();
    const int bh = breadcrumbHeight();
    if (m_breadcrumb_bar) {
        m_breadcrumb_bar->setGeometry(cr.left(), cr.top(), cr.width(), bh);
    }
    m_line_number_area->setGeometry(QRect(cr.left(), cr.top() + bh, gw, std::max(1, cr.height() - bh)));
    layout_find_bar();
}

void ScriptIDEWidget::layout_find_bar() {
    if (!m_find_bar) return;
    const QSize preferred = m_find_bar->sizeHint();
    const int available = std::max(1, width() - 16);
    const int barWidth = std::min(available, preferred.width());
    m_find_bar->setGeometry(width() - barWidth - 8, 8, barWidth, preferred.height());
}

void ScriptIDEWidget::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> extraSelections;
    const bool light = ruby::theme::get_current_theme() == ruby::theme::ThemeId::LightStudio;
    const QColor regionColor(light ? "#eff5fc" : "#182435");
    for (auto block = firstVisibleBlock(); block.isValid(); block = block.next()) {
        const auto top = blockBoundingGeometry(block).translated(contentOffset()).top();
        if (top > viewport()->height())
            break;
        if (!block.isVisible() || block.userState() <= 0)
            continue;
        QTextEdit::ExtraSelection region;
        region.cursor = QTextCursor(block);
        region.format.setBackground(regionColor);
        region.format.setProperty(QTextFormat::FullWidthSelection, true);
        extraSelections.append(region);
    }

    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        const QColor lineColor = palette().color(QPalette::AlternateBase);
        selection.format.setBackground(lineColor);
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }

    // Bracket matching around caret (bounded scan)
    const int pos = textCursor().position();
    const int docLen = document()->characterCount();
    auto matchBracketAt = [&](int p) -> int {
        if (p < 0 || p >= docLen) return -1;
        const QChar ch = document()->characterAt(p);
        QChar openCh, closeCh;
        int dir = 0;
        if (ch == QLatin1Char('(')) { openCh = ch; closeCh = QLatin1Char(')'); dir = 1; }
        else if (ch == QLatin1Char('[')) { openCh = ch; closeCh = QLatin1Char(']'); dir = 1; }
        else if (ch == QLatin1Char('{')) { openCh = ch; closeCh = QLatin1Char('}'); dir = 1; }
        else if (ch == QLatin1Char(')')) { openCh = QLatin1Char('('); closeCh = ch; dir = -1; }
        else if (ch == QLatin1Char(']')) { openCh = QLatin1Char('['); closeCh = ch; dir = -1; }
        else if (ch == QLatin1Char('}')) { openCh = QLatin1Char('{'); closeCh = ch; dir = -1; }
        else return -1;

        int depth = 1;
        int steps = 0;
        for (int i = p + dir; i >= 0 && i < docLen && steps < 4096; i += dir, ++steps) {
            const QChar c = document()->characterAt(i);
            if (dir > 0) {
                if (c == openCh) ++depth;
                else if (c == closeCh && --depth == 0) return i;
            } else {
                if (c == closeCh) ++depth;
                else if (c == openCh && --depth == 0) return i;
            }
        }
        return -1;
    };
    int b1 = pos;
    int b2 = matchBracketAt(b1);
    if (b2 < 0 && pos > 0) {
        b1 = pos - 1;
        b2 = matchBracketAt(b1);
    }
    if (b2 >= 0) {
        const QColor matchBg = light ? QColor(180, 215, 255, 160) : QColor(62, 92, 130, 170);
        for (int idx : {b1, b2}) {
            QTextEdit::ExtraSelection bs;
            QTextCursor bc(document());
            bc.setPosition(idx);
            bc.setPosition(idx + 1, QTextCursor::KeepAnchor);
            bs.cursor = bc;
            bs.format.setBackground(matchBg);
            bs.format.setFontWeight(QFont::Bold);
            extraSelections.append(bs);
        }
    }

    setExtraSelections(extraSelections);
}

void ScriptIDEWidget::lineNumberAreaPaintEvent(QPaintEvent* event) {
    QPainter painter(m_line_number_area);
    const QColor gutterBg = palette().color(QPalette::Window);
    painter.fillRect(event->rect(), gutterBg);

    const int w = m_line_number_area->width();
    const int diagLaneW = 14;
    const int foldLaneW = 18;
    const int foldLaneX = w - foldLaneW;
    const int numLaneX = diagLaneW + 2;
    const int numLaneW = std::max(10, foldLaneX - numLaneX - 4);

    // Subtle separator between gutter and editor
    painter.setPen(QColor(62, 68, 81, 110));
    painter.drawLine(w - 1, event->rect().top(), w - 1, event->rect().bottom());

    // Build visible-window diagnostic severity map
    const qsizetype base = m_virtual_mode ? m_win_start : 0;
    std::unordered_map<qsizetype, ruby::filerift::Diagnostic::Severity> diagByAbsLine;
    for (const auto& d : m_diagnostics) {
        auto it = diagByAbsLine.find(d.line);
        if (it == diagByAbsLine.end() || d.severity < it->second) {
            diagByAbsLine[d.line] = d.severity;
        }
    }

    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    const int currentBlockNum = textCursor().blockNumber();

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            const qsizetype abs = base + blockNumber;
            const int rowH = std::max(1, fontMetrics().height());

            // Lane 1: Diagnostics marker
            auto dit = diagByAbsLine.find(abs);
            if (dit != diagByAbsLine.end()) {
                QColor dc = (dit->second == ruby::filerift::Diagnostic::Error)
                                ? QColor("#e06c75")
                                : (dit->second == ruby::filerift::Diagnostic::Warning ? QColor("#e5c07b") : QColor("#61afef"));
                painter.setPen(Qt::NoPen);
                painter.setBrush(dc);
                const int cy = top + rowH / 2;
                painter.drawEllipse(QPoint(diagLaneW / 2 + 1, cy), 3, 3);
            }

            // Lane 2: Line number
            painter.setPen(blockNumber == currentBlockNum
                               ? palette().color(QPalette::Text)
                               : palette().color(QPalette::PlaceholderText));
            painter.drawText(numLaneX, top, numLaneW, rowH,
                             Qt::AlignRight | Qt::AlignVCenter, QString::number(abs + 1));

            // Lane 3: Folding chevron or Lua-region bar
            if (!FoldTerminator(block.text()).isEmpty()) {
                const bool collapsed = block.next().isValid() && !block.next().isVisible();
                painter.setPen(collapsed ? QColor("#61afef") : palette().color(QPalette::PlaceholderText));
                painter.drawText(foldLaneX, top, foldLaneW - 2, rowH, Qt::AlignCenter,
                                 collapsed ? QStringLiteral("▸") : QStringLiteral("▾"));
            } else if (block.userState() > 0) {
                painter.fillRect(foldLaneX + foldLaneW / 2 - 1, top, 2,
                                 std::max(1, bottom - top), palette().color(QPalette::Highlight));
            }
        }

        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void ScriptIDEWidget::lineNumberAreaClick(int x, int y) {
    const int w = m_line_number_area->width();
    if (x >= w - 20) {
        toggle_source_fold_at(y);
        return;
    }
    if (x < 18) {
        // Show diagnostics at clicked line
        auto block = firstVisibleBlock();
        while (block.isValid()) {
            const auto top = blockBoundingGeometry(block).translated(contentOffset()).top();
            if (top > y) break;
            if (block.isVisible() && y < top + blockBoundingRect(block).height()) {
                const qsizetype abs = (m_virtual_mode ? m_win_start : 0) + block.blockNumber();
                QStringList msgs;
                for (const auto& d : m_diagnostics) {
                    if (d.line == abs) msgs << QString::fromStdString(d.message);
                }
                if (!msgs.isEmpty()) {
                    QToolTip::showText(m_line_number_area->mapToGlobal(QPoint(x, y)),
                                       msgs.join(QStringLiteral("\n")), m_line_number_area);
                }
                return;
            }
            block = block.next();
        }
    }
}

void ScriptIDEWidget::set_source_fold(const QTextBlock& opener, bool fold) {
    const auto first = opener.next();
    const auto last = LastFoldedBlock(opener);
    if (!last.isValid() || last == opener || first.isVisible() == !fold)
        return;
    const int end = last.position() + last.length();
    if (fold && textCursor().position() >= first.position() && textCursor().position() < end)
        setTextCursor(QTextCursor(opener));
    const QScopedValueRollback<bool> paging(m_swap_pending, true);
    SetFoldVisibility(first, last, fold);
    m_foldedSourceBlocks += fold ? 1 : -1;
    const qsizetype absOpener = (m_virtual_mode ? m_win_start : 0) + opener.blockNumber();
    if (fold) m_folded_abs_lines.insert(absOpener);
    else m_folded_abs_lines.remove(absOpener);
    save_folds_for_current_file();
    document()->markContentsDirty(first.position(), end - first.position());
    highlightCurrentLine();
    viewport()->update();
    m_line_number_area->update();
}

void ScriptIDEWidget::save_folds_for_current_file() {
    if (!m_file_path.isEmpty()) {
        s_saved_folds_by_path[m_file_path] = m_folded_abs_lines;
    }
}

void ScriptIDEWidget::apply_saved_folds() {
    if (m_folded_abs_lines.isEmpty()) return;
    const qsizetype base = m_virtual_mode ? m_win_start : 0;
    const int count = document()->blockCount();
    for (qsizetype absLine : m_folded_abs_lines) {
        const qsizetype rel = absLine - base;
        if (rel >= 0 && rel < count) {
            QTextBlock blk = document()->findBlockByNumber(static_cast<int>(rel));
            if (blk.isValid() && !FoldTerminator(blk.text()).isEmpty()) {
                set_source_fold(blk, true);
            }
        }
    }
}

void ScriptIDEWidget::collapse_bytecode_blocks() {
    if (m_filerift_type.isEmpty() || m_highlighter->is_pure_lua())
        return;

    int firstChanged = -1;
    int endChanged = 0;
    for (auto block = document()->begin(); block.isValid(); block = block.next()) {
        if (!block.isVisible() || block.text().trimmed() != QStringLiteral("bytecode {") ||
            (block.previous().isValid() && block.previous().userState() > 0))
            continue;

        const auto first = block.next();
        const auto last = LastFoldedBlock(block);
        if (!last.isValid() || !first.isVisible())
            continue;

        SetFoldVisibility(first, last, true);
        ++m_foldedSourceBlocks;
        if (firstChanged < 0)
            firstChanged = first.position();
        endChanged = last.position() + last.length();
        block = last;
    }
    if (firstChanged >= 0) {
        const QScopedValueRollback<bool> paging(m_swap_pending, true);
        document()->markContentsDirty(firstChanged, endChanged - firstChanged);
        highlightCurrentLine();
        viewport()->update();
        m_line_number_area->update();
    }
}

void ScriptIDEWidget::reveal_source_block(const QTextBlock& block) {
    if (!block.isValid() || block.isVisible())
        return;
    auto opener = block.previous();
    while (opener.isValid() && !opener.isVisible())
        opener = opener.previous();
    if (opener.isValid())
        set_source_fold(opener, false);
}

void ScriptIDEWidget::unfold_source_blocks() {
    if (!m_foldedSourceBlocks)
        return;
    const QScopedValueRollback<bool> paging(m_swap_pending, true);
    for (auto block = document()->begin(); block.isValid(); block = block.next()) {
        if (!block.isVisible()) {
            block.setVisible(true);
            block.setLineCount(1);
        }
    }
    m_foldedSourceBlocks = 0;
    document()->markContentsDirty(0, document()->characterCount());
    viewport()->update();
    m_line_number_area->update();
}

void ScriptIDEWidget::toggle_source_fold_at(int y) {
    if (load_in_progress())
        return;
    auto block = firstVisibleBlock();
    while (block.isValid()) {
        const auto top = blockBoundingGeometry(block).translated(contentOffset()).top();
        if (top > y)
            return;
        if (block.isVisible() && y < top + blockBoundingRect(block).height()) {
            if (!block.previous().isValid() || block.previous().userState() <= 0)
                set_source_fold(block, block.next().isVisible());
            return;
        }
        block = block.next();
    }
}

void ScriptIDEWidget::onDocumentTextChanged() {
    // Ignore programmatic re-materialization (window paging / load).
    if (m_materializing) return;
    if (m_busy_loading) return;
    if (m_mode == LoadMode::Stream && !m_stream_done) return;

    ++m_doc_revision;
    if (m_mode == LoadMode::Virtual) {
        m_win_dirty = true;
        m_edited = true;
        if (m_analysis_timer) m_analysis_timer->start(600);
        return;
    }
    if (m_mode == LoadMode::Sync) {
        // Small docs: debounced analysis is cheap enough to re-run on edit.
        if (m_analysis_timer) m_analysis_timer->start(150);
    } else if (m_mode == LoadMode::Stream && m_stream_done) {
        if (m_analysis_timer) m_analysis_timer->start(400);
    }
}

void ScriptIDEWidget::trigger_analysis() {
    start_background_analysis();
}

std::string ScriptIDEWidget::file_ext_or_type() const {
    if (!m_filerift_type.isEmpty()) {
        return ::filerift::normalize_filetype(m_filerift_type.toStdString());
    }
    const std::string detected = ::filerift::detect_filetype(m_file_path.toStdString());
    if (!detected.empty()) return detected;
    QString ext = QFileInfo(m_file_path).suffix().toLower();
    if (ext.isEmpty()) ext = QStringLiteral("scene");
    return ext.toStdString();
}

QString ScriptIDEWidget::text_for_analysis() {
    if (m_virtual_mode && m_vbuf) {
        flush_window_to_buffer();
        return m_vbuf->text();
    }
    if (m_mode == LoadMode::Stream && m_stream_done) {
        // Document is the live source; extract once (bounded by stream cap).
        return toPlainText();
    }
    return toPlainText();
}

namespace {
void native_lua_regions(const std::string& source, ruby::filerift::AnalysisResult& analysis) {
#if AEVORA_HAS_RECAVER
    const auto ranges = Caver::FileRift::LuaRanges(source);
    if (!ranges.empty()) {
        const auto size = static_cast<std::size_t>(ranges.back().closingLine + 1);
        analysis.chunk_flag.assign(size, false);
        analysis.chunk_start.assign(size, false);
        analysis.chunk_end.assign(size, false);
        for (const auto& range : ranges) {
            analysis.chunk_start[range.openingLine] = true;
            analysis.chunk_end[range.closingLine] = true;
            for (int line = range.openingLine + 1; line < range.closingLine; ++line)
                analysis.chunk_flag[line] = true;
        }
    }
#else
    (void)source;
    (void)analysis;
#endif
}

std::vector<ruby::filerift::Diagnostic> native_diagnostics(const std::string& markup, const std::string& type) {
    try {
#if AEVORA_HAS_RECAVER
        if (!ruby::filerift::HasNativeBanner(markup)) {
            std::string error;
            if (!Caver::FileRift::CheckSource(markup, type, &error))
                throw std::runtime_error(error);
        } else
#endif
            ruby::filerift::EncodeDocument(markup, type);
        return {};
    } catch (const std::exception& e) {
        ruby::filerift::Diagnostic diagnostic;
        int line = 1, column = 1, offset = 0;
        std::sscanf(e.what(), "Line %d, column %d: %n", &line, &column, &offset);
        diagnostic.line = std::max(0, line - 1);
        std::size_t start = 0;
        for (int current = 1; current < line && start < markup.size(); ++current) {
            const auto next = markup.find('\n', start);
            start = next == std::string::npos ? markup.size() : next + 1;
        }
        const auto end = markup.find('\n', start);
        const auto bytes = std::min(static_cast<std::size_t>(std::max(0, column - 1)),
            (end == std::string::npos ? markup.size() : end) - start);
        diagnostic.start_col = static_cast<int>(QString::fromUtf8(markup.data() + start, bytes).size());
        diagnostic.length = 1;
        diagnostic.message = e.what() + offset;
        return {diagnostic};
    }
}
} // namespace

// ─── Small-file synchronous analysis (legacy fast path) ────────────────────
void ScriptIDEWidget::run_filerift_analysis() {
    if (m_busy_loading) return;
    const qsizetype lines = static_cast<qsizetype>(document()->blockCount());
    if (lines > kSyncMaxLines) return;   // routed to background analysis

    const QString text = toPlainText();
    if (text.isEmpty()) {
        m_diagnostics.clear();
        m_analysis_result = {};
        m_lines_cache.clear();
        if (m_highlighter) m_highlighter->set_diagnostics({});
        emit analysisCompleted(0, 0);
        return;
    }

    const QStringList qlines = text.split(QLatin1Char('\n'));
    m_lines_cache.clear();
    m_lines_cache.reserve(static_cast<size_t>(qlines.size()));
    for (const auto& ql : qlines) {
        m_lines_cache.push_back(ql.toStdString());
    }

    const std::string markup = text.toStdString();
    const auto type = file_ext_or_type();
    if (ruby::filerift::IsNativeDocument(markup, type)) {
        m_analysis_result = {};
        native_lua_regions(markup, m_analysis_result);
        m_diagnostics = native_diagnostics(markup, type);
    } else {
        m_analysis_result = ruby::filerift::FileRiftAnalyzer::analyze_lines(m_lines_cache, file_ext_or_type());
        m_diagnostics = ruby::filerift::FileRiftAnalyzer::compute_diagnostics(m_lines_cache, m_analysis_result);
    }

    report_diagnostics_to_highlighter();

    int errors = 0, warnings = 0;
    for (const auto& d : m_diagnostics) {
        if (d.severity == ruby::filerift::Diagnostic::Error) ++errors;
        else if (d.severity == ruby::filerift::Diagnostic::Warning) ++warnings;
    }
    emit analysisCompleted(errors, warnings);
}

// ─── Background analysis worker ─────────────────────────────────────────────
namespace {
struct AnalysisCacheEntry {
    QString path;
    qint64 size = 0;
    qint64 mtime = 0;
};

QString cache_dir() {
    return QDir::homePath() + QStringLiteral("/.ruby/ruby_gg/cache/filerift");
}

QString cache_key(const QString& path, qint64 size, qint64 mtime) {
    const QByteArray src = QStringLiteral("schema2|%1|%2|%3").arg(path).arg(size).arg(mtime).toUtf8();
    return QString::fromLatin1(QCryptographicHash::hash(src, QCryptographicHash::Sha1).toHex());
}

QString cache_path_for(const QString& path, qint64 size, qint64 mtime) {
    return cache_dir() + QLatin1Char('/') + cache_key(path, size, mtime) + QStringLiteral(".json");
}

void cache_save(const QString& file_path, qint64 size, qint64 mtime,
                const ruby::filerift::AnalysisResult& res,
                const std::vector<ruby::filerift::Diagnostic>& diags) {
    QDir().mkpath(cache_dir());
    QJsonObject root;
    root["path"] = file_path;
    root["size"] = static_cast<double>(size);
    root["mtime"] = static_cast<double>(mtime);
    int errors = 0, warnings = 0;
    for (const auto& d : diags) {
        if (d.severity == ruby::filerift::Diagnostic::Error) ++errors;
        else if (d.severity == ruby::filerift::Diagnostic::Warning) ++warnings;
    }
    root["errors"] = errors;
    root["warnings"] = warnings;
    root["lua_chunks"] = !res.chunk_start.empty();
    QJsonArray arr;
    for (const auto& d : diags) {
        QJsonObject o;
        o["line"] = d.line;
        o["col"] = d.start_col;
        o["len"] = d.length;
        o["sev"] = static_cast<int>(d.severity);
        o["msg"] = QString::fromStdString(d.message);
        arr.append(o);
    }
    root["diagnostics"] = arr;
    QSaveFile f(cache_path_for(file_path, size, mtime));
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
        f.commit();
    }
}

// Returns true + fills diags/counts if a fresh cache exists.
bool cache_load(const QString& file_path, qint64 size, qint64 mtime,
                std::vector<ruby::filerift::Diagnostic>& diags,
                int& errors, int& warnings, bool& lua_chunks) {
    QFile f(cache_path_for(file_path, size, mtime));
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject()) return false;
    const QJsonObject root = doc.object();
    if (root.value("path").toString() != file_path) return false;
    if (static_cast<qint64>(root.value("size").toDouble()) != size) return false;
    if (static_cast<qint64>(root.value("mtime").toDouble()) != mtime) return false;
    errors = root.value("errors").toInt();
    warnings = root.value("warnings").toInt();
    lua_chunks = root.value("lua_chunks").toBool();
    diags.clear();
    const QJsonArray arr = root.value("diagnostics").toArray();
    for (const auto& v : arr) {
        const QJsonObject o = v.toObject();
        ruby::filerift::Diagnostic d;
        d.line = o.value("line").toInt();
        d.start_col = o.value("col").toInt();
        d.length = o.value("len").toInt();
        d.severity = static_cast<ruby::filerift::Diagnostic::Severity>(o.value("sev").toInt());
        d.message = o.value("msg").toString().toStdString();
        diags.push_back(std::move(d));
    }
    return true;
}
} // namespace

void ScriptIDEWidget::start_background_analysis() {
    if (m_busy_loading) return;
    if (m_mode == LoadMode::Idle) return;
    if (m_analysis_running) return;
    if (m_virtual_mode || m_mode == LoadMode::Stream) {
        const qsizetype nlines = m_virtual_mode && m_vbuf
            ? m_vbuf->line_count()
            : static_cast<qsizetype>(document()->blockCount());
        if (nlines > kAnalysisCapLines) {
            // Too large for full semantic analysis: report plain (fast) status.
            m_diagnostics.clear();
            if (m_highlighter) m_highlighter->clear_diagnostics();
            emit analysisCompleted(0, 0);
            return;
        }
    }
    // snapshot text on the GUI thread (single copy), then analyze off-thread
    const QString text = text_for_analysis();
    if (text.isEmpty()) {
        m_diagnostics.clear();
        m_analysis_result = {};
        m_lines_cache.clear();
        if (m_highlighter) m_highlighter->set_diagnostics({});
        emit analysisCompleted(0, 0);
        return;
    }

    // Warm the const-read singletons on the GUI thread before workers read them.
    (void)ruby::filerift::FileRiftSchema::instance();
    (void)ruby::database::SwordigoEngineDB::instance();

    const quint64 gen = m_gen;
    const std::string ext = file_ext_or_type();
    const QString fpath = m_file_path;
    const QFileInfo fi(fpath);
    const qint64 fsize = fi.exists() ? fi.size() : 0;
    const qint64 fmtime = fi.exists() ? fi.lastModified().toSecsSinceEpoch() : 0;
    // The file on disk only matches the buffer for pristine docs; only use the
    // cache for unmodified content.
    const bool pristine = (m_mode == LoadMode::Sync && !document()->isModified()) ||
                          (m_virtual_mode && !m_win_dirty && !document()->isModified()) ||
                          (m_mode == LoadMode::Stream && m_stream_done && !document()->isModified());

    auto worker_lambda = [this, text, ext, gen, fpath, fsize, fmtime, pristine]() {
        std::shared_ptr<ruby::filerift::AnalysisResult> res =
            std::make_shared<ruby::filerift::AnalysisResult>();
        std::shared_ptr<std::vector<ruby::filerift::Diagnostic>> diags =
            std::make_shared<std::vector<ruby::filerift::Diagnostic>>();

        int errors = 0, warnings = 0;
        bool lua_chunks = false;
        bool from_cache = false;
        const std::string markup = text.toStdString();
        const bool native = ruby::filerift::IsNativeDocument(markup, ext);
        if (!native && pristine && !fpath.isEmpty() && fsize > 0) {
            from_cache = cache_load(fpath, fsize, fmtime, *diags, errors, warnings, lua_chunks);
        }
        if (!from_cache) {
            if (native) {
                native_lua_regions(markup, *res);
                *diags = native_diagnostics(markup, ext);
            } else {
                std::vector<std::string> lines;
                const QStringList qlines = text.split(QLatin1Char('\n'));
                lines.reserve(static_cast<size_t>(qlines.size()));
                for (const auto& ql : qlines) lines.push_back(ql.toStdString());
                *res = ruby::filerift::FileRiftAnalyzer::analyze_lines(lines, ext);
                *diags = ruby::filerift::FileRiftAnalyzer::compute_diagnostics(lines, *res);
            }
            for (const auto& d : *diags) {
                if (d.severity == ruby::filerift::Diagnostic::Error) ++errors;
                else if (d.severity == ruby::filerift::Diagnostic::Warning) ++warnings;
            }
            if (!native && pristine && !fpath.isEmpty() && fsize > 0)
                cache_save(fpath, fsize, fmtime, *res, *diags);
        } else {
            res->chunk_start.assign(static_cast<size_t>(lua_chunks ? 1 : 0), true);
        }

        auto pack = std::make_shared<AnalysisPack>();
        pack->gen = gen;
        pack->res = res;
        pack->diags = diags;
        pack->errors = errors;
        pack->warnings = warnings;
        {
            std::lock_guard<std::mutex> lk(m_result_mutex);
            m_analysis_pack = std::move(pack);
        }
    };
    m_analysis_running = true;
    spawn_worker(std::move(worker_lambda));
}



void ScriptIDEWidget::cancel_pending_workers() {
    ++m_gen;
    m_analysis_running = false;   // in-flight posts are dropped via the gen guard
}

// ─── Loading pipeline ───────────────────────────────────────────────────────
void ScriptIDEWidget::reset_editor_state() {
    unfold_source_blocks();
    cancel_pending_workers();
    ++m_gen;
    {
        std::lock_guard<std::mutex> lk(m_result_mutex);
        m_decode_result.reset();
        m_analysis_pack.reset();
        m_find_pack.reset();
    }
    m_mode = LoadMode::Idle;
    m_busy_loading = false;
    m_virtual_mode = false;
    m_stream_done = false;
    m_stream_cursor = 0;
    m_win_dirty = false;
    m_win_start = 0;
    m_win_old_lines = 0;
    if (m_stream_timer) m_stream_timer->stop();
    if (m_analysis_timer) m_analysis_timer->stop();
    m_diagnostics.clear();
    m_analysis_result = {};
    m_lines_cache.clear();
    m_pending_text.clear();
    if (m_vbuf) m_vbuf->clear();
    if (m_highlighter) m_highlighter->clear_diagnostics();
}

qsizetype ScriptIDEWidget::estimate_line_count(const QString& text) const {
    return text.isEmpty() ? 0 : text.count(QLatin1Char('\n')) + 1;
}

bool ScriptIDEWidget::load_file(const QString& file_path, const QString& filerift_type) {
    reset_editor_state();
    m_file_path = file_path;
    m_busy_loading = true;
    ++m_gen;
    const quint64 gen = m_gen;

    auto worker_lambda = [this, gen, file_path, filerift_type]() {
        QFile file(file_path);
        bool ok = false;
        QString content;
        QString type = filerift_type;
        if (file.open(QIODevice::ReadOnly)) {
            const QByteArray bytes = file.readAll();
            const std::string raw = bytes.toStdString();
            if (type.isEmpty())
                type = QString::fromStdString(ruby::filerift::DetectDocumentType(
                    file_path.toStdString(), raw.substr(0, 2048)));
            if (!type.isEmpty() && !::filerift::looks_like_markup_text(raw)) {
                try {
                    content = QString::fromStdString(ruby::filerift::DecodeDocument(raw, type.toStdString()));
                    ok = true;
                } catch (const std::exception& e) {
                    fprintf(stderr, "[filerift decode] %s\n", e.what());
                }
            } else {
                content = QString::fromStdString(ruby::filerift::EditorSource(raw, type.toStdString()));
                ok = true;
            }
        } else {
            fprintf(stderr, "[filerift decode] cannot open %s\n", file_path.toUtf8().constData());
        }
        auto result = std::make_shared<DecodeResult>();
        result->gen = gen;
        result->path = file_path;
        result->type = type;
        result->content = std::move(content);
        result->ok = ok;
        {
            std::lock_guard<std::mutex> lk(m_result_mutex);
            m_decode_result = std::move(result);
        }
    };
    spawn_worker(std::move(worker_lambda));
    return true;
}

void ScriptIDEWidget::load_buffer(const QString& text, const QString& file_path,
                                  const QString& filerift_type) {
    reset_editor_state();
    m_file_path = file_path;
    adopt_loaded_text(text, file_path, filerift_type, !filerift_type.isEmpty());
}

void ScriptIDEWidget::adopt_loaded_text(QString content, const QString& path,
                                        const QString& filerift_type, bool was_decoded) {
    (void)was_decoded;
    cancel_pending_workers();
    ++m_gen;
    m_file_path = path;
    m_filerift_type = filerift_type;
    const bool is_lua = (file_ext_or_type() == "lua" || file_ext_or_type() == ".lua");
    if (m_highlighter) {
        m_highlighter->set_is_pure_lua(is_lua);
    }
    m_virtual_mode = false;
    m_mode = LoadMode::Idle;

    const qsizetype chars = content.size();
    const qsizetype lines = estimate_line_count(content);

    const qsizetype vmin = virtual_min_lines();

    if (lines > vmin || chars > kStreamMaxChars) {
        // ── VIRTUAL MODE: full text stays in RAM, only a window is shown ──
        m_mode = LoadMode::Virtual;
        m_virtual_mode = true;
        m_edited = false;
        m_vbuf = std::make_unique<VirtualTextBuffer>();
        m_vbuf->set_text(std::move(content));
        m_block_h = std::max(fontMetrics().height(), 1);
        m_materializing = true;
        document()->setUndoRedoEnabled(false);
        setPlainText(QString());
        document()->setUndoRedoEnabled(true);
        document()->clearUndoRedoStacks();
        m_materializing = false;
        m_busy_loading = false;
        materialize_virtual_window(0, nullptr, false);
        setReadOnly(false);
        emit fileFullyLoaded();
        start_background_analysis();
        emit documentLoaded(m_file_path);
        return;
    }

    if (lines > kSyncMaxLines || chars > kSyncMaxChars) {
        // ── STREAM MODE: paint the head instantly, stream the rest ────────
        m_mode = LoadMode::Stream;
        m_edited = false;
        setReadOnly(true);
        m_busy_loading = true;
        m_pending_text = std::move(content);
        m_stream_cursor = 0;
        m_stream_done = false;
        // Head chunk = roughly one screen; always end on a line boundary.
        const qsizetype head_chars = std::min<qsizetype>(m_pending_text.size(), 256 * 1024);
        const qsizetype nl = m_pending_text.indexOf(QLatin1Char('\n'), head_chars);
        m_stream_cursor = (nl == -1) ? m_pending_text.size() : nl + 1;
        m_materializing = true;
        document()->setUndoRedoEnabled(false);
        setPlainText(m_pending_text.left(m_stream_cursor));
        collapse_bytecode_blocks();
        document()->setUndoRedoEnabled(true);
        document()->clearUndoRedoStacks();
        m_materializing = false;
        document()->setModified(false);
        m_stream_done = m_stream_cursor >= m_pending_text.size();
        if (m_stream_done) {
            setReadOnly(false);
            m_busy_loading = false;
            emit fileFullyLoaded();
            start_background_analysis();
            emit documentLoaded(m_file_path);
        } else {
            m_stream_timer->start();
        }
        return;
    }

    // ── SYNC MODE: small file, direct fast path ───────────────────────────
    m_mode = LoadMode::Sync;
    m_edited = false;
    setReadOnly(false);
    m_materializing = true;
    document()->setUndoRedoEnabled(false);
    setPlainText(content);
    collapse_bytecode_blocks();
    m_folded_abs_lines = s_saved_folds_by_path.value(m_file_path);
    apply_saved_folds();
    document()->setUndoRedoEnabled(true);
    document()->clearUndoRedoStacks();
    m_materializing = false;
    document()->setModified(false);
    m_busy_loading = false;
    if (m_analysis_timer) m_analysis_timer->stop();
    highlightCurrentLine();
    update_breadcrumb();
    emit fileFullyLoaded();
    if (lines > 2000) {
        start_background_analysis();
    } else {
        run_filerift_analysis();
    }
    emit documentLoaded(m_file_path);
}

void ScriptIDEWidget::stream_more() {
    if (m_mode != LoadMode::Stream || m_stream_done ||
        m_stream_cursor >= m_pending_text.size()) {
        m_stream_timer->stop();
        return;
    }
    QElapsedTimer tick;
    tick.start();
    document()->setUndoRedoEnabled(false);
    QTextCursor cursor(document());

    while (tick.elapsed() < 6) {
        if (m_stream_cursor >= m_pending_text.size()) {
            m_stream_done = true;
            break;
        }
        qsizetype end = std::min(m_stream_cursor + kStreamChunkChars, m_pending_text.size());
        // extend to end of the current line so we always split on '\n'
        const qsizetype nl = m_pending_text.indexOf(QLatin1Char('\n'), end);
        if (nl == -1) end = m_pending_text.size();
        else end = nl + 1;
        cursor.movePosition(QTextCursor::End);
        cursor.insertText(m_pending_text.mid(m_stream_cursor, end - m_stream_cursor));
        m_stream_cursor = end;
    }
    document()->setUndoRedoEnabled(true);

    if (m_stream_done || m_stream_cursor >= m_pending_text.size()) {
        m_stream_done = true;
        m_stream_timer->stop();
        m_pending_text.clear();
        m_pending_text.squeeze();
        setReadOnly(false);
        document()->setModified(false);
        m_busy_loading = false;
        collapse_bytecode_blocks();
        emit fileFullyLoaded();
        // Kick the background analyzer (debounced so quick tab hops don't spam).
        start_background_analysis();
        emit documentLoaded(m_file_path);
    }
}

void ScriptIDEWidget::finish_stream() {
    if (m_mode == LoadMode::Stream && !m_stream_done) {
        m_stream_timer->stop();
        QTextCursor cursor(document());
        document()->setUndoRedoEnabled(false);
        if (m_stream_cursor < m_pending_text.size()) {
            cursor.movePosition(QTextCursor::End);
            cursor.insertText(m_pending_text.mid(m_stream_cursor));
        }
        m_stream_cursor = m_pending_text.size();
        document()->setUndoRedoEnabled(true);
        m_pending_text.clear();
        m_stream_done = true;
        setReadOnly(false);
        m_busy_loading = false;
        collapse_bytecode_blocks();
        emit fileFullyLoaded();
        emit documentLoaded(m_file_path);
    }
}

// ─── Virtual window paging ──────────────────────────────────────────────────
void ScriptIDEWidget::capture_modified_state() {
    if (document()->isModified()) m_edited = true;
}

void ScriptIDEWidget::flush_window_to_buffer() {
    if (!m_virtual_mode || !m_vbuf || !m_win_dirty) return;
    const QString window_text = toPlainText();
    m_vbuf->replace_line_range(m_win_start, m_win_old_lines, window_text);
    m_win_dirty = false;
    // The window is still materialized; if it is flushed again before the next
    // rematerialization the range above must still cover it — refresh the
    // covered-line count from the buffer so the flush stays idempotent.
    const qsizetype total = m_vbuf->line_count();
    m_win_old_lines = std::min(kWindowCapacity, total - m_win_start);
}

void ScriptIDEWidget::materialize_virtual_window(qsizetype abs_anchor_line,
                                                 qsizetype* scroll_px, bool keep_px) {
    if (!m_vbuf) return;
    capture_modified_state();
    flush_window_to_buffer();

    const qsizetype total = m_vbuf->line_count();
    qsizetype desired_start;
    if (total <= kWindowCapacity) {
        desired_start = 0;
    } else if (keep_px && scroll_px) {
        desired_start = abs_anchor_line;
    } else {
        desired_start = abs_anchor_line;
    }
    m_win_start = std::max<qsizetype>(0, std::min<qsizetype>(desired_start, std::max<qsizetype>(total - kWindowCapacity, 0)));

    const QString slice = m_vbuf->slice_lines(m_win_start, kWindowCapacity);
    m_win_old_lines = std::min(kWindowCapacity, total - m_win_start);

    m_materializing = true;
    document()->setUndoRedoEnabled(false);
    m_foldedSourceBlocks = 0;
    setPlainText(slice);
    collapse_bytecode_blocks();
    apply_saved_folds();
    document()->setUndoRedoEnabled(true);
    document()->clearUndoRedoStacks();
    m_materializing = false;
    m_win_dirty = false;

    if (scroll_px) {
        const qsizetype px = keep_px ? *scroll_px : 0;
        const int maxv = verticalScrollBar()->maximum();
        verticalScrollBar()->setValue(std::min<qsizetype>(px, maxv));
    } else {
        verticalScrollBar()->setValue(0);
    }

    // Re-apply diagnostic squiggles for the visible window.
    apply_virtual_diagnostics();

    // Unsaved-edit marker survives paging.
    document()->setModified(m_edited);
}

bool ScriptIDEWidget::ensure_editable() {
    if (m_mode == LoadMode::Stream && !m_stream_done) {
        finish_stream();   // one bounded synchronous flush on explicit user action
        return true;
    }
    return true;
}

QString ScriptIDEWidget::full_text() {
    if (m_virtual_mode && m_vbuf) {
        flush_window_to_buffer();
        return m_vbuf->text();
    }
    ensure_editable();
    return toPlainText();
}

// Page the virtual window by one whole window (content stays perfectly
// contiguous — the window simply slides to cover the next/previous chunk).
void ScriptIDEWidget::maybe_check_window_guard() {
    if (!m_virtual_mode || !m_vbuf || m_swap_pending) return;
    if (m_mode != LoadMode::Virtual) return;
    const qsizetype total = m_vbuf->line_count();
    if (total <= kWindowCapacity) return;

    const int v = verticalScrollBar()->value();
    const int maxv = verticalScrollBar()->maximum();
    QTextBlock top = firstVisibleBlock();
    const qsizetype rel_top = top.isValid() ? top.blockNumber() : 0;

    bool at_top_edge = rel_top <= 1 && m_win_start > 0;
    bool at_bottom_edge = (maxv <= 0 || v >= maxv - m_block_h * 2) &&
                          (m_win_start + static_cast<qsizetype>(blockCount())) < total;

    if (at_top_edge) {
        m_swap_pending = true;
        materialize_virtual_window(std::max<qsizetype>(0, m_win_start - kWindowCapacity),
                                   nullptr, false);
        m_swap_pending = false;
        return;
    }
    if (at_bottom_edge) {
        m_swap_pending = true;
        materialize_virtual_window(std::min(total - 1, m_win_start + kWindowCapacity),
                                   nullptr, false);
        m_swap_pending = false;
    }
}

void ScriptIDEWidget::on_slider_value_changed(int value) {
    if (!m_virtual_mode || !m_vbuf) return;
    if (m_swap_pending || m_materializing) return;
    if (m_dragging) return;   // native scroll while dragging; map on release
    const int maxv = verticalScrollBar()->maximum();
    if (maxv <= 0) return;
    const qsizetype total = m_vbuf->line_count();
    if (total <= kWindowCapacity) return;

    // Scroll that reaches the window edge pages the window (content stays
    // perfectly contiguous — the window slides by one full capacity).
    bool hit_bottom = value >= maxv - m_block_h * 2 &&
                      (m_win_start + static_cast<qsizetype>(blockCount())) < total;
    bool hit_top = value <= m_block_h * 2 && m_win_start > 0;
    if (hit_top) {
        m_swap_pending = true;
        materialize_virtual_window(std::max<qsizetype>(0, m_win_start - kWindowCapacity),
                                   nullptr, false);
        m_swap_pending = false;
    } else if (hit_bottom) {
        m_swap_pending = true;
        materialize_virtual_window(std::min(total - 1, m_win_start + kWindowCapacity),
                                   nullptr, false);
        m_swap_pending = false;
    }
}

void ScriptIDEWidget::on_slider_pressed() {
    if (m_virtual_mode && m_vbuf) m_dragging = true;
}

void ScriptIDEWidget::on_slider_released() {
    if (!m_dragging) return;
    m_dragging = false;
    if (!m_virtual_mode || !m_vbuf || m_swap_pending) return;
    const int maxv = verticalScrollBar()->maximum();
    if (maxv <= 0) return;
    const qsizetype total = m_vbuf->line_count();
    if (total <= kWindowCapacity) return;

    // Whole-file slider mapping: the thumb fraction now addresses the whole
    // file (the window scrollbar itself only spans one window).
    const int value = verticalScrollBar()->value();
    const qsizetype vp = std::max<qsizetype>(1, viewport()->height() / std::max(m_block_h, 1));
    const double frac = static_cast<double>(value) / static_cast<double>(maxv);
    qsizetype target = static_cast<qsizetype>(frac * static_cast<double>(total - vp));
    target = std::clamp<qsizetype>(target, 0, std::max<qsizetype>(total - 1, 0));
    m_swap_pending = true;
    materialize_virtual_window(target, nullptr, false);
    m_swap_pending = false;
}

void ScriptIDEWidget::jump_to_line(int one_based_line) {
    if (one_based_line < 1) return;
    if (m_virtual_mode && m_vbuf) {
        const qsizetype total = m_vbuf->line_count();
        const qsizetype abs = std::min<qsizetype>(static_cast<qsizetype>(one_based_line) - 1,
                                                  std::max<qsizetype>(total - 1, 0));
        ensure_editable();
        m_swap_pending = true;
        materialize_virtual_window(abs, nullptr, false);
        m_swap_pending = false;
        auto block = document()->findBlockByNumber(static_cast<int>(abs - m_win_start));
        if (block.isValid()) {
            reveal_source_block(block);
            QTextCursor c(block);
            setTextCursor(c);
            verticalScrollBar()->setValue(0);
        }
        setFocus();
        return;
    }
    ensure_editable();
    QTextBlock block = document()->findBlockByNumber(one_based_line - 1);
    if (block.isValid()) {
        reveal_source_block(block);
        QTextCursor c(block);
        setTextCursor(c);
        centerCursor();
    }
}

void ScriptIDEWidget::apply_virtual_diagnostics() {
    if (!m_highlighter) return;
    std::unordered_map<int, std::vector<ruby::filerift::Diagnostic>> windowed;
    if (m_virtual_mode) {
        const qsizetype doc_lines = static_cast<qsizetype>(document()->blockCount());
        for (const auto& d : m_diagnostics) {
            const qsizetype rel = static_cast<qsizetype>(d.line) - m_win_start;
            if (rel >= 0 && rel < doc_lines) windowed[static_cast<int>(rel)].push_back(d);
        }
        m_highlighter->set_diagnostics_map(std::move(windowed));
    } else {
        m_highlighter->set_diagnostics(m_diagnostics);
    }
}

void ScriptIDEWidget::report_diagnostics_to_highlighter() {
    apply_virtual_diagnostics();
}

// ─── Load entry points used by the document bar / binary actions ────────────
void ScriptIDEWidget::set_current_file(const QString& file_path) {
    m_file_path = file_path;
}

bool ScriptIDEWidget::save_file(const QString& file_path, QByteArray* saved_bytes) {
    QString target = file_path.isEmpty() ? m_file_path : file_path;
    if (target.isEmpty()) return false;
    m_last_save_error.clear();

    // ── Compute the FULL output bytes BEFORE touching the target file. The
    // old code opened (truncating) the file first, so any exception from the
    // FileRift re-encoder destroyed the original — a corrupted scene file.
    QByteArray output;
    QString source_text;
    if (m_virtual_mode && m_vbuf) {
        flush_window_to_buffer();
        source_text = m_vbuf->text();
    } else {
        ensure_editable();
        source_text = toPlainText();
    }

    const std::string markup = source_text.toStdString();
    const bool markdown_target = QFileInfo(target).suffix().compare("md", Qt::CaseInsensitive) == 0;
    const bool source_target = ruby::filerift::IsSourcePath(target.toStdString());
    const std::string target_type = markdown_target ? std::string() : ruby::filerift::DetectDocumentType(target.toStdString());
    std::string schema = m_filerift_type.toStdString();
    if (schema.empty())
        schema = ruby::filerift::DetectDocumentType(target.toStdString(), markup.substr(0, 2048));
    if (!target_type.empty() && ::filerift::normalize_filetype(schema) != target_type) {
        m_last_save_error = QStringLiteral("The output extension does not match the FileRift schema.");
        return false;
    }

    try {
        const bool native = ruby::filerift::IsNativeDocument(markup, schema);
        if (markdown_target && (native || ruby::filerift::HasDocumentBanner(markup))) {
            output = QByteArray::fromStdString(ruby::filerift::MarkdownForSource(markup, schema));
        } else if (source_target || markdown_target) {
            if (!schema.empty())
                ruby::filerift::EncodeDocument(markup, schema);
            output = source_text.toUtf8();
        } else if (m_filerift_encode_on_save && !schema.empty()) {
            std::string binary;
            if (native && target == m_file_path) {
                QFile original(target);
                if (original.open(QIODevice::ReadOnly)) {
                    const std::string raw = original.readAll().toStdString();
                    std::string error;
                    if (ruby::filerift::DecodeDocument(raw, schema, &error) == markup)
                        binary = raw;
                }
            }
            if (binary.empty())
                binary = ruby::filerift::EncodeDocument(markup, schema);
            if (!native && (binary.empty() || ruby::filerift::DecodeDocument(binary, schema).empty())) {
                m_last_save_error = QStringLiteral("FileRift could not validate the output binary.");
                return false;
            }
            output = QByteArray::fromStdString(binary);
        } else if (!schema.empty()) {
            m_last_save_error = QStringLiteral(
                "Enable 'Encode to Binary on Save' to save a %1 file.")
                .arg(QString::fromStdString(schema));
            return false;
        } else {
            output = source_text.toUtf8();
        }
    } catch (const std::exception& e) {
        m_last_save_error = QStringLiteral("FileRift encode failed: %1").arg(QString::fromUtf8(e.what()));
        return false;   // file untouched
    } catch (...) {
        m_last_save_error = QStringLiteral("FileRift encode failed (unknown error)");
        return false;
    }

    // ── Atomic write: temp file + rename via QSaveFile, so a crash or failed
    // write can never leave a truncated scene behind. ──
    if (!markdown_target && schema == "scene") {
        std::string error;
        if (!av::scene_save_bytes(QFile::encodeName(target).toStdString(),
                                  {output.constData(), static_cast<std::size_t>(output.size())}, &error)) {
            m_last_save_error = QString::fromStdString(error);
            return false;
        }
    } else {
        QSaveFile file(target);
        if (!file.open(QIODevice::WriteOnly) || file.write(output) != output.size() || !file.commit()) {
            m_last_save_error = file.errorString();
            return false;
        }
    }
    if (saved_bytes) *saved_bytes = output;
    m_file_path = target;
    m_edited = false;
    document()->setModified(false);
    return true;
}

bool ScriptIDEWidget::decode_current_binary(const QString& type) {
    if (m_busy_loading) return false;

    QByteArray bytes;
    if (!m_file_path.isEmpty()) {
        QFile f(m_file_path);
        if (f.open(QIODevice::ReadOnly)) bytes = f.readAll();
    }
    if (bytes.isEmpty()) {
        bytes = toPlainText().toUtf8();
    }
    if (bytes.isEmpty()) return false;

    const std::string raw = bytes.toStdString();
    QString schema = type.isEmpty() ? m_filerift_type : type;
    if (schema.isEmpty()) {
        const auto detected = ruby::filerift::DetectDocumentType(
            m_file_path.toStdString(), raw.substr(0, 2048));
        if (detected.empty()) return false;
        schema = QString::fromStdString(detected);
    }
    try {
        const auto markup = ruby::filerift::HasDocumentBanner(raw)
            ? ruby::filerift::EditorSource(raw, schema.toStdString())
            : ruby::filerift::DecodeDocument(raw, schema.toStdString());
        load_buffer(QString::fromStdString(markup), m_file_path, schema);
        return true;
    } catch (...) {
        return false;
    }
}

bool ScriptIDEWidget::format_filerift(QString& error) {
#if AEVORA_HAS_RECAVER
    if (load_in_progress()) {
        error = tr("This document is still loading.");
        return false;
    }
    const auto type = file_ext_or_type();
    const auto source = full_text().toStdString();
    if (Caver::FileRift::Supports(type) && ruby::filerift::IsNativeDocument(source, type)
        && !ruby::filerift::HasNativeBanner(source) && !isReadOnly() && !load_in_progress()) {
        std::string formatted;
        std::string diagnostic;
        if (!Caver::FileRift::FormatSource(source, type, formatted, &diagnostic)) {
            error = QString::fromStdString(diagnostic);
            return false;
        }
        if (source != formatted) {
            if (!ensure_editable()) {
                error = tr("This document is still loading.");
                return false;
            }
            auto cursor = textCursor();
            const int line = cursor.blockNumber();
            if (m_virtual_mode && m_vbuf) {
                const auto anchor = m_win_start + line;
                m_vbuf->set_text(QString::fromStdString(formatted));
                m_win_dirty = false;
                m_edited = true;
                jump_to_line(static_cast<int>(anchor + 1));
                document()->setModified(true);
                trigger_analysis();
            } else {
                unfold_source_blocks();
                cursor.select(QTextCursor::Document);
                cursor.insertText(QString::fromStdString(formatted));
                collapse_bytecode_blocks();
                jump_to_line(line + 1);
            }
        }
        return true;
    }
#endif
    error = tr("Open an editable native FileRift source document.");
    return false;
}

bool ScriptIDEWidget::has_lua_chunks() const {
    for (bool flag : m_analysis_result.chunk_start) {
        if (flag) return true;
    }
    return false;
}

// ─── Editor ergonomics: zoom, auto-indent, auto-pairing ────────────────────
int ScriptIDEWidget::font_size() const {
    const QFont f = font();
    return f.pointSize() > 0 ? f.pointSize() : f.pixelSize();
}

void ScriptIDEWidget::zoom_font(int delta) {
    if (delta > 0) zoomIn(delta);
    else if (delta < 0) zoomOut(-delta);
    const int base = font_size();
    const int target = std::clamp(base + delta, 8, 40);
    if (target == base) return;
    QFont f = font();
    if (f.pointSize() > 0) f.setPointSize(target);
    else f.setPixelSize(target);
    setFont(f);
    if (document()) {
        document()->setDefaultFont(f);
    }
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);
    updateLineNumberAreaWidth(0);
    if (m_virtual_mode) m_block_h = fontMetrics().height();
}

void ScriptIDEWidget::wheelEvent(QWheelEvent* event) {
    // Ctrl+wheel zooms like a real IDE; plain wheel keeps scrolling.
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
    maybe_check_window_guard();
}

static QString indent_of(const QString& line) {
    QString out;
    for (const QChar c : line) {
        if (c == '\t' || c == ' ') out += c;
        else break;
    }
    return out;
}

QString ScriptIDEWidget::textUnderCursor() const {
    QTextCursor tc = textCursor();
    tc.select(QTextCursor::WordUnderCursor);
    return tc.selectedText();
}

void ScriptIDEWidget::insertCompletionIndex(const QModelIndex& index) {
    if (!index.isValid() || !m_completion_model) return;
    const auto* item = m_completion_model->item_at(index.row());
    if (!item) return;

    QTextCursor tc = textCursor();
    const QTextBlock blk = tc.block();
    if (item->replace_start_col >= 0 && item->replace_end_col >= item->replace_start_col) {
        tc.setPosition(blk.position() + std::min(item->replace_start_col, blk.length() - 1));
        tc.setPosition(blk.position() + std::min(item->replace_end_col, blk.length() - 1), QTextCursor::KeepAnchor);
    } else {
        tc.select(QTextCursor::WordUnderCursor);
    }
    tc.removeSelectedText();
    const QString ins = QString::fromStdString(item->insert_text);
    tc.insertText(ins);
    if (ins.endsWith(QStringLiteral("()")) && item->kind != ruby::filerift::CompletionKind::Keyword) {
        tc.movePosition(QTextCursor::Left);
    }
    setTextCursor(tc);
    if (m_completion_popup) m_completion_popup->hide();
    if (m_completion_doc) m_completion_doc->hide();
    dismiss_ghost_text();
}

bool ScriptIDEWidget::extract_local_context(int& out_local_line,
                                            std::vector<std::string>& out_lines,
                                            ruby::filerift::AnalysisResult& out_analysis) const {
    const QTextBlock curBlk = textCursor().block();
    if (!curBlk.isValid()) return false;
    const int curNum = curBlk.blockNumber();
    constexpr int kRadius = 150;
    const int startBlk = std::max(0, curNum - kRadius);
    const int endBlk = std::min(document()->blockCount() - 1, curNum + kRadius);

    out_lines.clear();
    out_lines.reserve(static_cast<size_t>(endBlk - startBlk + 1));
    const bool pureLua = (file_ext_or_type() == "lua" || file_ext_or_type() == ".lua");
    out_analysis = {};
    out_analysis.is_lua_file = pureLua;
    out_analysis.chunk_flag.resize(static_cast<size_t>(endBlk - startBlk + 1), pureLua);
    out_analysis.chunk_start.resize(static_cast<size_t>(endBlk - startBlk + 1), false);
    out_analysis.chunk_end.resize(static_cast<size_t>(endBlk - startBlk + 1), false);
    out_analysis.scope_cache.resize(static_cast<size_t>(endBlk - startBlk + 1));

    for (int b = startBlk; b <= endBlk; ++b) {
        QTextBlock blk = document()->findBlockByNumber(b);
        out_lines.push_back(blk.text().toStdString());
        const size_t idx = static_cast<size_t>(b - startBlk);
        if (!pureLua) {
            if (b < static_cast<int>(m_analysis_result.chunk_flag.size())) {
                out_analysis.chunk_flag[idx] = m_analysis_result.chunk_flag[static_cast<size_t>(b)];
            } else {
                out_analysis.chunk_flag[idx] = blk.userState() > 0;
            }
            if (b < static_cast<int>(m_analysis_result.scope_cache.size())) {
                out_analysis.scope_cache[idx] = m_analysis_result.scope_cache[static_cast<size_t>(b)];
            }
        }
    }
    out_analysis.template_index = m_analysis_result.template_index;
    out_local_line = curNum - startBlk;
    return true;
}

void ScriptIDEWidget::updateCompleterWords() {
    trigger_completion(false);
}

void ScriptIDEWidget::trigger_completion(bool explicit_invoke) {
    if (!m_completion_model || !m_completion_popup) return;
    if (isReadOnly() || m_busy_loading) return;

    const quint64 rev = m_doc_revision;
    int local_line = 0;
    std::vector<std::string> local_lines;
    ruby::filerift::AnalysisResult local_analysis;
    if (!extract_local_context(local_line, local_lines, local_analysis)) return;

    const QTextCursor tc = textCursor();
    const int col = tc.positionInBlock();
    const QString prefix = textUnderCursor();

    auto completions = ruby::filerift::FileRiftLS::instance().get_completions(
        local_lines, local_analysis, local_line, col, prefix.toStdString());

    if (rev != m_doc_revision) return; // stale revision check

    if (completions.empty()) {
        m_completion_model->clear();
        m_completion_popup->hide();
        if (m_completion_doc) m_completion_doc->hide();
        dismiss_ghost_text();
        return;
    }

    // Update deterministic ghost text from top candidate if it has a suffix
    const auto& top = completions.front();
    if (!top.snippet_suffix.empty() && (!prefix.isEmpty() || explicit_invoke)) {
        m_ghost_text = QString::fromStdString(top.snippet_suffix);
        m_ghost_revision = rev;
        m_ghost_pos = tc.position();
    } else {
        dismiss_ghost_text();
    }
    viewport()->update();

    m_completion_model->set_items(std::move(completions));
    m_completion_popup->setCurrentIndex(m_completion_model->index(0, 0));
    position_completion_popup();
    m_completion_popup->show();
    update_completion_doc_popup();
}

void ScriptIDEWidget::position_completion_popup() {
    if (!m_completion_popup) return;
    QRect cr = cursorRect();
    const QPoint globalBottomLeft = viewport()->mapToGlobal(cr.bottomLeft() + QPoint(0, 4));
    const int rowCount = std::min(10, m_completion_model ? m_completion_model->rowCount() : 0);
    const int rowH = 24;
    const int h = std::max(28, rowCount * rowH + 6);
    const int w = 440;
    m_completion_popup->setGeometry(globalBottomLeft.x(), globalBottomLeft.y(), w, h);
}

void ScriptIDEWidget::update_completion_doc_popup() {
    if (!m_completion_doc || !m_completion_popup || !m_completion_popup->isVisible()) {
        if (m_completion_doc) m_completion_doc->hide();
        return;
    }
    const QModelIndex idx = m_completion_popup->currentIndex();
    if (!idx.isValid()) {
        m_completion_doc->hide();
        return;
    }
    const QString doc = idx.data(CompletionModel::DocRole).toString();
    if (doc.isEmpty()) {
        m_completion_doc->hide();
        return;
    }
    m_completion_doc->setText(doc);
    m_completion_doc->adjustSize();
    const QRect pr = m_completion_popup->geometry();
    m_completion_doc->move(pr.right() + 6, pr.top());
    m_completion_doc->show();
}

void ScriptIDEWidget::accept_ghost_text() {
    if (m_ghost_text.isEmpty() || m_ghost_revision != m_doc_revision) {
        dismiss_ghost_text();
        return;
    }
    const QString g = m_ghost_text;
    dismiss_ghost_text();
    QTextCursor tc = textCursor();
    tc.insertText(g);
    if (g.endsWith(QStringLiteral("()"))) {
        tc.movePosition(QTextCursor::Left);
    }
    setTextCursor(tc);
}

void ScriptIDEWidget::dismiss_ghost_text() {
    if (m_ghost_text.isEmpty()) return;
    m_ghost_text.clear();
    m_ghost_pos = -1;
    viewport()->update();
}

bool ScriptIDEWidget::is_completion_popup_visible() const {
    return m_completion_popup && m_completion_popup->isVisible();
}

QString ScriptIDEWidget::breadcrumb_text() const {
    return m_breadcrumb_bar ? m_breadcrumb_bar->text().trimmed() : QString();
}

void ScriptIDEWidget::update_breadcrumb() {
    if (!m_breadcrumb_bar) return;
    const QTextBlock cur = textCursor().block();
    if (!cur.isValid()) return;

    QString objName;
    QString compName;
    QString luaSym;
    int depth = 0;
    int scanned = 0;
    for (QTextBlock b = cur; b.isValid() && scanned < 400; b = b.previous(), ++scanned) {
        const QString t = b.text().trimmed();
        if (luaSym.isEmpty() && (t.startsWith(QStringLiteral("function ")) || t.startsWith(QStringLiteral("local function ")))) {
            luaSym = t.section(QLatin1Char('('), 0, 0).trimmed();
        }
        if (luaSym.isEmpty() && t.startsWith(QStringLiteral("```lua"))) {
            luaSym = QStringLiteral("Lua Chunk");
        }
        for (auto it = t.rbegin(); it != t.rend(); ++it) {
            if (*it == QLatin1Char('}')) ++depth;
            else if (*it == QLatin1Char('{')) --depth;
        }
        if (depth < 0) {
            if (compName.isEmpty() && t.startsWith(QStringLiteral("Component"))) {
                compName = QStringLiteral("Component");
                for (QTextBlock c = b.next(); c.isValid() && c.blockNumber() <= cur.blockNumber(); c = c.next()) {
                    const QString ct = c.text().trimmed();
                    if (ct.startsWith(QStringLiteral("ClassName"), Qt::CaseInsensitive)) {
                        compName = ct.section(QLatin1Char(':'), 1).trimmed();
                        compName.remove(QLatin1Char('"'));
                        break;
                    }
                }
            } else if (objName.isEmpty() && (t.startsWith(QStringLiteral("Object")) || t.startsWith(QStringLiteral("Scene")) || t.startsWith(QStringLiteral("ObjectLibrary")))) {
                objName = t.section(QLatin1Char('{'), 0, 0).trimmed();
                for (QTextBlock c = b.next(); c.isValid() && c.blockNumber() <= b.blockNumber() + 8; c = c.next()) {
                    const QString ct = c.text().trimmed();
                    if (ct.startsWith(QStringLiteral("Identifier"), Qt::CaseInsensitive) ||
                        ct.startsWith(QStringLiteral("Name"), Qt::CaseInsensitive)) {
                        QString id = ct.section(QLatin1Char(':'), 1).trimmed();
                        id.remove(QLatin1Char('"'));
                        if (!id.isEmpty()) objName += QStringLiteral(" (") + id + QStringLiteral(")");
                        break;
                    }
                }
                break;
            }
        }
    }

    QStringList parts;
    if (!m_file_path.isEmpty()) parts << QFileInfo(m_file_path).fileName();
    if (!objName.isEmpty()) parts << objName;
    if (!compName.isEmpty()) parts << compName;
    if (!luaSym.isEmpty()) parts << luaSym;
    if (parts.isEmpty()) parts << QStringLiteral("Buffer");
    m_breadcrumb_bar->setText(QStringLiteral("  ") + parts.join(QStringLiteral("  ›  ")));
}

void ScriptIDEWidget::paintEvent(QPaintEvent* event) {
    QPlainTextEdit::paintEvent(event);

    QPainter painter(viewport());
    const int tabPx = std::max(16, qRound(tabStopDistance()));
    const int spaceW = std::max(4, fontMetrics().horizontalAdvance(QLatin1Char(' ')));
    const QColor guideColor(128, 136, 152, 42);
    painter.setPen(guideColor);

    const qreal xOffset = contentOffset().x() + document()->documentMargin();
    QTextBlock block = firstVisibleBlock();
    while (block.isValid()) {
        const QRectF br = blockBoundingGeometry(block).translated(contentOffset());
        if (br.top() > event->rect().bottom()) break;
        if (block.isVisible() && br.bottom() >= event->rect().top()) {
            const QString txt = block.text();
            int cols = 0;
            for (const QChar ch : txt) {
                if (ch == QLatin1Char('\t')) cols += 4;
                else if (ch == QLatin1Char(' ')) cols += 1;
                else break;
            }
            const int stops = cols / 4;
            for (int s = 1; s <= stops; ++s) {
                const int gx = qRound(xOffset + s * tabPx);
                painter.drawLine(gx, qRound(br.top()), gx, qRound(br.bottom()));
            }
        }
        block = block.next();
    }

    // Deterministic inline ghost text outside QTextDocument
    if (!m_ghost_text.isEmpty() && m_ghost_revision == m_doc_revision &&
        textCursor().position() == m_ghost_pos) {
        const QRect cr = cursorRect();
        QFont gf = font();
        gf.setItalic(true);
        painter.setFont(gf);
        painter.setPen(QColor(130, 140, 160, 180));
        painter.drawText(cr.right() + 1, cr.top(),
                         std::max(100, viewport()->width() - cr.right()),
                         cr.height(), Qt::AlignLeft | Qt::AlignVCenter, m_ghost_text);
    }
    (void)spaceW;
}

void ScriptIDEWidget::mousePressEvent(QMouseEvent* event) {
    QPlainTextEdit::mousePressEvent(event);
    if ((event->modifiers() & Qt::ControlModifier) && event->button() == Qt::LeftButton) {
        go_to_definition();
    }
}

void ScriptIDEWidget::go_to_definition() {
    int local_line = 0;
    std::vector<std::string> local_lines;
    ruby::filerift::AnalysisResult local_analysis;
    if (!extract_local_context(local_line, local_lines, local_analysis)) return;
    const QTextCursor tc = textCursor();
    const QString word = textUnderCursor();
    auto res = ruby::filerift::FileRiftLS::instance().resolve_symbol(
        local_lines, local_analysis, local_line, tc.positionInBlock(), word.toStdString());
    if (!res.found) return;
    if (res.is_local && res.local_line >= 0) {
        const int base = std::max(0, tc.blockNumber() - local_line);
        const qsizetype abs = (m_virtual_mode ? m_win_start : 0) + base + res.local_line;
        jump_to_line(static_cast<int>(abs + 1));
        return;
    }
    show_definition_popup(res, false);
}

void ScriptIDEWidget::peek_definition() {
    int local_line = 0;
    std::vector<std::string> local_lines;
    ruby::filerift::AnalysisResult local_analysis;
    if (!extract_local_context(local_line, local_lines, local_analysis)) return;
    const QTextCursor tc = textCursor();
    const QString word = textUnderCursor();
    auto res = ruby::filerift::FileRiftLS::instance().resolve_symbol(
        local_lines, local_analysis, local_line, tc.positionInBlock(), word.toStdString());
    if (!res.found) return;
    show_definition_popup(res, true);
}

void ScriptIDEWidget::show_definition_popup(const ruby::filerift::SymbolResolution& res, bool peek_mode) {
    QDialog dlg(this);
    dlg.setWindowTitle(peek_mode ? QStringLiteral("Peek Definition: ") + QString::fromStdString(res.symbol_name)
                                 : QStringLiteral("Definition: ") + QString::fromStdString(res.symbol_name));
    dlg.resize(620, 380);
    auto* lay = new QVBoxLayout(&dlg);

    auto* info = new QLabel(&dlg);
    info->setWordWrap(true);
    info->setTextFormat(Qt::RichText);
    info->setText(QString::fromStdString(res.html_doc));
    info->setStyleSheet(QStringLiteral("background:#1e2227; color:#abb2bf; padding:10px; border-radius:6px;"));
    lay->addWidget(info);

    if (res.is_local && res.local_line >= 0) {
        auto* preview = new QPlainTextEdit(&dlg);
        preview->setReadOnly(true);
        preview->setFont(font());
        QStringList snippet;
        const int start = std::max(0, res.local_line - 2);
        for (int i = start; i <= res.local_line + 8 && i < document()->blockCount(); ++i) {
            snippet << document()->findBlockByNumber(i).text();
        }
        preview->setPlainText(snippet.join(QLatin1Char('\n')));
        lay->addWidget(preview, 1);
    } else if (!res.engine_source_path.isEmpty()) {
        auto* viewBtn = new QPushButton(QStringLiteral("View Engine Implementation (") +
                                        QFileInfo(res.engine_source_path).fileName() +
                                        QStringLiteral(":") + QString::number(res.engine_source_line) + QStringLiteral(")"),
                                        &dlg);
        lay->addWidget(viewBtn);
        QObject::connect(viewBtn, &QPushButton::clicked, &dlg, [&]() {
            QDialog srcDlg(&dlg);
            srcDlg.setWindowTitle(res.engine_source_path + QStringLiteral(":") + QString::number(res.engine_source_line));
            srcDlg.resize(860, 560);
            auto* sLay = new QVBoxLayout(&srcDlg);
            auto* srcView = new ScriptIDEWidget(&srcDlg);
            srcView->load_file(res.engine_source_path);
            srcView->setReadOnly(true);
            QObject::connect(srcView, &ScriptIDEWidget::fileFullyLoaded, &srcDlg, [srcView, line = res.engine_source_line]() {
                srcView->setReadOnly(true);
                srcView->jump_to_line(line);
            });
            sLay->addWidget(srcView, 1);
            srcDlg.exec();
        });
    }

    auto* btns = new QDialogButtonBox(QDialogButtonBox::Close, &dlg);
    QObject::connect(btns, &QDialogButtonBox::rejected, &dlg, &QDialog::reject);
    lay->addWidget(btns);
    dlg.exec();
}

void ScriptIDEWidget::show_signature_help() {
    int local_line = 0;
    std::vector<std::string> local_lines;
    ruby::filerift::AnalysisResult local_analysis;
    if (!extract_local_context(local_line, local_lines, local_analysis)) return;
    auto sig = ruby::filerift::FileRiftLS::instance().get_signature_help(
        local_lines, local_analysis, local_line, textCursor().positionInBlock());
    if (!sig.active) return;

    QString html = QStringLiteral("<div style='background:#1e2227; color:#abb2bf; padding:8px 10px; border:1px solid #3e4451; border-radius:6px; font-family:monospace; font-size:12px;'><b>%1</b></div>")
        .arg(QString::fromStdString(sig.signature).toHtmlEscaped());
    QToolTip::showText(viewport()->mapToGlobal(cursorRect().topLeft() - QPoint(0, 32)), html, this, QRect(), 6000);
}

void ScriptIDEWidget::keyPressEvent(QKeyEvent* event) {
    if (m_busy_loading && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter ||
                           event->text().size() == 1 && event->text().at(0).isPrint())) {
        // Typing while a huge file is still streaming: finish the load first.
        finish_stream();
    }

    if (m_virtual_mode && event->key() == Qt::Key_Home && (event->modifiers() & Qt::ControlModifier)) {
        jump_to_line(1);
        return;
    }
    if (m_virtual_mode && event->key() == Qt::Key_End && (event->modifiers() & Qt::ControlModifier)) {
        if (m_vbuf) jump_to_line(static_cast<int>(std::min<qsizetype>(m_vbuf->line_count(), INT_MAX)));
        return;
    }

    if (is_completion_popup_visible()) {
        const int key = event->key();
        if (key == Qt::Key_Down || key == Qt::Key_Up) {
            const int cur = m_completion_popup->currentIndex().row();
            const int cnt = m_completion_model->rowCount();
            if (cnt > 0) {
                int next = (key == Qt::Key_Down) ? std::min(cnt - 1, cur + 1) : std::max(0, cur - 1);
                m_completion_popup->setCurrentIndex(m_completion_model->index(next, 0));
                update_completion_doc_popup();
            }
            event->accept();
            return;
        }
        if (key == Qt::Key_Enter || key == Qt::Key_Return || key == Qt::Key_Tab) {
            insertCompletionIndex(m_completion_popup->currentIndex());
            event->accept();
            return;
        }
        if (key == Qt::Key_Escape) {
            m_completion_popup->hide();
            if (m_completion_doc) m_completion_doc->hide();
            dismiss_ghost_text();
            event->accept();
            return;
        }
    }

    if (event->key() == Qt::Key_Escape && !m_ghost_text.isEmpty()) {
        dismiss_ghost_text();
        event->accept();
        return;
    }

    const Qt::KeyboardModifiers mods = event->modifiers();

    // Font zoom: Ctrl + / − / 0 (also Ctrl+=).
    if (mods & Qt::ControlModifier) {
        const int key = event->key();
        if (key == Qt::Key_Equal || key == Qt::Key_Plus) { zoom_font(1); event->accept(); return; }
        if (key == Qt::Key_Minus) { zoom_font(-1); event->accept(); return; }
        if (key == Qt::Key_0) { QFont f = font(); if (f.pointSize()>0) f.setPointSize(11); else f.setPixelSize(14); setFont(f); updateLineNumberAreaWidth(0); event->accept(); return; }
    }

    QTextCursor cursor = textCursor();

    // ── Tab / Shift+Tab: accept ghost text if active, else normal indent/outdent ──
    if (event->key() == Qt::Key_Tab) {
        if (!(mods & Qt::ShiftModifier) && !cursor.hasSelection() &&
            !m_ghost_text.isEmpty() && m_ghost_revision == m_doc_revision &&
            cursor.position() == m_ghost_pos) {
            event->accept();
            accept_ghost_text();
            return;
        }
        event->accept();
        cursor.beginEditBlock();
        if (cursor.hasSelection()) {
            const int start_block = document()->findBlock(cursor.selectionStart()).blockNumber();
            const int end_block = document()->findBlock(cursor.selectionEnd()).blockNumber();
            for (int b = start_block; b <= end_block; ++b) {
                QTextBlock block = document()->findBlockByNumber(b);
                QTextCursor line_cursor(block);
                line_cursor.setPosition(block.position());
                if (mods & Qt::ShiftModifier) {
                    if (block.text().startsWith(QLatin1Char('\t'))) {
                        QTextCursor del(block);
                        del.setPosition(block.position());
                        del.setPosition(block.position() + 1, QTextCursor::KeepAnchor);
                        del.removeSelectedText();
                    } else {
                        QTextCursor scan(block);
                        int removed = 0;
                        while (removed < 4 && scan.position() < block.position() + block.length() - 1) {
                            const QChar ch = document()->characterAt(scan.position());
                            if (ch != QLatin1Char(' ')) break;
                            ++removed; scan.movePosition(QTextCursor::NextCharacter);
                        }
                        if (removed > 0) {
                            scan.setPosition(block.position());
                            scan.setPosition(block.position() + removed, QTextCursor::KeepAnchor);
                            scan.removeSelectedText();
                        }
                    }
                } else {
                    line_cursor.insertText(QStringLiteral("\t"));
                }
            }
        } else if (mods & Qt::ShiftModifier) {
            if (cursor.block().text().startsWith(QLatin1Char('\t'))) {
                QTextCursor del(cursor);
                del.setPosition(cursor.block().position());
                del.setPosition(cursor.block().position() + 1, QTextCursor::KeepAnchor);
                del.removeSelectedText();
            } else {
                QTextCursor scan(cursor); scan.movePosition(QTextCursor::StartOfBlock);
                int removed = 0;
                while (removed < 4) {
                    const QChar ch = document()->characterAt(scan.position());
                    if (ch != QLatin1Char(' ')) break;
                    ++removed; scan.movePosition(QTextCursor::NextCharacter);
                }
                if (removed) {
                    const int line_start = cursor.block().position();
                    QTextCursor del(cursor);
                    del.setPosition(line_start);
                    del.setPosition(line_start + removed, QTextCursor::KeepAnchor);
                    del.removeSelectedText();
                }
            }
        } else {
            cursor.insertText(QStringLiteral("\t"));
        }
        cursor.endEditBlock();
        return;
    }

    // ── Enter: auto-indent the fresh line ──
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        event->accept();
        const QString line = cursor.block().text();
        QString indent = indent_of(line);
        const QString trimmed = line.trimmed();
        const bool open_ended =
            trimmed.endsWith(QLatin1Char('{')) || trimmed.endsWith(QLatin1Char('(')) ||
            trimmed.endsWith(QLatin1Char('[')) || trimmed.endsWith(QStringLiteral("then")) ||
            trimmed.endsWith(QStringLiteral("do")) || trimmed.endsWith(QStringLiteral("else")) ||
            trimmed.endsWith(QStringLiteral("begin")) || trimmed.endsWith(QStringLiteral(":"));
        const bool closes_block = trimmed.startsWith(QLatin1Char('}')) ||
                                  trimmed.startsWith(QStringLiteral("end"));
        QString pad = indent;
        if (closes_block) {
            if (pad.endsWith(QLatin1Char('\t'))) pad.chop(1);
            else if (pad.endsWith(QStringLiteral("    "))) pad.chop(4);
        }
        insertPlainText(QStringLiteral("\n") + pad + (open_ended ? QStringLiteral("\t") : QString()));
        return;
    }

    // ── Auto-pairing delimiters ("auto framing")
    const QString text = event->text();
    if (text.size() == 1 && !(mods & (Qt::ControlModifier | Qt::AltModifier))) {
        const QChar ch = text.at(0);
        const QChar open_of[3] = {QLatin1Char('('), QLatin1Char('['), QLatin1Char('{')};
        const QChar close_of[3] = {QLatin1Char(')'), QLatin1Char(']'), QLatin1Char('}')};
        for (int i = 0; i < 3; ++i) {
            if (ch == open_of[i]) {
                event->accept();
                if (cursor.hasSelection()) {
                    const QString selected = cursor.selectedText();
                    cursor.insertText(QString(open_of[i]) + selected + QString(close_of[i]));
                    int sel_start = cursor.selectionStart();
                    QTextCursor sel(document());
                    sel.setPosition(sel_start + 1);
                    sel.setPosition(sel_start + 1 + selected.size(), QTextCursor::KeepAnchor);
                    setTextCursor(sel);
                } else {
                    const int pos = cursor.position();
                    insertPlainText(QString(open_of[i]) + QString(close_of[i]));
                    QTextCursor moved(document());
                    moved.setPosition(pos + 1);
                    setTextCursor(moved);
                }
                return;
            }
            if (ch == close_of[i]) {
                const int pos = cursor.position();
                if (document()->characterAt(pos) == ch) {
                    event->accept();
                    QTextCursor moved(document());
                    moved.setPosition(pos + 1);
                    setTextCursor(moved);
                    return;
                }
            }
        }
        if (ch == QLatin1Char('\'') || ch == QLatin1Char('"') || ch == QLatin1Char('`')) {
            event->accept();
            const int pos = cursor.position();
            if (cursor.hasSelection()) {
                const QString selected = cursor.selectedText();
                cursor.insertText(QString(ch) + selected + QString(ch));
                int sel_start = cursor.selectionStart();
                QTextCursor sel(document());
                sel.setPosition(sel_start + 1);
                sel.setPosition(sel_start + 1 + selected.size(), QTextCursor::KeepAnchor);
                setTextCursor(sel);
            } else if (document()->characterAt(pos) == ch) {
                QTextCursor moved(document());
                moved.setPosition(pos + 1);
                setTextCursor(moved);
            } else {
                insertPlainText(QString(ch) + QString(ch));
                QTextCursor moved(document());
                moved.setPosition(pos + 1);
                setTextCursor(moved);
            }
            return;
        }
    }

    QPlainTextEdit::keyPressEvent(event);

    // ── Completer & signature trigger after character input ──
    const bool isShortcut = (mods & Qt::ControlModifier) && event->key() == Qt::Key_Space;
    const bool isTriggerChar = (text.size() == 1 && (text[0] == '.' || text[0] == ':'));
    const bool isTyping = !text.isEmpty() && (text[0].isLetterOrNumber() || text[0] == '_' || text[0] == '$' || isTriggerChar);

    if (text == QStringLiteral("(") || text == QStringLiteral(",")) {
        show_signature_help();
    }

    if (isShortcut || isTriggerChar || isTyping) {
        const QString prefix = textUnderCursor();
        if (isShortcut || isTriggerChar || prefix.length() >= 2) {
            trigger_completion(isShortcut);
        } else {
            if (m_completion_popup) m_completion_popup->hide();
            if (m_completion_doc) m_completion_doc->hide();
            dismiss_ghost_text();
        }
    } else if (is_completion_popup_visible() && !isTyping) {
        m_completion_popup->hide();
        if (m_completion_doc) m_completion_doc->hide();
        dismiss_ghost_text();
    }

    maybe_check_window_guard();
}

bool ScriptIDEWidget::event(QEvent* event) {
    if (event->type() == QEvent::ToolTip) {
        auto* help_event = static_cast<QHelpEvent*>(event);
        QTextCursor cursor = cursorForPosition(help_event->pos());
        cursor.select(QTextCursor::WordUnderCursor);
        QString word = cursor.selectedText().trimmed();
        int line_idx = cursor.blockNumber();
        const qsizetype abs_line = (m_virtual_mode ? m_win_start : 0) + line_idx;

        QStringList tooltip_parts;

        // 1. Diagnostics on this line (absolute line numbers stored)
        for (const auto& diag : m_diagnostics) {
            if (static_cast<qsizetype>(diag.line) == abs_line) {
                QString color = (diag.severity == ruby::filerift::Diagnostic::Error) ? "#e06c75" : "#e5c07b";
                QString label = (diag.severity == ruby::filerift::Diagnostic::Error) ? "Error" : "Warning";
                tooltip_parts.append(QString("<span style='color:%1; font-weight:bold;'>[%2]</span> %3")
                                     .arg(color, label, QString::fromStdString(diag.message).toHtmlEscaped()));
            }
        }

        // 2. FileRift Language Server & Engine Catalog Documentation (local bounded context)
        if (!word.isEmpty()) {
            int local_line = 0;
            std::vector<std::string> local_lines;
            ruby::filerift::AnalysisResult local_analysis;
            if (extract_local_context(local_line, local_lines, local_analysis)) {
                std::string doc = ruby::filerift::FileRiftLS::instance().get_hover_documentation(
                    local_lines, local_analysis, local_line, word.toStdString(), cursor.positionInBlock());
                if (!doc.empty()) {
                    tooltip_parts.append(QString::fromStdString(doc));
                }
            }
        }

        if (!tooltip_parts.isEmpty()) {
            QString html = QString("<div style='background-color:#1e2227; color:#abb2bf; padding:10px 14px; border:1px solid #3e4451; border-radius:8px; font-family:sans-serif; font-size:12px; line-height:1.45; max-width:500px;'>%1</div>")
                .arg(tooltip_parts.join("<hr style='border:0; border-top:1px solid #3e4451; margin:8px 0;'>"));
            QToolTip::showText(help_event->globalPos(), html, this);
            return true;
        } else {
            QToolTip::hideText();
        }
    }
    return QPlainTextEdit::event(event);
}

void ScriptIDEWidget::showQuickDoc() {
    QTextCursor tc = textCursor();
    tc.select(QTextCursor::WordUnderCursor);
    QString word = tc.selectedText().trimmed();
    if (word.isEmpty()) return;

    int local_line = 0;
    std::vector<std::string> local_lines;
    ruby::filerift::AnalysisResult local_analysis;
    if (!extract_local_context(local_line, local_lines, local_analysis)) return;

    std::string doc = ruby::filerift::FileRiftLS::instance().get_hover_documentation(
        local_lines, local_analysis, local_line, word.toStdString(), textCursor().positionInBlock());
    if (doc.empty()) return;

    QRect cr = cursorRect();
    QPoint global_pos = mapToGlobal(cr.bottomRight());
    QString html = QString("<div style='background-color:#1e2227; color:#abb2bf; padding:10px 14px; border:1px solid #3e4451; border-radius:8px; font-family:sans-serif; font-size:12px; line-height:1.45; max-width:500px;'>%1</div>")
        .arg(QString::fromStdString(doc));
    QToolTip::showText(global_pos, html, this, QRect(), 10000);
}

// ─── Find bar (RAM-text search) ─────────────────────────────────────────────
void ScriptIDEWidget::toggle_find_bar() {
    if (!m_find_bar) return;
    if (m_find_bar->isVisible()) {
        m_find_bar->hide();
        setFocus();
        return;
    }
    if (m_busy_loading) finish_stream();
    // pre-fill with the word under the cursor
    QTextCursor tc = textCursor();
    tc.select(QTextCursor::WordUnderCursor);
    const QString sel = tc.selectedText();
    if (!sel.isEmpty() && m_find_edit->text().isEmpty()) m_find_edit->setText(sel);
    m_find_bar->show();
    m_find_bar->raise();
    layout_find_bar();
    m_find_edit->setFocus();
    m_find_edit->selectAll();
}

static QString find_source_text(ScriptIDEWidget* w) {
    // One whole-text copy made on the GUI thread (RAM; COW cheap).
    return w->full_text();
}

void ScriptIDEWidget::schedule_find_count() {
    const QString needle = m_find_edit->text();
    const Qt::CaseSensitivity cs = m_find_case->isChecked() ? Qt::CaseSensitive : Qt::CaseInsensitive;
    m_find_last_needle = needle;
    m_find_last_cs = cs;
    if (needle.isEmpty()) {
        m_find_last_count = 0;
        m_find_count->setText("");
        return;
    }
    if (m_find_counting) return;   // a worker is already running
    m_find_count->setText("…");
    const qsizetype total_chars = full_text().size();
    if (total_chars <= kFindCountSyncMaxChars) {
        const QString src = find_source_text(this);
        m_find_last_count = src.count(needle, cs);
        m_find_count->setText(QString("0 / %1").arg(m_find_last_count));
        return;
    }
    // huge: count off the GUI thread
    m_find_counting = true;
    const quint64 gen = m_gen;
    const QString src = find_source_text(this);   // single shared copy
    auto worker_lambda = [this, gen, src, needle, cs]() {
        const qsizetype count = src.count(needle, cs);
        auto pack = std::make_shared<FindPack>();
        pack->gen = gen;
        pack->count = count;
        {
            std::lock_guard<std::mutex> lk(m_result_mutex);
            m_find_pack = std::move(pack);
        }
    };
    spawn_worker(std::move(worker_lambda));
}

void ScriptIDEWidget::find_next(bool backwards) {
    if (m_busy_loading) finish_stream();
    const QString needle = m_find_edit->text();
    if (needle.isEmpty()) return;
    const Qt::CaseSensitivity cs = m_find_case->isChecked() ? Qt::CaseSensitive : Qt::CaseInsensitive;

    QString src;
    qsizetype from = -1;
    QTextCursor cur = textCursor();
    if (cur.hasSelection() && m_find_last_needle == needle) {
        from = cur.selectionStart();
        if (backwards) from = cur.selectionStart() - 1;
        else from = cur.selectionEnd();
    } else {
        const int pos = cur.position();
        from = backwards ? pos - 1 : pos;
    }
    if (from < 0) from = 0;

    if (m_virtual_mode && m_vbuf) {
        flush_window_to_buffer();
        src = m_vbuf->text();
    } else {
        src = toPlainText();   // whole doc (full mode); moderate cost
    }
    if (src.isEmpty()) return;

    qsizetype hit = backwards
        ? src.lastIndexOf(needle, from, cs)
        : src.indexOf(needle, from, cs);
    if (hit < 0) {
        hit = backwards
            ? src.lastIndexOf(needle, cs)
            : src.indexOf(needle, 0, cs);
    }
    if (hit < 0) {
        m_find_count->setText(QString("0 / %1").arg(m_find_last_count));
        return;
    }

    // Convert character hit into a line and select it.
    const qsizetype line = m_virtual_mode
        ? m_vbuf->line_at(hit)
        : static_cast<qsizetype>(document()->findBlock(hit).blockNumber());
    jump_to_line(static_cast<int>(line + 1));
    // Re-find inside the (possibly repaged) document: recompute relative pos.
    QTextCursor c = textCursor();
    c.setPosition(0);
    qsizetype rel = hit;
    if (m_virtual_mode) rel = hit - m_vbuf->line_start(line);
    if (!m_virtual_mode) {
        c.setPosition(0);
    }
    (void)rel;
    // move to the match using document search from the window's line start
    if (m_virtual_mode) {
        QTextBlock b = document()->findBlockByNumber(static_cast<int>(line - m_win_start));
        QTextCursor search_cursor(b);
        QTextDocument::FindFlags flags = QTextDocument::FindCaseSensitively;
        if (cs == Qt::CaseInsensitive) flags = {};
        QTextCursor found = document()->find(needle, search_cursor, flags);
        if (!found.isNull()) {
            setTextCursor(found);
            centerCursor();
        }
    } else {
        QTextDocument::FindFlags flags = QTextDocument::FindCaseSensitively;
        if (cs == Qt::CaseInsensitive) flags = {};
        QTextCursor found = document()->find(needle, textCursor(), flags);
        if (found.isNull()) found = document()->find(needle, 0, flags);
        if (!found.isNull()) {
            setTextCursor(found);
            centerCursor();
        }
    }
    m_find_last_needle = needle;
}

} // namespace ruby::editor
