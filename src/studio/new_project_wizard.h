#pragma once

#include <QDialog>
#include "project_manager.h"

class QLabel;
class QLineEdit;
class QTextEdit;

class NewProjectWizard : public QDialog {
    Q_OBJECT

public:
    explicit NewProjectWizard(QWidget* parent = nullptr);
    ModProject get_project() const { return m_project; }

private:
    void update_destination();
    void choose_icon();
    void create();

    QLineEdit* m_id;
    QLineEdit* m_name;
    QLineEdit* m_version;
    QLineEdit* m_author;
    QLineEdit* m_source;
    QTextEdit* m_description;
    QLabel* m_destination;
    QLabel* m_icon;
    QLabel* m_error;
    QString m_icon_path;
    ModProject m_project;
};
