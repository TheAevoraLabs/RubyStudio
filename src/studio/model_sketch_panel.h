#pragma once

#include <QWidget>

#include <memory>

class RecaverModelViewport;

class ModelSketchPanel final : public QWidget {
    Q_OBJECT
public:
    explicit ModelSketchPanel(RecaverModelViewport* viewport, QWidget* parent = nullptr);
    ~ModelSketchPanel() override;

    void activate(const QString& path, const QString& resources);
    bool begin();
    bool finish(const QString& path);
    bool save();
    bool saveDocument(const QString& path);
    bool editing() const;
    bool dirty(const QString& path) const;
    void undo();
    void redo();
    static bool supports(const QString& path);
    static QString createWorldMesh(QWidget* parent, const QString& directory);

signals:
    void changed();
    void assetSaved(const QString& path);
    void blenderRequested(const QString& path);

private:
    struct State;
    std::unique_ptr<State> state_;
    void rebuildTree(int selection = -1);
    void showSelection();
    void filterTree();
    void change(int preferredSelection);
    void stepHistory(int direction);
};
