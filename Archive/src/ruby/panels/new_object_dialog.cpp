// ============================================================================
// new_object_dialog.cpp — Quick 'New Object' popup with template & snippets
// ============================================================================

#include "new_object_dialog.h"
#include "tools/scene_loader.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QCompleter>
#include <QFileDialog>
#include <QKeyEvent>
#include <QStyle>

namespace ruby::panels {

NewObjectDialog::NewObjectDialog(QWidget* parent,
                                 const av::SceneData& scene,
                                 const float spawn_pos[3],
                                 const QStringList& available_templates,
                                 const QStringList& available_models,
                                 const QString& project_root)
    : QDialog(parent)
    , m_scene(scene)
    , m_project_root(project_root)
{
    if (spawn_pos) {
        m_spawn_pos[0] = spawn_pos[0];
        m_spawn_pos[1] = spawn_pos[1];
        m_spawn_pos[2] = spawn_pos[2];
    }

    setWindowTitle(QStringLiteral("New Object"));
    setWindowFlags(Qt::Dialog | Qt::WindowCloseButtonHint);
    resize(440, 360);
    setStyleSheet(QStringLiteral(
        "QDialog { background: #16181d; color: #dce1e8; font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif; }"
        "QLabel { color: #dce1e8; font-size: 12px; }"
        "QLabel#headerLbl { font-size: 14px; font-weight: bold; color: #4d9de0; padding-bottom: 2px; }"
        "QLabel#posLbl { font-size: 11px; color: #8892b0; font-family: 'JetBrains Mono', monospace; }"
        "QLabel#sectionLbl { font-size: 11px; font-weight: bold; color: #94a3b8; text-transform: uppercase; letter-spacing: 0.5px; margin-top: 6px; }"
        "QLineEdit { background: #1e222b; border: 1px solid #333a48; border-radius: 5px; color: #f1f5f9; padding: 6px 10px; font-size: 13px; }"
        "QLineEdit:focus { border: 1px solid #3b82f6; background: #222733; }"
        "QPushButton#browseBtn { background: #252b36; border: 1px solid #384252; border-radius: 5px; color: #cbd5e1; padding: 6px 10px; font-size: 11px; }"
        "QPushButton#browseBtn:hover { background: #323b4a; border-color: #3b82f6; color: #ffffff; }"
        "QPushButton#snippetBtn { background: #1e222b; border: 1px solid #333a48; border-radius: 6px; color: #cbd5e1; padding: 7px 12px; font-size: 12px; font-weight: 500; text-align: left; }"
        "QPushButton#snippetBtn:hover { background: #282f3d; border-color: #4b5563; color: #ffffff; }"
        "QPushButton#snippetBtn[active=\"true\"] { background: #1d3557; border: 1px solid #3b82f6; color: #93c5fd; font-weight: bold; }"
        "QPushButton#actionBtn { background: #252b36; border: 1px solid #384252; border-radius: 5px; color: #cbd5e1; padding: 7px 16px; font-size: 12px; }"
        "QPushButton#actionBtn:hover { background: #323b4a; border-color: #4b586e; color: #ffffff; }"
        "QPushButton#createBtn { background: #2563eb; border: 1px solid #3b82f6; border-radius: 5px; color: #ffffff; padding: 7px 20px; font-size: 12px; font-weight: bold; }"
        "QPushButton#createBtn:hover { background: #1d4ed8; border-color: #60a5fa; }"
    ));

    auto* main_lay = new QVBoxLayout(this);
    main_lay->setContentsMargins(16, 14, 16, 14);
    main_lay->setSpacing(10);

    // Title & Coordinate Subtitle
    auto* top_row = new QHBoxLayout();
    auto* title_lbl = new QLabel(QStringLiteral("✨ New Object"), this);
    title_lbl->setObjectName(QStringLiteral("headerLbl"));
    top_row->addWidget(title_lbl);
    top_row->addStretch();

    auto* pos_lbl = new QLabel(QStringLiteral("at (%1, %2, %3)")
                               .arg(m_spawn_pos[0], 0, 'f', 1)
                               .arg(m_spawn_pos[1], 0, 'f', 1)
                               .arg(m_spawn_pos[2], 0, 'f', 1), this);
    pos_lbl->setObjectName(QStringLiteral("posLbl"));
    top_row->addWidget(pos_lbl);
    main_lay->addLayout(top_row);

    // Form inputs (Template, Model Name & Identifier)
    auto* form_lay = new QGridLayout();
    form_lay->setHorizontalSpacing(10);
    form_lay->setVerticalSpacing(8);

    auto* tmpl_lbl = new QLabel(QStringLiteral("Template:"), this);
    m_template_edit = new QLineEdit(this);
    m_template_edit->setPlaceholderText(QStringLiteral("e.g. bush, torch, coin (or empty)"));
    if (!available_templates.isEmpty()) {
        auto* comp = new QCompleter(available_templates, this);
        comp->setCaseSensitivity(Qt::CaseInsensitive);
        comp->setFilterMode(Qt::MatchContains);
        m_template_edit->setCompleter(comp);
    }
    form_lay->addWidget(tmpl_lbl, 0, 0);
    form_lay->addWidget(m_template_edit, 0, 1);

    auto* model_lbl = new QLabel(QStringLiteral("Model:"), this);
    auto* model_box = new QHBoxLayout();
    model_box->setContentsMargins(0, 0, 0, 0);
    model_box->setSpacing(6);
    m_model_edit = new QLineEdit(this);
    m_model_edit->setPlaceholderText(QStringLiteral("e.g. bat, chest, tree1 (or browse .pod)"));
    if (!available_models.isEmpty()) {
        auto* mcomp = new QCompleter(available_models, this);
        mcomp->setCaseSensitivity(Qt::CaseInsensitive);
        mcomp->setFilterMode(Qt::MatchContains);
        m_model_edit->setCompleter(mcomp);
    }
    m_btn_browse_model = new QPushButton(QStringLiteral("📁 Browse…"), this);
    m_btn_browse_model->setObjectName(QStringLiteral("browseBtn"));
    m_btn_browse_model->setToolTip(QStringLiteral("Select a .pod 3D model asset"));
    connect(m_btn_browse_model, &QPushButton::clicked, this, &NewObjectDialog::on_browse_model);

    model_box->addWidget(m_model_edit, 1);
    model_box->addWidget(m_btn_browse_model);

    form_lay->addWidget(model_lbl, 1, 0);
    form_lay->addLayout(model_box, 1, 1);

    auto* id_lbl = new QLabel(QStringLiteral("Identifier:"), this);
    m_identifier_edit = new QLineEdit(this);
    m_identifier_edit->setText(QString::fromStdString(av::scene_fresh_identifier(m_scene)));
    form_lay->addWidget(id_lbl, 2, 0);
    form_lay->addWidget(m_identifier_edit, 2, 1);

    main_lay->addLayout(form_lay);

    // Snippets Section
    auto* snip_lbl = new QLabel(QStringLiteral("Snippets:"), this);
    snip_lbl->setObjectName(QStringLiteral("sectionLbl"));
    main_lay->addWidget(snip_lbl);

    auto* snip_grid = new QGridLayout();
    snip_grid->setSpacing(8);

    m_btn_collision = new QPushButton(QStringLiteral("📦 CollisionShape"), this);
    m_btn_collision->setObjectName(QStringLiteral("snippetBtn"));
    m_btn_collision->setToolTip(QStringLiteral("Collision volume with OnCollide and OnCollisionEnd Lua script hooks"));

    m_btn_ground = new QPushButton(QStringLiteral("🟩 GroundMesh"), this);
    m_btn_ground->setObjectName(QStringLiteral("snippetBtn"));
    m_btn_ground->setToolTip(QStringLiteral("Simple grass groundmesh platform with 4 editable vertices"));

    m_btn_model = new QPushButton(QStringLiteral("👷‍♀️ Model"), this);
    m_btn_model->setObjectName(QStringLiteral("snippetBtn"));
    m_btn_model->setToolTip(QStringLiteral("3D model mesh instance (.pod) placed directly in scene"));

    m_btn_spawn = new QPushButton(QStringLiteral("🚩 SpawnPoint"), this);
    m_btn_spawn->setObjectName(QStringLiteral("snippetBtn"));
    m_btn_spawn->setToolTip(QStringLiteral("Player entry spawn point for level loading"));

    m_btn_portal = new QPushButton(QStringLiteral("🌀 Portal Gate"), this);
    m_btn_portal->setObjectName(QStringLiteral("snippetBtn"));
    m_btn_portal->setToolTip(QStringLiteral("Level transition portal gate"));

    m_btn_marker = new QPushButton(QStringLiteral("📍 Marker"), this);
    m_btn_marker->setObjectName(QStringLiteral("snippetBtn"));
    m_btn_marker->setToolTip(QStringLiteral("Empty logic object whose identifier gets set to markerX"));

    snip_grid->addWidget(m_btn_collision, 0, 0);
    snip_grid->addWidget(m_btn_ground,    0, 1);
    snip_grid->addWidget(m_btn_model,     1, 0);
    snip_grid->addWidget(m_btn_spawn,     1, 1);
    snip_grid->addWidget(m_btn_portal,    2, 0);
    snip_grid->addWidget(m_btn_marker,    2, 1);
    main_lay->addLayout(snip_grid);

    connect(m_btn_collision, &QPushButton::clicked, this, [this]() {
        on_snippet_clicked(ObjectSnippet::CollisionShape);
    });
    connect(m_btn_ground, &QPushButton::clicked, this, [this]() {
        on_snippet_clicked(ObjectSnippet::GroundMesh);
    });
    connect(m_btn_model, &QPushButton::clicked, this, [this]() {
        on_snippet_clicked(ObjectSnippet::Model);
    });
    connect(m_btn_spawn, &QPushButton::clicked, this, [this]() {
        on_snippet_clicked(ObjectSnippet::SpawnPoint);
    });
    connect(m_btn_portal, &QPushButton::clicked, this, [this]() {
        on_snippet_clicked(ObjectSnippet::PortalGate);
    });
    connect(m_btn_marker, &QPushButton::clicked, this, [this]() {
        on_snippet_clicked(ObjectSnippet::Marker);
    });

    // Reset snippet selection if user manually edits template
    connect(m_template_edit, &QLineEdit::textEdited, this, [this](const QString& text) {
        if (!text.isEmpty() && m_active_snippet != ObjectSnippet::None && m_active_snippet != ObjectSnippet::Model) {
            update_snippet_ui(ObjectSnippet::None);
        }
    });

    // If user types a model name, automatically switch to Model snippet mode
    connect(m_model_edit, &QLineEdit::textEdited, this, [this](const QString& text) {
        if (!text.isEmpty()) {
            if (m_active_snippet != ObjectSnippet::Model) {
                update_snippet_ui(ObjectSnippet::Model);
            }
            if (m_template_edit->text().isEmpty()) {
                m_template_edit->setText(QStringLiteral("SceneObject"));
            }
            m_identifier_edit->setText(fresh_identifier_for(ObjectSnippet::Model));
        }
    });

    // Enter in any line edit accepts
    connect(m_template_edit, &QLineEdit::returnPressed, this, &NewObjectDialog::on_create_clicked);
    connect(m_model_edit, &QLineEdit::returnPressed, this, &NewObjectDialog::on_create_clicked);
    connect(m_identifier_edit, &QLineEdit::returnPressed, this, &NewObjectDialog::on_create_clicked);

    main_lay->addSpacing(4);

    // Bottom action buttons
    auto* btn_row = new QHBoxLayout();
    btn_row->addStretch();

    auto* cancel_btn = new QPushButton(QStringLiteral("Cancel"), this);
    cancel_btn->setObjectName(QStringLiteral("actionBtn"));
    connect(cancel_btn, &QPushButton::clicked, this, &QDialog::reject);
    btn_row->addWidget(cancel_btn);

    m_create_btn = new QPushButton(QStringLiteral("Create"), this);
    m_create_btn->setObjectName(QStringLiteral("createBtn"));
    m_create_btn->setDefault(true);
    connect(m_create_btn, &QPushButton::clicked, this, &NewObjectDialog::on_create_clicked);
    btn_row->addWidget(m_create_btn);

    main_lay->addLayout(btn_row);

    // Pre-focus and select template text so user can start typing right away
    m_template_edit->selectAll();
    m_template_edit->setFocus();
}

void NewObjectDialog::on_browse_model() {
    const QString start_dir = m_project_root.isEmpty() ? QString() : m_project_root;
    const QString file = QFileDialog::getOpenFileName(
        this,
        QStringLiteral("Select 3D Model Asset"),
        start_dir,
        QStringLiteral("Swordigo Models (*.pod *.POD);;All Files (*.*)")
    );
    if (!file.isEmpty()) {
        QFileInfo fi(file);
        m_model_edit->setText(fi.completeBaseName());
        update_snippet_ui(ObjectSnippet::Model);
        if (m_template_edit->text().isEmpty()) {
            m_template_edit->setText(QStringLiteral("SceneObject"));
        }
        m_identifier_edit->setText(fresh_identifier_for(ObjectSnippet::Model));
        m_model_edit->setFocus();
    }
}

QString NewObjectDialog::fresh_identifier_for(ObjectSnippet snippet) const {
    QString prefix = QStringLiteral("obj");
    switch (snippet) {
        case ObjectSnippet::CollisionShape: prefix = QStringLiteral("collision"); break;
        case ObjectSnippet::GroundMesh:     prefix = QStringLiteral("ground"); break;
        case ObjectSnippet::Model: {
            QString m = m_model_edit ? m_model_edit->text().trimmed() : QString();
            if (!m.isEmpty()) {
                prefix = m.toLower();
            } else {
                prefix = QStringLiteral("model");
            }
            break;
        }
        case ObjectSnippet::SpawnPoint:     prefix = QStringLiteral("spawn"); break;
        case ObjectSnippet::PortalGate:     prefix = QStringLiteral("portal"); break;
        case ObjectSnippet::Marker:         prefix = QStringLiteral("marker"); break;
        case ObjectSnippet::None:           prefix = QStringLiteral("obj"); break;
    }

    int max_num = 0;
    for (const auto& obj : m_scene.objects) {
        QString name = QString::fromStdString(obj.name);
        if (name.startsWith(prefix, Qt::CaseInsensitive)) {
            QString num_str = name.mid(prefix.length());
            bool ok = false;
            int num = num_str.toInt(&ok);
            if (ok && num > max_num) max_num = num;
        }
    }
    return QStringLiteral("%1%2").arg(prefix).arg(max_num + 1);
}

void NewObjectDialog::update_snippet_ui(ObjectSnippet snippet) {
    m_active_snippet = snippet;
    m_btn_collision->setProperty("active", snippet == ObjectSnippet::CollisionShape);
    m_btn_ground->setProperty("active", snippet == ObjectSnippet::GroundMesh);
    m_btn_model->setProperty("active", snippet == ObjectSnippet::Model);
    m_btn_spawn->setProperty("active", snippet == ObjectSnippet::SpawnPoint);
    m_btn_portal->setProperty("active", snippet == ObjectSnippet::PortalGate);
    m_btn_marker->setProperty("active", snippet == ObjectSnippet::Marker);

    m_btn_collision->style()->unpolish(m_btn_collision); m_btn_collision->style()->polish(m_btn_collision);
    m_btn_ground->style()->unpolish(m_btn_ground);       m_btn_ground->style()->polish(m_btn_ground);
    m_btn_model->style()->unpolish(m_btn_model);         m_btn_model->style()->polish(m_btn_model);
    m_btn_spawn->style()->unpolish(m_btn_spawn);         m_btn_spawn->style()->polish(m_btn_spawn);
    m_btn_portal->style()->unpolish(m_btn_portal);       m_btn_portal->style()->polish(m_btn_portal);
    m_btn_marker->style()->unpolish(m_btn_marker);       m_btn_marker->style()->polish(m_btn_marker);
}

void NewObjectDialog::on_snippet_clicked(ObjectSnippet snippet) {
    if (m_active_snippet == snippet) {
        // Deselect if clicked again
        update_snippet_ui(ObjectSnippet::None);
        m_identifier_edit->setText(QString::fromStdString(av::scene_fresh_identifier(m_scene)));
        return;
    }

    update_snippet_ui(snippet);
    m_identifier_edit->setText(fresh_identifier_for(snippet));

    switch (snippet) {
        case ObjectSnippet::CollisionShape:
            m_template_edit->clear();
            break;
        case ObjectSnippet::GroundMesh:
            m_template_edit->setText(QStringLiteral("SceneObject"));
            break;
        case ObjectSnippet::Model:
            if (m_template_edit->text().isEmpty()) {
                m_template_edit->setText(QStringLiteral("SceneObject"));
            }
            m_model_edit->setFocus();
            m_model_edit->selectAll();
            return;
        case ObjectSnippet::SpawnPoint:
            m_template_edit->setText(QStringLiteral("SpawnPoint"));
            break;
        case ObjectSnippet::PortalGate:
            m_template_edit->setText(QStringLiteral("Portal"));
            break;
        case ObjectSnippet::Marker:
            m_template_edit->clear();
            break;
        default:
            break;
    }
    // Give user time to edit identifier or template; do not close!
    m_identifier_edit->setFocus();
    m_identifier_edit->selectAll();
}

void NewObjectDialog::on_create_clicked() {
    m_result.accepted = true;
    m_result.snippet = m_active_snippet;
    m_result.template_name = m_template_edit->text().trimmed();
    m_result.model_name = m_model_edit->text().trimmed();
    if (!m_result.model_name.isEmpty() && m_result.snippet == ObjectSnippet::None) {
        m_result.snippet = ObjectSnippet::Model;
    }
    m_result.identifier = m_identifier_edit->text().trimmed();
    if (m_result.identifier.isEmpty()) {
        m_result.identifier = fresh_identifier_for(m_active_snippet);
    }
    m_result.spawn_pos[0] = m_spawn_pos[0];
    m_result.spawn_pos[1] = m_spawn_pos[1];
    m_result.spawn_pos[2] = m_spawn_pos[2];
    accept();
}

NewObjectResult NewObjectDialog::result() const {
    return m_result;
}

} // namespace ruby::panels
