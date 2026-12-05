#pragma once
// ============================================================================
// desktop_integration_dialog.h — OS Desktop Entry & File Associations Settings
// ============================================================================

#include <QWidget>
#include <QList>
#include <QString>

class QLabel;
class QPushButton;
class QCheckBox;
class QTableWidget;

namespace ruby::editor {

class DesktopIntegrationPanel : public QWidget {
    Q_OBJECT

public:
    explicit DesktopIntegrationPanel(QWidget* parent = nullptr);
    ~DesktopIntegrationPanel() override = default;

private slots:
    void onInstallDesktopEntry();
    void onUninstallDesktopEntry();
    void onRegisterSelected();
    void onUnregisterSelected();
    void onSelectAll(bool select);
    void refresh_status();

private:
    void setup_ui();


    QLabel* m_status_label = nullptr;
    QPushButton* m_btn_install_entry = nullptr;
    QPushButton* m_btn_uninstall_entry = nullptr;

    QTableWidget* m_formats_table = nullptr;
    QList<QCheckBox*> m_format_checkboxes;
    QLabel* m_info_label = nullptr;
};

} // namespace ruby::editor
