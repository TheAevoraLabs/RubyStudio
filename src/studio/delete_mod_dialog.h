#pragma once

#include <QDialog>
#include <functional>
#include <utility>

class QComboBox;
class QLabel;
class QPushButton;

class DeleteModDialog : public QDialog {
    Q_OBJECT

public:
    explicit DeleteModDialog(QWidget* parent = nullptr);
    void set_before_delete(std::function<bool(const QString&)> callback) { m_before_delete = std::move(callback); }
    void set_selected_mod(const QString& mod_id_or_path);

private:
    void delete_selected();

    std::function<bool(const QString&)> m_before_delete;
    QComboBox* m_projects;
    QLabel* m_path;
    QPushButton* m_delete;
};
