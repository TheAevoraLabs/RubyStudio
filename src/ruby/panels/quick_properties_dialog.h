#pragma once
// ============================================================================
// quick_properties_dialog.h — Floating In-Place Property & Component Editor
// ============================================================================

#include <QDialog>
#include "tools/scene_loader.h"

namespace ruby::viewport {
class Viewport3DWidget;
}

namespace ruby::panels {
class InspectorPanel;

class QuickPropertiesDialog : public QDialog {
    Q_OBJECT
public:
    explicit QuickPropertiesDialog(QWidget* parent,
                                   ruby::viewport::Viewport3DWidget* viewport,
                                   int object_index,
                                   int focus_component = -1);
    ~QuickPropertiesDialog() override = default;

private:
    ruby::viewport::Viewport3DWidget* m_viewport = nullptr;
    InspectorPanel* m_inspector = nullptr;
    int m_object_index = -1;
};

} // namespace ruby::panels
