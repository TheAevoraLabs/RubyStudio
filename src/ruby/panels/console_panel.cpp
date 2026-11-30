#include "console_panel.h"

#include <QDir>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QShortcut>
#include <QTabWidget>
#include <QTextCursor>
#include <QVBoxLayout>
#ifdef __linux__
#include <unistd.h>
#endif

namespace ruby::panels {
namespace {

constexpr auto Accent = "#8fc8ff";
constexpr auto Error = "#f99aa8";
constexpr auto Prompt = "#a5d383";
constexpr qint64 LuaLimit = 64 * 1024;

QString shellText(QString text)
{
    static const QRegularExpression ansi(QStringLiteral("\\x1b\\[[0-?]*[ -/]*[@-~]"));
    text.remove(ansi);
    return text;
}

}

ConsoleInput::ConsoleInput(QWidget* parent) : QLineEdit(parent) {}

void ConsoleInput::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Up || event->key() == Qt::Key_Down) {
        emit historyRequested(event->key() == Qt::Key_Up ? -1 : 1);
        event->accept();
        return;
    }
    QLineEdit::keyPressEvent(event);
}

ConsolePanel::ConsolePanel(QWidget* parent)
    : QWidget(parent), m_tabs(new QTabWidget(this)), m_status(new QLabel(this)),
      m_hint(new QLabel(this)), m_runFile(new QPushButton(tr("Run Lua File…"), this)),
      m_editLua(new QPushButton(tr("Edit & Run…"), this)),
      m_stopShell(new QPushButton(tr("Restart Bash"), this)), m_shell(new QProcess(this)),
      m_workspace(QDir::homePath()), m_gameStatus(tr("Game stopped"))
{
    setObjectName("StudioTerminal");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 6, 8, 8);
    layout->setSpacing(4);
    auto* header = new QHBoxLayout;
    m_status->setProperty("role", "chip");
    header->addWidget(m_status);
    m_hint->setProperty("role", "muted");
    m_hint->setWordWrap(true);
    header->addWidget(m_hint, 1);
    header->addWidget(m_runFile);
    header->addWidget(m_editLua);
    header->addWidget(m_stopShell);
    auto* clear = new QPushButton(tr("Clear"), this);
    header->addWidget(clear);
    layout->addLayout(header);

    m_tabs->setDocumentMode(true);
    addCommandPage(Bash, tr("Bash"), QStringLiteral("$"), tr("Enter a shell command…"));
    addCommandPage(ViewportLua, tr("Viewport Lua"), QStringLiteral("lua>"), tr("Enter a chunk for the viewport simulation…"));
    addCommandPage(SwLua, tr("SwLua"), QStringLiteral("swlua>"), tr("Enter a chunk for the launched ReCaver game…"));
    addCommandPage(RubyLog, tr("Ruby Log"), {}, {});
    layout->addWidget(m_tabs, 1);

    connect(clear, &QPushButton::clicked, this, [this] {
        m_pages[m_tabs->currentIndex()].output->clear();
    });
    connect(m_runFile, &QPushButton::clicked, this, &ConsolePanel::runLuaFile);
    connect(m_editLua, &QPushButton::clicked, this, &ConsolePanel::editLuaChunk);
    connect(m_stopShell, &QPushButton::clicked, m_shell, &QProcess::kill);
    connect(m_tabs, &QTabWidget::currentChanged, this, [this](int index) {
        updateControls();
        if (auto* input = m_pages[index].input) input->setFocus();
    });

    m_shell->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_shell, &QProcess::readyReadStandardOutput, this, [this] {
        auto* output = m_pages[Bash].output;
        output->moveCursor(QTextCursor::End);
        output->insertPlainText(shellText(QString::fromUtf8(m_shell->readAllStandardOutput())));
        output->ensureCursorVisible();
    });
    connect(m_shell, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
        append(Bash, tr("Bash exited (%1). Enter a command to start it again.").arg(code), Accent);
    });
    connect(m_shell, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) append(Bash, m_shell->errorString(), Error);
    });
    connect(m_shell, &QProcess::stateChanged, this, [this] { updateControls(); });
    updateControls();
}

ConsolePanel::~ConsolePanel()
{
    if (m_shell->state() == QProcess::NotRunning) return;
    disconnect(m_shell, nullptr, this, nullptr);
    m_shell->kill();
    m_shell->waitForFinished(500);
}

void ConsolePanel::addCommandPage(Page page, const QString& label, const QString& prompt,
                                   const QString& placeholder)
{
    auto* widget = new QWidget(m_tabs);
    auto* layout = new QVBoxLayout(widget);
    layout->setContentsMargins(4, 5, 4, 0);
    layout->setSpacing(5);
    auto& entry = m_pages[page];
    const auto font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    entry.output = new QPlainTextEdit(widget);
    entry.output->setFont(font);
    entry.output->setReadOnly(true);
    entry.output->setProperty("role", "output");
    entry.output->setMaximumBlockCount(12000);
    entry.output->setLineWrapMode(QPlainTextEdit::NoWrap);
    entry.output->setAccessibleName(tr("%1 output").arg(label));
    layout->addWidget(entry.output, 1);
    if (!prompt.isEmpty()) {
        auto* row = new QHBoxLayout;
        auto* marker = new QLabel(prompt, widget);
        marker->setProperty("role", "prompt");
        marker->setFont(font);
        row->addWidget(marker);
        entry.input = new ConsoleInput(widget);
        entry.input->setFont(font);
        entry.input->setProperty("role", "command");
        entry.input->setAccessibleName(tr("%1 command").arg(label));
        entry.input->setPlaceholderText(placeholder);
        row->addWidget(entry.input, 1);
        layout->addLayout(row);
        connect(entry.input, &QLineEdit::returnPressed, this, [this, page] {
            const auto command = m_pages[page].input->text();
            if (page == Bash) run_command(command);
            else submitLua(page, command);
        });
        connect(entry.input, &ConsoleInput::historyRequested, this,
                [this, page](int direction) { useHistory(page, direction); });
    }
    m_tabs->addTab(widget, label);
}

void ConsolePanel::updateControls()
{
    const auto page = static_cast<Page>(m_tabs->currentIndex());
    m_runFile->setVisible(page == ViewportLua || page == SwLua);
    m_runFile->setEnabled(page == ViewportLua ? m_viewportReady : m_gameReady);
    m_editLua->setVisible(page == ViewportLua || page == SwLua);
    m_editLua->setEnabled(m_runFile->isEnabled());
    m_stopShell->setVisible(page == Bash);
    m_stopShell->setEnabled(m_shell->state() != QProcess::NotRunning);
    switch (page) {
    case Bash:
        m_status->setText(tr("Local"));
        m_hint->setText(tr("Bash · %1 · help, clear, perf, open <file>").arg(shellDirectory()));
        break;
    case ViewportLua:
        m_status->setText(m_viewportReady ? tr("Simulation") : tr("Stopped"));
        m_hint->setText(tr("Uses the scene VM in the active viewport. Start Play to connect."));
        break;
    case SwLua:
        m_status->setText(m_gameStatus);
        m_hint->setText(tr("Uses the ReCaver process started by Launch Game."));
        break;
    case RubyLog:
        m_status->setText(tr("Editor"));
        m_hint->setText(tr("Ruby and ReCaver messages"));
        break;
    }
}

void ConsolePanel::append(Page page, const QString& text, const QString& color)
{
    auto* output = m_pages[page].output;
    const bool wasAtEnd = output->verticalScrollBar()->value() == output->verticalScrollBar()->maximum();
    if (color.isEmpty()) output->appendPlainText(text);
    else output->appendHtml(QStringLiteral("<span style=\"color:%1\">%2</span>")
        .arg(color, text.toHtmlEscaped().replace('\n', QStringLiteral("<br>"))));
    if (wasAtEnd) output->ensureCursorVisible();
}

void ConsolePanel::append_line(const QString& text, const QString& color)
{
    append(RubyLog, text, color.startsWith('#') ? color : color == "error" ? Error : QString());
}

void ConsolePanel::setWorkingDirectory(const QString& directory)
{
    m_workspace = QDir(directory).exists() && !directory.isEmpty() ? directory : QDir::homePath();
    updateControls();
}

void ConsolePanel::focusCommand()
{
    if (auto* input = m_pages[m_tabs->currentIndex()].input) input->setFocus();
    else m_tabs->setFocus();
}

QString ConsolePanel::shellDirectory() const
{
#ifdef __linux__
    if (m_shell->processId() > 0) {
        const auto path = QFileInfo(QStringLiteral("/proc/%1/cwd").arg(m_shell->processId())).symLinkTarget();
        if (!path.isEmpty()) return path;
    }
#endif
    return m_workspace;
}

void ConsolePanel::startShell()
{
    if (m_shell->state() != QProcess::NotRunning) return;
    m_shell->setWorkingDirectory(m_workspace);
    m_shell->start(QStringLiteral("bash"), {"--noprofile", "--norc"});
}

void ConsolePanel::run_command(const QString& command)
{
    const auto trimmed = command.trimmed();
    if (trimmed.isEmpty()) return;
    remember(Bash, command);
    if (trimmed == "clear" || trimmed == "cls") {
        m_pages[Bash].output->clear();
        return;
    }
    append(Bash, QStringLiteral("$ ") + command, Prompt);
    if (trimmed == "help") {
        append(Bash, tr("clear · Clear Bash output\nperf / fps · Show Ruby memory usage\nopen <file> · Open a file in Ruby\nOther lines run in the persistent Bash session."), Accent);
    } else if (trimmed == "perf" || trimmed == "fps") {
#ifdef __linux__
        QFile memory(QStringLiteral("/proc/self/statm"));
        if (memory.open(QIODevice::ReadOnly)) {
            const auto values = memory.readLine().simplified().split(' ');
            if (values.size() > 1)
                append(Bash, tr("Ruby resident memory: %1 MiB").arg(
                    values[1].toDouble() * sysconf(_SC_PAGESIZE) / (1024.0 * 1024.0), 0, 'f', 1), Accent);
        }
#else
        append(Bash, tr("Memory counters are available on Linux."), Accent);
#endif
    } else if (trimmed.startsWith("open ")) {
        auto path = trimmed.mid(5).trimmed();
        if (path.size() >= 2 && ((path.startsWith('"') && path.endsWith('"')) ||
                                 (path.startsWith('\'') && path.endsWith('\''))))
            path = path.mid(1, path.size() - 2);
        if (path.startsWith("~/")) path = QDir::home().filePath(path.mid(2));
        const QFileInfo file(QDir(shellDirectory()), path);
        if (file.isFile()) emit openFileRequested(file.absoluteFilePath());
        else append(Bash, tr("File not found: %1").arg(path), Error);
    } else {
        startShell();
        m_shell->write(command.toUtf8() + '\n');
    }
}

void ConsolePanel::remember(Page page, const QString& command)
{
    auto& entry = m_pages[page];
    if (entry.history.isEmpty() || entry.history.last() != command) entry.history.append(command);
    while (entry.history.size() > 300) entry.history.removeFirst();
    entry.historyIndex = -1;
    entry.input->clear();
}

void ConsolePanel::useHistory(Page page, int direction)
{
    auto& entry = m_pages[page];
    if (entry.history.isEmpty()) return;
    auto index = entry.historyIndex < 0 ? entry.history.size() : entry.historyIndex;
    index = qBound(qsizetype(0), index + direction, entry.history.size());
    entry.historyIndex = index == entry.history.size() ? -1 : static_cast<int>(index);
    entry.input->setText(entry.history.value(entry.historyIndex));
}

void ConsolePanel::setViewportLuaReady(bool ready)
{
    m_viewportReady = ready;
    updateControls();
}

void ConsolePanel::setGameLuaStatus(const QString& status, bool ready)
{
    m_gameStatus = status;
    m_gameReady = ready;
    updateControls();
}

void ConsolePanel::appendLuaResult(bool game, bool success, const QString& text)
{
    append(game ? SwLua : ViewportLua, text.isEmpty() && success ? tr("OK") : text.trimmed(),
           success ? Accent : Error);
}

void ConsolePanel::submitLua(Page page, const QString& source, const QString& label)
{
    if (source.trimmed().isEmpty()) return;
    if (label.isEmpty()) remember(page, source);
    append(page, QStringLiteral("› ") + (label.isEmpty() ? source : label), Prompt);
    if (source.toUtf8().size() > LuaLimit) {
        append(page, tr("Lua chunks are limited to 64 KiB."), Error);
        return;
    }
    if (page == ViewportLua) {
        if (m_viewportReady) emit viewportLuaRequested(source);
        else append(page, tr("Start viewport simulation first."), Error);
    } else {
        if (m_gameReady) emit gameLuaRequested(source);
        else append(page, tr("Launch a ReCaver build with SwLua support first."), Error);
    }
}

void ConsolePanel::runLuaFile()
{
    const auto page = static_cast<Page>(m_tabs->currentIndex());
    const auto path = QFileDialog::getOpenFileName(this, tr("Run Lua File"), m_workspace, tr("Lua scripts (*.lua)"));
    if (path.isEmpty()) return;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > LuaLimit) {
        append(page, tr("Could not read a Lua file of 64 KiB or less."), Error);
        return;
    }
    submitLua(page, QString::fromUtf8(file.read(LuaLimit + 1)), tr("Run %1").arg(QFileInfo(path).fileName()));
}

void ConsolePanel::editLuaChunk()
{
    const auto page = static_cast<Page>(m_tabs->currentIndex());
    QDialog dialog(this);
    dialog.setWindowTitle(page == SwLua ? tr("SwLua Script") : tr("Viewport Lua Script"));
    dialog.resize(630, 350);
    auto* layout = new QVBoxLayout(&dialog);
    auto* source = new QPlainTextEdit(m_pages[page].input->text(), &dialog);
    source->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    source->setPlaceholderText(tr("Enter a Lua script…"));
    layout->addWidget(source, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Cancel, &dialog);
    auto* run = buttons->addButton(tr("Run"), QDialogButtonBox::AcceptRole);
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Return), &dialog, run, &QPushButton::click);
    source->setFocus();
    if (dialog.exec() == QDialog::Accepted)
        submitLua(page, source->toPlainText(), tr("Run editor script"));
}

}
