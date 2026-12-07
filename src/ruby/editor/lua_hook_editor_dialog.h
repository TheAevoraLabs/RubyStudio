#pragma once

#include <QDialog>
#include <QString>
#include <QVector>
#include <functional>
#include <optional>

namespace ruby::editor {

struct LuaHookEntry {
    QString label;
    QString source;
    QString origin;
    QString readOnlyReason;
    bool bytecodeOnly = false;
};

class LuaHookEditorDialog final : public QDialog {
    Q_OBJECT

public:
    // A missing source explicitly clears the selected authored hook.
    using Apply = std::function<QString(int, const std::optional<QString>&)>;

    LuaHookEditorDialog(QWidget* parent, const QString& objectName,
                        const QVector<LuaHookEntry>& hooks, int preferred, Apply apply);
};

} // namespace ruby::editor
