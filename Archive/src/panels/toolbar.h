#pragma once
// ============================================================================
// toolbar.h — Studio Top Toolbar
// ============================================================================

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>

class StudioToolbar : public QWidget {
    Q_OBJECT

public:
    explicit StudioToolbar(QWidget* parent = nullptr);

    void set_project_info(const QString& id, const QString& name);
    void clear_project_info();
    void set_device_status(bool connected, const QString& serial = QString());

signals:
    void scrcpyRequested();
    void syncRequested();

private:
    QLabel*      m_logo_icon    = nullptr;
    QLabel*      m_app_title    = nullptr;
    QLabel*      m_breadcrumb   = nullptr;
    QLabel*      m_device_dot   = nullptr;
    QLabel*      m_device_label = nullptr;
    QPushButton* m_btn_scrcpy   = nullptr;
    QPushButton* m_btn_sync     = nullptr;
};
