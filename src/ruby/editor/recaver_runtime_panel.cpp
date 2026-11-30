#include "recaver_runtime_panel.h"
#include "studio/recaver_viewport.h"

#include <QComboBox>
#include <QHeaderView>
#include <QLabel>
#include <QSignalBlocker>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace ruby {

RecaverRuntimePanel::RecaverRuntimePanel(QWidget* parent)
    : QWidget(parent), m_status(new QLabel(this)), m_target(new QComboBox(this)),
      m_tree(new QTreeWidget(this)), m_timer(new QTimer(this)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 8);
    m_status->setTextFormat(Qt::PlainText);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);
    m_target->setAccessibleName(tr("Runtime object to inspect"));
    m_target->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_target->setMinimumContentsLength(12);
    m_target->addItem(tr("Follow editor selection"));
    layout->addWidget(m_target);

    m_tree->setObjectName("RecaverRuntimeTree");
    m_tree->setHeaderLabels({tr("Runtime property"), tr("Value")});
    m_tree->setUniformRowHeights(true);
    m_tree->setIndentation(10);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Interactive);
    m_tree->setColumnWidth(0, 177);
    layout->addWidget(m_tree, 1);

    m_timer->setInterval(125);
    connect(m_timer, &QTimer::timeout, this, &RecaverRuntimePanel::refresh);
    connect(m_target, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
}

void RecaverRuntimePanel::setViewport(RecaverViewport* viewport) {
    if (m_viewport == viewport) {
        refresh();
        return;
    }
    if (m_viewport) disconnect(m_viewport, nullptr, this, nullptr);
    m_viewport = viewport;
    {
        const QSignalBlocker blocker(m_target);
        m_target->setCurrentIndex(0);
    }
    m_tree->clear();
    if (viewport) {
        connect(viewport, &RecaverViewport::stateChanged, this, &RecaverRuntimePanel::refresh);
        connect(viewport, &RecaverViewport::objectSelectionChanged, this, &RecaverRuntimePanel::refresh);
        connect(viewport, &QObject::destroyed, this, [this] {
            m_viewport.clear();
            refresh();
        });
    }
    refresh();
}

void RecaverRuntimePanel::showEvent(QShowEvent* event) {
    QWidget::showEvent(event);
    refresh();
}

void RecaverRuntimePanel::hideEvent(QHideEvent* event) {
    m_timer->stop();
    QWidget::hideEvent(event);
}

void RecaverRuntimePanel::refresh() {
    if (!isVisible()) return;
    const auto target = m_target->currentData().toString();
    const auto snapshot = m_viewport ? m_viewport->runtimeSnapshot(target) : RuntimeSnapshot{};
    m_status->setText(snapshot.status.isEmpty() ? tr("Open a scene to inspect ReCaver.") : snapshot.status);
    const bool polling = m_viewport && m_viewport->hasScene() && m_viewport->isVisible();
    if (polling && !m_timer->isActive()) m_timer->start();
    if (!polling) m_timer->stop();

    if (m_namedObjects != snapshot.namedObjects) {
        m_namedObjects = snapshot.namedObjects;
        const QSignalBlocker blocker(m_target);
        m_target->clear();
        m_target->addItem(tr("Follow editor selection"));
        for (const auto& name : m_namedObjects) m_target->addItem(name, name);
        if (!target.isEmpty() && !m_namedObjects.contains(target))
            m_target->addItem(tr("%1 (removed)").arg(target), target);
        m_target->setCurrentIndex(qMax(0, m_target->findData(target)));
    }
    m_target->setEnabled(m_viewport && m_viewport->hasScene());

    for (int index = 0; index < snapshot.sections.size(); ++index) {
        const auto& section = snapshot.sections[index];
        auto* group = m_tree->topLevelItem(index);
        if (!group || group->text(0) != section.name) {
            if (group) delete m_tree->takeTopLevelItem(index);
            group = new QTreeWidgetItem({section.name});
            m_tree->insertTopLevelItem(index, group);
            group->setFirstColumnSpanned(true);
            group->setExpanded(section.name == tr("Scene") || section.name == tr("Object") ||
                               section.name == tr("Body3D") || section.name == tr("Monster AI 3D"));
        }
        for (int field = 0; field < section.fields.size(); ++field) {
            const auto& pair = section.fields[field];
            auto* row = group->child(field);
            if (!row) row = new QTreeWidgetItem(group);
            row->setText(0, pair.first);
            row->setText(1, pair.second);
            row->setToolTip(0, pair.first);
            row->setToolTip(1, pair.second);
        }
        while (group->childCount() > section.fields.size())
            delete group->takeChild(group->childCount() - 1);
    }
    while (m_tree->topLevelItemCount() > snapshot.sections.size())
        delete m_tree->takeTopLevelItem(m_tree->topLevelItemCount() - 1);
}

}
