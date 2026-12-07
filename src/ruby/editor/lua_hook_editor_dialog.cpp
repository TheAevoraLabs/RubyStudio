#include "lua_hook_editor_dialog.h"

#include "script_ide_widget.h"
#include "caver/editor/FileRift.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>
#include <memory>

namespace ruby::editor {
namespace {

QLabel* plainLabel(QWidget* parent, const QString& text, const char* role) {
    auto* label = new QLabel(text, parent);
    label->setTextFormat(Qt::PlainText);
    label->setProperty("role", role);
    label->setWordWrap(true);
    return label;
}

struct HookDraft {
    QString loadedSource;
    int selected = -1;
    int errorLine = 0;
    bool clear = false;
    bool loading = false;
};

} // namespace

LuaHookEditorDialog::LuaHookEditorDialog(QWidget* parent, const QString& objectName,
    const QVector<LuaHookEntry>& hooks, int preferred, Apply apply) : QDialog(parent) {
    setObjectName(QStringLiteral("RubyLuaHookEditor"));
    setWindowTitle(tr("Script Hooks"));
    setMinimumSize(650, 450);
    resize(930, 595);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14, 12, 14, 12);
    root->addWidget(plainLabel(this, tr("Script Hooks"), "pageTitle"));
    root->addWidget(plainLabel(this, objectName, "muted"));

    auto* splitter = new QSplitter(Qt::Horizontal, this);
    splitter->setChildrenCollapsible(false);
    root->addWidget(splitter, 1);
    auto* list = new QListWidget(splitter);
    list->setObjectName(QStringLiteral("LuaHookList"));
    list->setAccessibleName(tr("Available script hooks"));
    list->setMinimumWidth(200);
    for (const auto& hook : hooks) {
        const auto state = !hook.readOnlyReason.isEmpty() ? tr("Read-only")
            : hook.bytecodeOnly ? tr("Compiled only") : hook.source.isEmpty() ? tr("Empty") : tr("Lua");
        auto* item = new QListWidgetItem(hook.label, list);
        item->setToolTip(tr("%1 · %2\n%3").arg(hook.origin, state, hook.readOnlyReason));
    }

    auto* body = new QWidget(splitter);
    auto* content = new QVBoxLayout(body);
    content->setContentsMargins(8, 0, 0, 0);
    content->setSpacing(6);
    auto* title = plainLabel(body, {}, "settingHeading");
    content->addWidget(title);
    auto* context = plainLabel(body, {}, "muted");
    content->addWidget(context);
    auto* editor = new ScriptIDEWidget(body);
    editor->setObjectName(QStringLiteral("LuaHookSource"));
    editor->setAccessibleName(tr("Scene hook Lua source"));
    editor->set_scene_lua_context(true);
    content->addWidget(editor, 1);

    auto* feedback = new QHBoxLayout;
    auto* status = plainLabel(body, {}, "muted");
    status->setObjectName(QStringLiteral("LuaHookStatus"));
    status->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto* jump = new QPushButton(tr("Go to error"), body);
    jump->setAutoDefault(false);
    feedback->addWidget(status, 1);
    feedback->addWidget(jump, 0);
    content->addLayout(feedback);

    auto* buttons = new QHBoxLayout;
    auto* clear = new QPushButton(tr("Clear Script"), body);
    clear->setProperty("class", "danger");
    clear->setAutoDefault(false);
    buttons->addWidget(clear);
    buttons->addStretch(1);
    auto* cancel = new QPushButton(tr("Close"), body);
    auto* save = new QPushButton(tr("Apply Script"), body);
    save->setProperty("class", "primary");
    cancel->setAutoDefault(false);
    save->setAutoDefault(false);
    save->hide();
    buttons->addWidget(cancel);
    buttons->addWidget(save);
    content->addLayout(buttons);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({258, 640});

    const auto entries = std::make_shared<const QVector<LuaHookEntry>>(hooks);
    const auto draft = std::make_shared<HookDraft>();
    auto* debounce = new QTimer(this);
    debounce->setSingleShot(true);
    debounce->setInterval(200);
    const auto message = [status, jump, draft](const QString& text, bool error, int line = 0) {
        status->setProperty("role", error ? "error" : "muted");
        status->style()->unpolish(status);
        status->style()->polish(status);
        status->setText(text);
        draft->errorLine = line;
        jump->setVisible(line > 0);
    };
    const auto validate = [=] {
        save->setEnabled(false);
        clear->setEnabled(false);
        if (draft->loading) {
            save->hide();
            return false;
        }
        if (draft->selected < 0) {
            message(tr("This object has no script hooks."), false);
            return false;
        }
        const auto& hook = entries->at(draft->selected);
        if (!hook.readOnlyReason.isEmpty()) {
            message(hook.readOnlyReason, false);
            return false;
        }
        const auto source = editor->full_text();
        const bool changed = source != draft->loadedSource;
        save->setVisible(changed || draft->clear);
        cancel->setText(changed || draft->clear ? tr("Cancel") : tr("Close"));
        clear->setEnabled(!draft->clear && (hook.bytecodeOnly || !hook.source.isEmpty() || !source.isEmpty()));
        if (draft->clear) {
            save->setEnabled(true);
            message(tr("Apply Clear to remove the script from this object."), false);
            return true;
        }
        if (source.trimmed().isEmpty()) {
            message(hook.bytecodeOnly ? tr("This hook contains compiled code only. Add source or clear the script.")
                : tr("Enter Lua source, or use Clear Script to remove an existing hook."), false);
            return false;
        }
        std::string error;
        if (!Caver::FileRift::ValidateLuaHookSource(source.toStdString(), &error)) {
            const auto detail = QString::fromStdString(error);
            static const QRegularExpression lineNumber(QStringLiteral("^Lua hook:(\\d+):"));
            message(detail, true, lineNumber.match(detail).captured(1).toInt());
            return false;
        }
        save->setEnabled(changed);
        message(changed ? tr("Syntax valid. Ctrl+S to apply.") : tr("Syntax valid."), false);
        return changed;
    };
    connect(debounce, &QTimer::timeout, this, [validate] { validate(); });
    connect(editor, &ScriptIDEWidget::textChanged, this, [=] {
        if (draft->loading) return;
        draft->clear = false;
        save->setText(tr("Apply Script"));
        save->setEnabled(false);
        message(tr("Checking Lua syntax…"), false);
        debounce->start();
    });
    connect(editor, &ScriptIDEWidget::fileFullyLoaded, this, [=] {
        if (!draft->loading || draft->selected < 0) return;
        // Compare against the loaded editor buffer, including Qt's newline normalization.
        draft->loadedSource = editor->full_text();
        editor->setReadOnly(!entries->at(draft->selected).readOnlyReason.isEmpty());
        draft->loading = false;
        validate();
    });
    connect(list, &QListWidget::currentRowChanged, this, [=](int row) {
        if (row < 0) return;
        if (draft->selected >= 0 && !draft->loading &&
            (draft->clear || editor->full_text() != draft->loadedSource) &&
            QMessageBox::question(this, tr("Discard script edits?"),
                tr("Switch hooks and discard the edits to the current script?"),
                QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Discard) {
            const QSignalBlocker blocker(list);
            list->setCurrentRow(draft->selected);
            return;
        }
        debounce->stop();
        draft->selected = row;
        draft->loading = true;
        draft->clear = false;
        const auto& hook = entries->at(row);
        title->setText(hook.label);
        context->setText(tr("SwLua · Scene hook · %1").arg(hook.origin));
        save->setText(tr("Apply Script"));
        save->hide();
        clear->setEnabled(false);
        cancel->setText(tr("Close"));
        message(tr("Loading script…"), false);
        editor->load_buffer(hook.source, QStringLiteral("scene-hook.lua"));
    });
    connect(clear, &QPushButton::clicked, this, [=] {
        auto cursor = editor->textCursor();
        cursor.select(QTextCursor::Document);
        cursor.removeSelectedText();
        const auto& hook = entries->at(draft->selected);
        draft->clear = hook.bytecodeOnly || !hook.source.isEmpty();
        debounce->stop();
        save->setText(draft->clear ? tr("Apply Clear") : tr("Apply Script"));
        validate();
    });
    connect(jump, &QPushButton::clicked, this, [=] {
        editor->setFocus();
        editor->jump_to_line(draft->errorLine);
    });
    const auto submit = [=] {
        debounce->stop();
        if (!validate()) return;
        const auto error = apply(draft->selected, draft->clear ? std::nullopt : std::optional<QString>(editor->full_text()));
        if (error.isEmpty()) accept();
        else message(error, true);
    };
    connect(save, &QPushButton::clicked, this, submit);
    auto* shortcut = new QShortcut(QKeySequence::Save, this);
    connect(shortcut, &QShortcut::activated, this, submit);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    if (!hooks.isEmpty()) list->setCurrentRow(qBound(0, preferred, static_cast<int>(hooks.size()) - 1));
    else {
        editor->setReadOnly(true);
        validate();
    }
    editor->setFocus();
}

} // namespace ruby::editor
