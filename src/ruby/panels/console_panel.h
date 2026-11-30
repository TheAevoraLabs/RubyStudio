#pragma once

#include <QLineEdit>
#include <QProcess>
#include <QStringList>
#include <QWidget>

class QLabel;
class QPlainTextEdit;
class QPushButton;
class QTabWidget;

namespace ruby::panels {

class ConsoleInput final : public QLineEdit {
    Q_OBJECT
public:
    explicit ConsoleInput(QWidget* parent = nullptr);

signals:
    void historyRequested(int direction);

protected:
    void keyPressEvent(QKeyEvent* event) override;
};

class ConsolePanel final : public QWidget {
    Q_OBJECT
public:
    explicit ConsolePanel(QWidget* parent = nullptr);
    ~ConsolePanel() override;

    void append_line(const QString& text, const QString& color = {});
    void run_command(const QString& command);
    void setWorkingDirectory(const QString& directory);
    void setViewportLuaReady(bool ready);
    void setGameLuaStatus(const QString& status, bool ready);
    void appendLuaResult(bool game, bool success, const QString& text);
    void focusCommand();

signals:
    void openFileRequested(const QString& path);
    void viewportLuaRequested(const QString& source);
    void gameLuaRequested(const QString& source);

private:
    enum Page { Bash, ViewportLua, SwLua, RubyLog };
    struct CommandPage {
        QPlainTextEdit* output = nullptr;
        ConsoleInput* input = nullptr;
        QStringList history;
        int historyIndex = -1;
    };

    void addCommandPage(Page page, const QString& label, const QString& prompt,
                        const QString& placeholder);
    void submitLua(Page page, const QString& source, const QString& label = {});
    void runLuaFile();
    void editLuaChunk();
    void updateControls();
    void startShell();
    QString shellDirectory() const;
    void append(Page page, const QString& text, const QString& color = {});
    void remember(Page page, const QString& command);
    void useHistory(Page page, int direction);

    QTabWidget* m_tabs;
    QLabel* m_status;
    QLabel* m_hint;
    QPushButton* m_runFile;
    QPushButton* m_editLua;
    QPushButton* m_stopShell;
    QProcess* m_shell;
    CommandPage m_pages[4];
    QString m_workspace;
    QString m_gameStatus;
    bool m_gameReady = false;
    bool m_viewportReady = false;
};

}
