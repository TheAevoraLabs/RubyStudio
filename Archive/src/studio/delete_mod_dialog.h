#pragma once
// ============================================================================
// delete_mod_dialog.h — Delete Mod Project Dialog (PC + Android /Android/data)
// ============================================================================

#include <QDialog>
#include <QComboBox>
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include "project_manager.h"

class DeleteModDialog : public QDialog {
    Q_OBJECT

public:
    explicit DeleteModDialog(QWidget* parent = nullptr);

    void refresh_mod_list();
    void set_selected_mod(const QString& mod_id_or_path);

signals:
    void modDeleted(const QString& mod_id);

private slots:
    void on_mod_selected(int index);
    void on_delete_clicked();

private:
    struct ModItem {
        QString id;
        QString name;
        QString version;
        QString local_path;
        bool exists_on_pc = false;
        bool exists_on_device = false;
    };

    void setup_ui();
    void update_info_display(const ModItem& item);

    QList<ModItem>  m_items;
    QComboBox*      m_combo_mods       = nullptr;
    QLabel*         m_lbl_name         = nullptr;
    QLabel*         m_lbl_id           = nullptr;
    QLabel*         m_lbl_local_path   = nullptr;
    QLabel*         m_lbl_device_path  = nullptr;
    QLabel*         m_lbl_device_state = nullptr;

    QCheckBox*      m_chk_delete_local     = nullptr;
    QCheckBox*      m_chk_delete_device    = nullptr;
    QCheckBox*      m_chk_preserve_saves   = nullptr;
    QPushButton*    m_btn_delete           = nullptr;
};
