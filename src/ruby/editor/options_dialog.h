#pragma once

#include <QDialog>

class QLabel;
class QListWidget;
class QStackedWidget;

namespace ruby::editor {

enum class OptionsPage { Appearance, Integrations, Desktop, Help, EngineDocs, About };

class OptionsDialog final : public QDialog {
    Q_OBJECT

public:
    explicit OptionsDialog(QWidget* parent);
    void openPage(OptionsPage page);

private:
    void selectPage(int index);

    QLabel* m_title;
    QListWidget* m_navigation;
    QStackedWidget* m_pages;
};

} // namespace ruby::editor
