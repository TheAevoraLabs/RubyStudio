// ============================================================================
// gamedata_editor_widget.cpp — Visual GUI Editor for Swordigo gamedata.gdata
// ============================================================================

#include "gamedata_editor_widget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QFile>
#include <QFileInfo>
#include <QInputDialog>
#include <algorithm>

static QString item_type_to_string(int type) {
    switch (type) {
        case gamedata::Item::CONSUMABLE: return "🧪 Consumable";
        case gamedata::Item::WEAPON:     return "🗡️ Weapon";
        case gamedata::Item::ARMOR:      return "🛡️ Armor";
        case gamedata::Item::TRINKET:    return "💍 Trinket";
        case gamedata::Item::QUEST:      return "📜 Quest";
        default:                         return "📦 Item";
    }
}

static QString guide_type_to_string(int type) {
    switch (type) {
        case gamedata::GuideTarget::QUESTGET: return "📜 QuestGet";
        case gamedata::GuideTarget::QUEST:    return "🎯 Quest";
        case gamedata::GuideTarget::SPELL:    return "⚡ Spell";
        case gamedata::GuideTarget::KEY:      return "🔑 Key";
        default:                              return "❓ Unknown";
    }
}

GameDataEditorWidget::GameDataEditorWidget(QWidget* parent)
    : QWidget(parent)
{
    setup_ui();
}

void GameDataEditorWidget::setup_ui() {
    auto* main_layout = new QVBoxLayout(this);
    main_layout->setContentsMargins(10, 10, 10, 10);
    main_layout->setSpacing(8);

    // ── Header Control Bar ──
    auto* header = new QWidget(this);
    header->setObjectName("gdataHeader");
    header->setStyleSheet(
        "#gdataHeader { background-color: #1a1e29; border: 1px solid #2a3346; border-radius: 6px; padding: 4px; }"
    );
    auto* header_layout = new QHBoxLayout(header);
    header_layout->setContentsMargins(12, 6, 12, 6);
    header_layout->setSpacing(10);

    m_title_label = new QLabel("⚔️ <b>Game Data Registry</b>", header);
    m_title_label->setStyleSheet("font-size: 14px; color: #ffffff;");
    header_layout->addWidget(m_title_label);

    m_stats_chip = new QLabel("Loading...", header);
    m_stats_chip->setStyleSheet("color: #94a3b8; font-size: 12px; background: #222938; padding: 3px 8px; border-radius: 4px; border: 1px solid #334155;");
    header_layout->addWidget(m_stats_chip);

    header_layout->addStretch();

    m_search_box = new QLineEdit(header);
    m_search_box->setPlaceholderText("🔍 Filter in current tab...");
    m_search_box->setClearButtonEnabled(true);
    m_search_box->setFixedWidth(240);
    m_search_box->setStyleSheet("QLineEdit { background: #131720; border: 1px solid #334155; border-radius: 4px; color: #f1f5f9; padding: 4px 8px; } QLineEdit:focus { border-color: #3b82f6; }");
    connect(m_search_box, &QLineEdit::textChanged, this, &GameDataEditorWidget::on_search_changed);
    header_layout->addWidget(m_search_box);

    m_add_btn = new QPushButton("➕ Add New", header);
    m_add_btn->setStyleSheet("QPushButton { background: #2563eb; color: white; border: none; padding: 5px 12px; border-radius: 4px; font-weight: bold; } QPushButton:hover { background: #1d4ed8; }");
    connect(m_add_btn, &QPushButton::clicked, this, &GameDataEditorWidget::on_add_new);
    header_layout->addWidget(m_add_btn);

    m_dup_btn = new QPushButton("📋 Duplicate", header);
    m_dup_btn->setStyleSheet("QPushButton { background: #334155; color: white; border: none; padding: 5px 10px; border-radius: 4px; } QPushButton:hover { background: #475569; }");
    connect(m_dup_btn, &QPushButton::clicked, this, &GameDataEditorWidget::on_duplicate);
    header_layout->addWidget(m_dup_btn);

    m_del_btn = new QPushButton("🗑️ Delete", header);
    m_del_btn->setStyleSheet("QPushButton { background: #dc2626; color: white; border: none; padding: 5px 10px; border-radius: 4px; } QPushButton:hover { background: #b91c1c; }");
    connect(m_del_btn, &QPushButton::clicked, this, &GameDataEditorWidget::on_delete_current);
    header_layout->addWidget(m_del_btn);

    m_save_btn = new QPushButton("💾 Save", header);
    m_save_btn->setStyleSheet("QPushButton { background: #10b981; color: white; border: none; padding: 5px 14px; border-radius: 4px; font-weight: bold; } QPushButton:hover { background: #059669; }");
    connect(m_save_btn, &QPushButton::clicked, this, [this]() {
        emit saveRequested();
    });
    header_layout->addWidget(m_save_btn);

    main_layout->addWidget(header);

    // ── Tab Widget ──
    m_tab_widget = new QTabWidget(this);
    m_tab_widget->setStyleSheet(
        "QTabWidget::pane { border: 1px solid #2a3346; background: #141721; border-radius: 6px; }"
        "QTabBar::tab { background: #1b202c; color: #94a3b8; padding: 8px 18px; border-top-left-radius: 4px; border-top-right-radius: 4px; margin-right: 2px; font-weight: 500; }"
        "QTabBar::tab:selected { background: #2563eb; color: #ffffff; font-weight: bold; }"
        "QTabBar::tab:hover:!selected { background: #283144; color: #e2e8f0; }"
    );
    connect(m_tab_widget, &QTabWidget::currentChanged, this, &GameDataEditorWidget::on_tab_changed);

    // ── 1. Items Tab ──
    {
        auto* splitter = new QSplitter(Qt::Horizontal, m_tab_widget);
        m_item_tree = new QTreeWidget(splitter);
        m_item_tree->setHeaderLabels({"Title", "Type", "ID", "Level", "Damage"});
        m_item_tree->setRootIsDecorated(false);
        m_item_tree->setAlternatingRowColors(true);
        m_item_tree->setStyleSheet("QTreeWidget { background: #161a24; alternate-background-color: #1a1f2b; color: #e2e8f0; border: none; } QHeaderView::section { background: #1e2535; color: #cbd5e1; padding: 4px; border: none; }");
        m_item_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        m_item_tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        m_item_tree->header()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
        m_item_tree->header()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
        m_item_tree->header()->setSectionResizeMode(4, QHeaderView::ResizeToContents);
        connect(m_item_tree, &QTreeWidget::itemSelectionChanged, this, &GameDataEditorWidget::on_item_selected);

        auto* scroll = new QScrollArea(splitter);
        scroll->setWidgetResizable(true);
        scroll->setStyleSheet("QScrollArea { background: #141721; border: none; }");
        m_item_card = new QWidget(scroll);
        auto* card_layout = new QVBoxLayout(m_item_card);
        card_layout->setContentsMargins(16, 16, 16, 16);
        card_layout->setSpacing(12);

        // Header card
        auto* banner = new QWidget(m_item_card);
        banner->setStyleSheet("background: #1e2535; border: 1px solid #334155; border-radius: 6px; padding: 8px;");
        auto* banner_layout = new QHBoxLayout(banner);
        m_item_banner_title = new QLabel("Select an Item", banner);
        m_item_banner_title->setStyleSheet("font-size: 16px; font-weight: bold; color: #f8fafc;");
        banner_layout->addWidget(m_item_banner_title);
        banner_layout->addStretch();
        m_item_banner_badge = new QLabel("", banner);
        m_item_banner_badge->setStyleSheet("background: #3b82f6; color: white; padding: 3px 8px; border-radius: 4px; font-weight: bold;");
        banner_layout->addWidget(m_item_banner_badge);
        card_layout->addWidget(banner);

        // Form
        auto* form_grp = new QGroupBox("Item Properties", m_item_card);
        form_grp->setStyleSheet("QGroupBox { font-weight: bold; color: #cbd5e1; border: 1px solid #2a3346; border-radius: 6px; margin-top: 10px; padding-top: 14px; }");
        auto* form = new QFormLayout(form_grp);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setSpacing(10);

        m_item_name = new QLineEdit(form_grp);
        m_item_title = new QLineEdit(form_grp);
        m_item_type = new QComboBox(form_grp);
        m_item_type->addItem("🧪 Consumable", gamedata::Item::CONSUMABLE);
        m_item_type->addItem("🗡️ Weapon", gamedata::Item::WEAPON);
        m_item_type->addItem("🛡️ Armor", gamedata::Item::ARMOR);
        m_item_type->addItem("💍 Trinket", gamedata::Item::TRINKET);
        m_item_type->addItem("📜 Quest Item", gamedata::Item::QUEST);

        m_item_level = new QSpinBox(form_grp);
        m_item_level->setRange(1, 999);
        m_item_unique = new QCheckBox("Unique (Only 1 in Inventory)", form_grp);

        m_item_min_dmg = new QSpinBox(form_grp);
        m_item_min_dmg->setRange(0, 99999);
        m_item_max_dmg = new QSpinBox(form_grp);
        m_item_max_dmg->setRange(0, 99999);

        m_item_short_desc = new QLineEdit(form_grp);
        m_item_desc = new QTextEdit(form_grp);
        m_item_desc->setMaximumHeight(80);

        form->addRow("Identifier (ID):", m_item_name);
        form->addRow("Display Title:", m_item_title);
        form->addRow("Item Type:", m_item_type);
        form->addRow("Required Level:", m_item_level);
        form->addRow("Legendary / Unique:", m_item_unique);
        form->addRow("Min Damage:", m_item_min_dmg);
        form->addRow("Max Damage:", m_item_max_dmg);
        form->addRow("Short Description:", m_item_short_desc);
        form->addRow("Lore / Full Text:", m_item_desc);

        card_layout->addWidget(form_grp);
        card_layout->addStretch();
        scroll->setWidget(m_item_card);

        splitter->addWidget(m_item_tree);
        splitter->addWidget(scroll);
        splitter->setStretchFactor(0, 4);
        splitter->setStretchFactor(1, 6);
        m_tab_widget->addTab(splitter, "⚔️ Items");

        connect(m_item_name, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_title, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_type, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_level, QOverload<int>::of(&QSpinBox::valueChanged), this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_unique, &QCheckBox::toggled, this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_min_dmg, QOverload<int>::of(&QSpinBox::valueChanged), this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_max_dmg, QOverload<int>::of(&QSpinBox::valueChanged), this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_short_desc, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_item_changes);
        connect(m_item_desc, &QTextEdit::textChanged, this, &GameDataEditorWidget::apply_item_changes);
    }

    // ── 2. Skills Tab ──
    {
        auto* splitter = new QSplitter(Qt::Horizontal, m_tab_widget);
        m_skill_tree = new QTreeWidget(splitter);
        m_skill_tree->setHeaderLabels({"Title", "ID", "Mana Cost", "Damage Range"});
        m_skill_tree->setRootIsDecorated(false);
        m_skill_tree->setAlternatingRowColors(true);
        m_skill_tree->setStyleSheet("QTreeWidget { background: #161a24; alternate-background-color: #1a1f2b; color: #e2e8f0; border: none; } QHeaderView::section { background: #1e2535; color: #cbd5e1; padding: 4px; border: none; }");
        m_skill_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        connect(m_skill_tree, &QTreeWidget::itemSelectionChanged, this, &GameDataEditorWidget::on_skill_selected);

        auto* scroll = new QScrollArea(splitter);
        scroll->setWidgetResizable(true);
        scroll->setStyleSheet("QScrollArea { background: #141721; border: none; }");
        m_skill_card = new QWidget(scroll);
        auto* card_layout = new QVBoxLayout(m_skill_card);
        card_layout->setContentsMargins(16, 16, 16, 16);
        card_layout->setSpacing(12);

        auto* banner = new QWidget(m_skill_card);
        banner->setStyleSheet("background: #1e2535; border: 1px solid #334155; border-radius: 6px; padding: 8px;");
        auto* banner_layout = new QHBoxLayout(banner);
        m_skill_banner_title = new QLabel("Select a Skill", banner);
        m_skill_banner_title->setStyleSheet("font-size: 16px; font-weight: bold; color: #f8fafc;");
        banner_layout->addWidget(m_skill_banner_title);
        banner_layout->addStretch();
        m_skill_banner_badge = new QLabel("", banner);
        m_skill_banner_badge->setStyleSheet("background: #8b5cf6; color: white; padding: 3px 8px; border-radius: 4px; font-weight: bold;");
        banner_layout->addWidget(m_skill_banner_badge);
        card_layout->addWidget(banner);

        auto* form_grp = new QGroupBox("Spell & Skill Properties", m_skill_card);
        form_grp->setStyleSheet("QGroupBox { font-weight: bold; color: #cbd5e1; border: 1px solid #2a3346; border-radius: 6px; margin-top: 10px; padding-top: 14px; }");
        auto* form = new QFormLayout(form_grp);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setSpacing(10);

        m_skill_name = new QLineEdit(form_grp);
        m_skill_title = new QLineEdit(form_grp);
        m_skill_mana = new QSpinBox(form_grp);
        m_skill_mana->setRange(0, 9999);
        m_skill_min_dmg = new QSpinBox(form_grp);
        m_skill_min_dmg->setRange(0, 99999);
        m_skill_max_dmg = new QSpinBox(form_grp);
        m_skill_max_dmg->setRange(0, 99999);
        m_skill_desc = new QTextEdit(form_grp);
        m_skill_desc->setMaximumHeight(80);

        form->addRow("Identifier (ID):", m_skill_name);
        form->addRow("Display Title:", m_skill_title);
        form->addRow("Mana Cost (MP):", m_skill_mana);
        form->addRow("Min Damage:", m_skill_min_dmg);
        form->addRow("Max Damage:", m_skill_max_dmg);
        form->addRow("Description:", m_skill_desc);

        card_layout->addWidget(form_grp);
        card_layout->addStretch();
        scroll->setWidget(m_skill_card);

        splitter->addWidget(m_skill_tree);
        splitter->addWidget(scroll);
        splitter->setStretchFactor(0, 4);
        splitter->setStretchFactor(1, 6);
        m_tab_widget->addTab(splitter, "⚡ Skills");

        connect(m_skill_name, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_skill_changes);
        connect(m_skill_title, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_skill_changes);
        connect(m_skill_mana, QOverload<int>::of(&QSpinBox::valueChanged), this, &GameDataEditorWidget::apply_skill_changes);
        connect(m_skill_min_dmg, QOverload<int>::of(&QSpinBox::valueChanged), this, &GameDataEditorWidget::apply_skill_changes);
        connect(m_skill_max_dmg, QOverload<int>::of(&QSpinBox::valueChanged), this, &GameDataEditorWidget::apply_skill_changes);
        connect(m_skill_desc, &QTextEdit::textChanged, this, &GameDataEditorWidget::apply_skill_changes);
    }

    // ── 3. Quests Tab ──
    {
        auto* splitter = new QSplitter(Qt::Horizontal, m_tab_widget);
        m_quest_tree = new QTreeWidget(splitter);
        m_quest_tree->setHeaderLabels({"Title", "ID", "Follow-up Quest", "Map Location"});
        m_quest_tree->setRootIsDecorated(false);
        m_quest_tree->setAlternatingRowColors(true);
        m_quest_tree->setStyleSheet("QTreeWidget { background: #161a24; alternate-background-color: #1a1f2b; color: #e2e8f0; border: none; } QHeaderView::section { background: #1e2535; color: #cbd5e1; padding: 4px; border: none; }");
        m_quest_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        connect(m_quest_tree, &QTreeWidget::itemSelectionChanged, this, &GameDataEditorWidget::on_quest_selected);

        auto* scroll = new QScrollArea(splitter);
        scroll->setWidgetResizable(true);
        scroll->setStyleSheet("QScrollArea { background: #141721; border: none; }");
        m_quest_card = new QWidget(scroll);
        auto* card_layout = new QVBoxLayout(m_quest_card);
        card_layout->setContentsMargins(16, 16, 16, 16);
        card_layout->setSpacing(12);

        auto* banner = new QWidget(m_quest_card);
        banner->setStyleSheet("background: #1e2535; border: 1px solid #334155; border-radius: 6px; padding: 8px;");
        auto* banner_layout = new QHBoxLayout(banner);
        m_quest_banner_title = new QLabel("Select a Quest", banner);
        m_quest_banner_title->setStyleSheet("font-size: 16px; font-weight: bold; color: #f8fafc;");
        banner_layout->addWidget(m_quest_banner_title);
        banner_layout->addStretch();
        m_quest_banner_badge = new QLabel("", banner);
        m_quest_banner_badge->setStyleSheet("background: #ec4899; color: white; padding: 3px 8px; border-radius: 4px; font-weight: bold;");
        banner_layout->addWidget(m_quest_banner_badge);
        card_layout->addWidget(banner);

        auto* form_grp = new QGroupBox("Quest Details", m_quest_card);
        form_grp->setStyleSheet("QGroupBox { font-weight: bold; color: #cbd5e1; border: 1px solid #2a3346; border-radius: 6px; margin-top: 10px; padding-top: 14px; }");
        auto* form = new QFormLayout(form_grp);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setSpacing(10);

        m_quest_name = new QLineEdit(form_grp);
        m_quest_title = new QLineEdit(form_grp);
        m_quest_followup = new QLineEdit(form_grp);
        m_quest_location = new QLineEdit(form_grp);

        form->addRow("Quest Identifier (ID):", m_quest_name);
        form->addRow("Quest Title:", m_quest_title);
        form->addRow("Follow-up Quest ID:", m_quest_followup);
        form->addRow("Map Location (Scene):", m_quest_location);

        card_layout->addWidget(form_grp);
        card_layout->addStretch();
        scroll->setWidget(m_quest_card);

        splitter->addWidget(m_quest_tree);
        splitter->addWidget(scroll);
        splitter->setStretchFactor(0, 4);
        splitter->setStretchFactor(1, 6);
        m_tab_widget->addTab(splitter, "📜 Quests");

        connect(m_quest_name, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_quest_changes);
        connect(m_quest_title, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_quest_changes);
        connect(m_quest_followup, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_quest_changes);
        connect(m_quest_location, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_quest_changes);
    }

    // ── 4. Entity Classes Tab ──
    {
        auto* splitter = new QSplitter(Qt::Horizontal, m_tab_widget);
        m_entity_tree = new QTreeWidget(splitter);
        m_entity_tree->setHeaderLabels({"Title", "ID", "Flags", "Resistances"});
        m_entity_tree->setRootIsDecorated(false);
        m_entity_tree->setAlternatingRowColors(true);
        m_entity_tree->setStyleSheet("QTreeWidget { background: #161a24; alternate-background-color: #1a1f2b; color: #e2e8f0; border: none; } QHeaderView::section { background: #1e2535; color: #cbd5e1; padding: 4px; border: none; }");
        m_entity_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        connect(m_entity_tree, &QTreeWidget::itemSelectionChanged, this, &GameDataEditorWidget::on_entity_selected);

        auto* scroll = new QScrollArea(splitter);
        scroll->setWidgetResizable(true);
        scroll->setStyleSheet("QScrollArea { background: #141721; border: none; }");
        m_entity_card = new QWidget(scroll);
        auto* card_layout = new QVBoxLayout(m_entity_card);
        card_layout->setContentsMargins(16, 16, 16, 16);
        card_layout->setSpacing(12);

        auto* banner = new QWidget(m_entity_card);
        banner->setStyleSheet("background: #1e2535; border: 1px solid #334155; border-radius: 6px; padding: 8px;");
        auto* banner_layout = new QHBoxLayout(banner);
        m_entity_banner_title = new QLabel("Select an Entity Class", banner);
        m_entity_banner_title->setStyleSheet("font-size: 16px; font-weight: bold; color: #f8fafc;");
        banner_layout->addWidget(m_entity_banner_title);
        banner_layout->addStretch();
        m_entity_banner_badge = new QLabel("", banner);
        m_entity_banner_badge->setStyleSheet("background: #ef4444; color: white; padding: 3px 8px; border-radius: 4px; font-weight: bold;");
        banner_layout->addWidget(m_entity_banner_badge);
        card_layout->addWidget(banner);

        auto* form_grp = new QGroupBox("Entity Class Attributes", m_entity_card);
        form_grp->setStyleSheet("QGroupBox { font-weight: bold; color: #cbd5e1; border: 1px solid #2a3346; border-radius: 6px; margin-top: 10px; padding-top: 14px; }");
        auto* form = new QFormLayout(form_grp);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setSpacing(10);

        m_entity_name = new QLineEdit(form_grp);
        m_entity_title = new QLineEdit(form_grp);
        m_entity_level_hidden = new QCheckBox("Level & Health Hidden (No overhead bars)", form_grp);
        m_entity_freezable = new QCheckBox("Freezable (Can be frozen by Frost magic)", form_grp);
        m_entity_stunnable = new QCheckBox("Stunnable (Can be stunned / knocked back)", form_grp);
        m_entity_grabbable = new QCheckBox("Grabbable (Hero can grab / throw entity)", form_grp);

        // Magic resistance
        auto* magic_w = new QWidget(form_grp);
        auto* magic_l = new QHBoxLayout(magic_w);
        magic_l->setContentsMargins(0, 0, 0, 0);
        m_entity_magic_slider = new QSlider(Qt::Horizontal, magic_w);
        m_entity_magic_slider->setRange(0, 100);
        m_entity_magic_spin = new QDoubleSpinBox(magic_w);
        m_entity_magic_spin->setRange(0.0, 5.0);
        m_entity_magic_spin->setSingleStep(0.05);
        magic_l->addWidget(m_entity_magic_slider);
        magic_l->addWidget(m_entity_magic_spin);

        // Physical resistance
        auto* phys_w = new QWidget(form_grp);
        auto* phys_l = new QHBoxLayout(phys_w);
        phys_l->setContentsMargins(0, 0, 0, 0);
        m_entity_phys_slider = new QSlider(Qt::Horizontal, phys_w);
        m_entity_phys_slider->setRange(0, 100);
        m_entity_phys_spin = new QDoubleSpinBox(phys_w);
        m_entity_phys_spin->setRange(0.0, 5.0);
        m_entity_phys_spin->setSingleStep(0.05);
        phys_l->addWidget(m_entity_phys_slider);
        phys_l->addWidget(m_entity_phys_spin);

        connect(m_entity_magic_slider, &QSlider::valueChanged, this, [this](int v) {
            if (!m_updating_ui) {
                m_entity_magic_spin->setValue(v / 100.0);
                apply_entity_changes();
            }
        });
        connect(m_entity_magic_spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) {
            if (!m_updating_ui) {
                m_entity_magic_slider->setValue((int)(v * 100.0));
                apply_entity_changes();
            }
        });

        connect(m_entity_phys_slider, &QSlider::valueChanged, this, [this](int v) {
            if (!m_updating_ui) {
                m_entity_phys_spin->setValue(v / 100.0);
                apply_entity_changes();
            }
        });
        connect(m_entity_phys_spin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double v) {
            if (!m_updating_ui) {
                m_entity_phys_slider->setValue((int)(v * 100.0));
                apply_entity_changes();
            }
        });

        form->addRow("Identifier (ID):", m_entity_name);
        form->addRow("Display Title:", m_entity_title);
        form->addRow("Level Hidden:", m_entity_level_hidden);
        form->addRow("Freezable:", m_entity_freezable);
        form->addRow("Stunnable:", m_entity_stunnable);
        form->addRow("Grabbable:", m_entity_grabbable);
        form->addRow("Magic Resistance:", magic_w);
        form->addRow("Physical Resistance:", phys_w);

        card_layout->addWidget(form_grp);
        card_layout->addStretch();
        scroll->setWidget(m_entity_card);

        splitter->addWidget(m_entity_tree);
        splitter->addWidget(scroll);
        splitter->setStretchFactor(0, 4);
        splitter->setStretchFactor(1, 6);
        m_tab_widget->addTab(splitter, "👹 Entity Classes");

        connect(m_entity_name, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_entity_changes);
        connect(m_entity_title, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_entity_changes);
        connect(m_entity_level_hidden, &QCheckBox::toggled, this, &GameDataEditorWidget::apply_entity_changes);
        connect(m_entity_freezable, &QCheckBox::toggled, this, &GameDataEditorWidget::apply_entity_changes);
        connect(m_entity_stunnable, &QCheckBox::toggled, this, &GameDataEditorWidget::apply_entity_changes);
        connect(m_entity_grabbable, &QCheckBox::toggled, this, &GameDataEditorWidget::apply_entity_changes);
    }

    // ── 5. Guide Targets Tab ──
    {
        auto* splitter = new QSplitter(Qt::Horizontal, m_tab_widget);
        m_guide_tree = new QTreeWidget(splitter);
        m_guide_tree->setHeaderLabels({"Name", "Type", "Level", "Object ID"});
        m_guide_tree->setRootIsDecorated(false);
        m_guide_tree->setAlternatingRowColors(true);
        m_guide_tree->setStyleSheet("QTreeWidget { background: #161a24; alternate-background-color: #1a1f2b; color: #e2e8f0; border: none; } QHeaderView::section { background: #1e2535; color: #cbd5e1; padding: 4px; border: none; }");
        m_guide_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        connect(m_guide_tree, &QTreeWidget::itemSelectionChanged, this, &GameDataEditorWidget::on_guide_selected);

        auto* scroll = new QScrollArea(splitter);
        scroll->setWidgetResizable(true);
        scroll->setStyleSheet("QScrollArea { background: #141721; border: none; }");
        m_guide_card = new QWidget(scroll);
        auto* card_layout = new QVBoxLayout(m_guide_card);
        card_layout->setContentsMargins(16, 16, 16, 16);
        card_layout->setSpacing(12);

        auto* banner = new QWidget(m_guide_card);
        banner->setStyleSheet("background: #1e2535; border: 1px solid #334155; border-radius: 6px; padding: 8px;");
        auto* banner_layout = new QHBoxLayout(banner);
        m_guide_banner_title = new QLabel("Select a Guide Target", banner);
        m_guide_banner_title->setStyleSheet("font-size: 16px; font-weight: bold; color: #f8fafc;");
        banner_layout->addWidget(m_guide_banner_title);
        banner_layout->addStretch();
        m_guide_banner_badge = new QLabel("", banner);
        m_guide_banner_badge->setStyleSheet("background: #0ea5e9; color: white; padding: 3px 8px; border-radius: 4px; font-weight: bold;");
        banner_layout->addWidget(m_guide_banner_badge);
        card_layout->addWidget(banner);

        auto* form_grp = new QGroupBox("Guide Compass Target", m_guide_card);
        form_grp->setStyleSheet("QGroupBox { font-weight: bold; color: #cbd5e1; border: 1px solid #2a3346; border-radius: 6px; margin-top: 10px; padding-top: 14px; }");
        auto* form = new QFormLayout(form_grp);
        form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
        form->setSpacing(10);

        m_guide_type = new QComboBox(form_grp);
        m_guide_type->addItem("❓ Unknown", gamedata::GuideTarget::UNKNOWN);
        m_guide_type->addItem("📜 QuestGet", gamedata::GuideTarget::QUESTGET);
        m_guide_type->addItem("🎯 Quest", gamedata::GuideTarget::QUEST);
        m_guide_type->addItem("⚡ Spell", gamedata::GuideTarget::SPELL);
        m_guide_type->addItem("🔑 Key", gamedata::GuideTarget::KEY);

        m_guide_name = new QLineEdit(form_grp);
        m_guide_level = new QLineEdit(form_grp);
        m_guide_object = new QLineEdit(form_grp);
        m_guide_carry = new QLineEdit(form_grp);
        m_guide_show_after_load = new QCheckBox("Show Only After Scene Load", form_grp);

        form->addRow("Guide Type:", m_guide_type);
        form->addRow("Target Name (ID):", m_guide_name);
        form->addRow("Target Level:", m_guide_level);
        form->addRow("Objective Object ID:", m_guide_object);
        form->addRow("Carry Object ID:", m_guide_carry);
        form->addRow("Visibility:", m_guide_show_after_load);

        card_layout->addWidget(form_grp);

        // Portal Hints Box
        auto* ph_grp = new QGroupBox("Portal Navigation Hints", m_guide_card);
        ph_grp->setStyleSheet("QGroupBox { font-weight: bold; color: #cbd5e1; border: 1px solid #2a3346; border-radius: 6px; margin-top: 10px; padding-top: 14px; }");
        auto* ph_layout = new QVBoxLayout(ph_grp);

        m_guide_portal_table = new QTableWidget(0, 2, ph_grp);
        m_guide_portal_table->setHorizontalHeaderLabels({"Level Name", "Object Identifier"});
        m_guide_portal_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        m_guide_portal_table->setStyleSheet("background: #161a24; color: #f1f5f9; border: 1px solid #334155;");
        m_guide_portal_table->setMaximumHeight(130);
        connect(m_guide_portal_table, &QTableWidget::cellChanged, this, [this](int, int) {
            apply_guide_changes();
        });
        ph_layout->addWidget(m_guide_portal_table);

        auto* btn_row = new QHBoxLayout();
        m_guide_add_hint_btn = new QPushButton("➕ Add Hint", ph_grp);
        m_guide_add_hint_btn->setStyleSheet("background: #334155; color: white; padding: 4px 10px; border-radius: 4px;");
        connect(m_guide_add_hint_btn, &QPushButton::clicked, this, &GameDataEditorWidget::on_add_portal_hint);
        btn_row->addWidget(m_guide_add_hint_btn);

        m_guide_del_hint_btn = new QPushButton("🗑️ Remove Hint", ph_grp);
        m_guide_del_hint_btn->setStyleSheet("background: #475569; color: white; padding: 4px 10px; border-radius: 4px;");
        connect(m_guide_del_hint_btn, &QPushButton::clicked, this, &GameDataEditorWidget::on_remove_portal_hint);
        btn_row->addWidget(m_guide_del_hint_btn);
        btn_row->addStretch();
        ph_layout->addLayout(btn_row);

        card_layout->addWidget(ph_grp);
        card_layout->addStretch();
        scroll->setWidget(m_guide_card);

        splitter->addWidget(m_guide_tree);
        splitter->addWidget(scroll);
        splitter->setStretchFactor(0, 4);
        splitter->setStretchFactor(1, 6);
        m_tab_widget->addTab(splitter, "🧭 Guide Targets");

        connect(m_guide_type, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &GameDataEditorWidget::apply_guide_changes);
        connect(m_guide_name, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_guide_changes);
        connect(m_guide_level, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_guide_changes);
        connect(m_guide_object, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_guide_changes);
        connect(m_guide_carry, &QLineEdit::editingFinished, this, &GameDataEditorWidget::apply_guide_changes);
        connect(m_guide_show_after_load, &QCheckBox::toggled, this, &GameDataEditorWidget::apply_guide_changes);
    }

    main_layout->addWidget(m_tab_widget);
}

bool GameDataEditorWidget::load_bytes(const QByteArray& data, const QString& filepath) {
    try {
        m_data = gamedata::decode(data);
        m_filepath = filepath;
        m_modified = false;
        refresh_all_tabs();
        update_stats_chips();
        return true;
    } catch (...) {
        return false;
    }
}

bool GameDataEditorWidget::load_file(const QString& filepath) {
    QFile f(filepath);
    if (!f.open(QIODevice::ReadOnly)) return false;
    return load_bytes(f.readAll(), filepath);
}

QByteArray GameDataEditorWidget::encode_bytes() const {
    return gamedata::encode_bytes(m_data);
}

bool GameDataEditorWidget::save_file(const QString& filepath) {
    const QString target = filepath.isEmpty() ? m_filepath : filepath;
    if (target.isEmpty()) return false;
    QFile f(target);
    if (!f.open(QIODevice::WriteOnly)) return false;
    f.write(encode_bytes());
    f.close();
    m_filepath = target;
    mark_clean();
    return true;
}

void GameDataEditorWidget::mark_clean() {
    m_modified = false;
    update_stats_chips();
}

void GameDataEditorWidget::update_stats_chips() {
    m_stats_chip->setText(
        QString("⚔️ %1 Items  |  ⚡ %2 Skills  |  📜 %3 Quests  |  👹 %4 Entities  |  🧭 %5 Guides%6")
            .arg(m_data.items.size())
            .arg(m_data.skills.size())
            .arg(m_data.quests.size())
            .arg(m_data.entity_classes.size())
            .arg(m_data.guide_targets.size())
            .arg(m_modified ? "  ● [Modified]" : "")
    );
    if (m_modified) {
        m_stats_chip->setStyleSheet("color: #fde047; font-size: 12px; background: #3c2a0d; padding: 3px 8px; border-radius: 4px; border: 1px solid #ca8a04; font-weight: bold;");
    } else {
        m_stats_chip->setStyleSheet("color: #94a3b8; font-size: 12px; background: #222938; padding: 3px 8px; border-radius: 4px; border: 1px solid #334155;");
    }
}

void GameDataEditorWidget::refresh_all_tabs() {
    refresh_item_tab();
    refresh_skill_tab();
    refresh_quest_tab();
    refresh_entity_tab();
    refresh_guide_tab();
    update_stats_chips();
}

void GameDataEditorWidget::refresh_item_tab() {
    m_updating_ui = true;
    m_item_tree->clear();
    const QString filter = m_search_box->text().trimmed().toLower();
    for (int i = 0; i < (int)m_data.items.size(); ++i) {
        const auto& it = m_data.items[i];
        const QString title = QString::fromStdString(it.title);
        const QString name = QString::fromStdString(it.name);
        const QString type_str = item_type_to_string(it.type);
        const QString lvl = QString("Lv. %1").arg(it.level);
        const QString dmg = (it.type == gamedata::Item::WEAPON || it.min_damage > 0 || it.max_damage > 0)
            ? QString("%1 ~ %2").arg(it.min_damage).arg(it.max_damage) : "-";

        if (!filter.isEmpty() && !title.toLower().contains(filter) && !name.toLower().contains(filter) && !type_str.toLower().contains(filter)) {
            continue;
        }

        auto* item = new QTreeWidgetItem(m_item_tree);
        item->setText(0, title.isEmpty() ? name : title);
        item->setText(1, type_str);
        item->setText(2, name);
        item->setText(3, lvl);
        item->setText(4, dmg);
        item->setData(0, Qt::UserRole, i);
    }
    m_updating_ui = false;
    if (m_item_tree->topLevelItemCount() > 0) {
        m_item_tree->setCurrentItem(m_item_tree->topLevelItem(0));
    } else {
        populate_item_form(nullptr);
    }
}

void GameDataEditorWidget::refresh_skill_tab() {
    m_updating_ui = true;
    m_skill_tree->clear();
    const QString filter = m_search_box->text().trimmed().toLower();
    for (int i = 0; i < (int)m_data.skills.size(); ++i) {
        const auto& sk = m_data.skills[i];
        const QString title = QString::fromStdString(sk.title);
        const QString name = QString::fromStdString(sk.name);
        const QString mana = QString("%1 MP").arg(sk.mana_cost);
        const QString dmg = QString("%1 ~ %2").arg(sk.min_damage).arg(sk.max_damage);

        if (!filter.isEmpty() && !title.toLower().contains(filter) && !name.toLower().contains(filter)) {
            continue;
        }

        auto* item = new QTreeWidgetItem(m_skill_tree);
        item->setText(0, title.isEmpty() ? name : title);
        item->setText(1, name);
        item->setText(2, mana);
        item->setText(3, dmg);
        item->setData(0, Qt::UserRole, i);
    }
    m_updating_ui = false;
    if (m_skill_tree->topLevelItemCount() > 0) {
        m_skill_tree->setCurrentItem(m_skill_tree->topLevelItem(0));
    } else {
        populate_skill_form(nullptr);
    }
}

void GameDataEditorWidget::refresh_quest_tab() {
    m_updating_ui = true;
    m_quest_tree->clear();
    const QString filter = m_search_box->text().trimmed().toLower();
    for (int i = 0; i < (int)m_data.quests.size(); ++i) {
        const auto& q = m_data.quests[i];
        const QString title = QString::fromStdString(q.title);
        const QString name = QString::fromStdString(q.name);
        const QString followup = QString::fromStdString(q.follow_up_quest);
        const QString loc = QString::fromStdString(q.map_location);

        if (!filter.isEmpty() && !title.toLower().contains(filter) && !name.toLower().contains(filter) && !loc.toLower().contains(filter)) {
            continue;
        }

        auto* item = new QTreeWidgetItem(m_quest_tree);
        item->setText(0, title.isEmpty() ? name : title);
        item->setText(1, name);
        item->setText(2, followup.isEmpty() ? "-" : followup);
        item->setText(3, loc.isEmpty() ? "-" : loc);
        item->setData(0, Qt::UserRole, i);
    }
    m_updating_ui = false;
    if (m_quest_tree->topLevelItemCount() > 0) {
        m_quest_tree->setCurrentItem(m_quest_tree->topLevelItem(0));
    } else {
        populate_quest_form(nullptr);
    }
}

void GameDataEditorWidget::refresh_entity_tab() {
    m_updating_ui = true;
    m_entity_tree->clear();
    const QString filter = m_search_box->text().trimmed().toLower();
    for (int i = 0; i < (int)m_data.entity_classes.size(); ++i) {
        const auto& ec = m_data.entity_classes[i];
        const QString title = QString::fromStdString(ec.title);
        const QString name = QString::fromStdString(ec.name);
        QString flags;
        if (!ec.freezable) flags += "🧊Immune ";
        if (!ec.stunnable) flags += "⚡NoStun ";
        if (!ec.grabbable) flags += "✋NoGrab ";
        if (ec.level_hidden) flags += "👁️HideLvl ";
        if (flags.isEmpty()) flags = "Standard";

        QString res;
        if (ec.magic_resistance > 0.0f) res += QString("Mag:%1% ").arg((int)(ec.magic_resistance * 100));
        if (ec.physical_resistance > 0.0f) res += QString("Phys:%1% ").arg((int)(ec.physical_resistance * 100));
        if (res.isEmpty()) res = "None";

        if (!filter.isEmpty() && !title.toLower().contains(filter) && !name.toLower().contains(filter)) {
            continue;
        }

        auto* item = new QTreeWidgetItem(m_entity_tree);
        item->setText(0, title.isEmpty() ? name : title);
        item->setText(1, name);
        item->setText(2, flags);
        item->setText(3, res);
        item->setData(0, Qt::UserRole, i);
    }
    m_updating_ui = false;
    if (m_entity_tree->topLevelItemCount() > 0) {
        m_entity_tree->setCurrentItem(m_entity_tree->topLevelItem(0));
    } else {
        populate_entity_form(nullptr);
    }
}

void GameDataEditorWidget::refresh_guide_tab() {
    m_updating_ui = true;
    m_guide_tree->clear();
    const QString filter = m_search_box->text().trimmed().toLower();
    for (int i = 0; i < (int)m_data.guide_targets.size(); ++i) {
        const auto& gt = m_data.guide_targets[i];
        const QString name = QString::fromStdString(gt.name);
        const QString type_str = guide_type_to_string(gt.type);
        const QString lvl = QString::fromStdString(gt.level_name);
        const QString obj = QString::fromStdString(gt.object_identifier);

        if (!filter.isEmpty() && !name.toLower().contains(filter) && !lvl.toLower().contains(filter) && !obj.toLower().contains(filter)) {
            continue;
        }

        auto* item = new QTreeWidgetItem(m_guide_tree);
        item->setText(0, name);
        item->setText(1, type_str);
        item->setText(2, lvl);
        item->setText(3, obj);
        item->setData(0, Qt::UserRole, i);
    }
    m_updating_ui = false;
    if (m_guide_tree->topLevelItemCount() > 0) {
        m_guide_tree->setCurrentItem(m_guide_tree->topLevelItem(0));
    } else {
        populate_guide_form(nullptr);
    }
}

void GameDataEditorWidget::on_tab_changed(int) {
    on_search_changed(m_search_box->text());
}

void GameDataEditorWidget::on_search_changed(const QString&) {
    const int tab = m_tab_widget->currentIndex();
    if (tab == 0) refresh_item_tab();
    else if (tab == 1) refresh_skill_tab();
    else if (tab == 2) refresh_quest_tab();
    else if (tab == 3) refresh_entity_tab();
    else if (tab == 4) refresh_guide_tab();
}

void GameDataEditorWidget::on_item_selected() {
    auto* cur = m_item_tree->currentItem();
    if (!cur) {
        populate_item_form(nullptr);
        return;
    }
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx >= 0 && idx < (int)m_data.items.size()) {
        populate_item_form(&m_data.items[idx]);
    }
}

void GameDataEditorWidget::on_skill_selected() {
    auto* cur = m_skill_tree->currentItem();
    if (!cur) {
        populate_skill_form(nullptr);
        return;
    }
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx >= 0 && idx < (int)m_data.skills.size()) {
        populate_skill_form(&m_data.skills[idx]);
    }
}

void GameDataEditorWidget::on_quest_selected() {
    auto* cur = m_quest_tree->currentItem();
    if (!cur) {
        populate_quest_form(nullptr);
        return;
    }
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx >= 0 && idx < (int)m_data.quests.size()) {
        populate_quest_form(&m_data.quests[idx]);
    }
}

void GameDataEditorWidget::on_entity_selected() {
    auto* cur = m_entity_tree->currentItem();
    if (!cur) {
        populate_entity_form(nullptr);
        return;
    }
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx >= 0 && idx < (int)m_data.entity_classes.size()) {
        populate_entity_form(&m_data.entity_classes[idx]);
    }
}

void GameDataEditorWidget::on_guide_selected() {
    auto* cur = m_guide_tree->currentItem();
    if (!cur) {
        populate_guide_form(nullptr);
        return;
    }
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx >= 0 && idx < (int)m_data.guide_targets.size()) {
        populate_guide_form(&m_data.guide_targets[idx]);
    }
}

void GameDataEditorWidget::populate_item_form(const gamedata::Item* it) {
    m_updating_ui = true;
    if (!it) {
        m_item_card->setEnabled(false);
        m_item_banner_title->setText("No Item Selected");
        m_item_banner_badge->setText("");
        m_item_name->clear();
        m_item_title->clear();
        m_item_short_desc->clear();
        m_item_desc->clear();
        m_item_min_dmg->setValue(0);
        m_item_max_dmg->setValue(0);
        m_item_level->setValue(1);
        m_item_unique->setChecked(false);
        m_updating_ui = false;
        return;
    }

    m_item_card->setEnabled(true);
    const QString title = QString::fromStdString(it->title);
    const QString name = QString::fromStdString(it->name);
    m_item_banner_title->setText(title.isEmpty() ? name : title);
    m_item_banner_badge->setText(item_type_to_string(it->type));

    m_item_name->setText(name);
    m_item_title->setText(title);

    int idx = m_item_type->findData(it->type);
    if (idx >= 0) m_item_type->setCurrentIndex(idx);

    m_item_level->setValue(it->level);
    m_item_unique->setChecked(it->unique);
    m_item_min_dmg->setValue(it->min_damage);
    m_item_max_dmg->setValue(it->max_damage);
    m_item_short_desc->setText(QString::fromStdString(it->short_description));
    m_item_desc->setPlainText(QString::fromStdString(it->description));

    m_updating_ui = false;
}

void GameDataEditorWidget::populate_skill_form(const gamedata::Skill* sk) {
    m_updating_ui = true;
    if (!sk) {
        m_skill_card->setEnabled(false);
        m_skill_banner_title->setText("No Skill Selected");
        m_skill_banner_badge->setText("");
        m_skill_name->clear();
        m_skill_title->clear();
        m_skill_mana->setValue(0);
        m_skill_min_dmg->setValue(0);
        m_skill_max_dmg->setValue(0);
        m_skill_desc->clear();
        m_updating_ui = false;
        return;
    }

    m_skill_card->setEnabled(true);
    const QString title = QString::fromStdString(sk->title);
    const QString name = QString::fromStdString(sk->name);
    m_skill_banner_title->setText(title.isEmpty() ? name : title);
    m_skill_banner_badge->setText(QString("⚡ %1 MP").arg(sk->mana_cost));

    m_skill_name->setText(name);
    m_skill_title->setText(title);
    m_skill_mana->setValue(sk->mana_cost);
    m_skill_min_dmg->setValue(sk->min_damage);
    m_skill_max_dmg->setValue(sk->max_damage);
    m_skill_desc->setPlainText(QString::fromStdString(sk->description));

    m_updating_ui = false;
}

void GameDataEditorWidget::populate_quest_form(const gamedata::Quest* q) {
    m_updating_ui = true;
    if (!q) {
        m_quest_card->setEnabled(false);
        m_quest_banner_title->setText("No Quest Selected");
        m_quest_banner_badge->setText("");
        m_quest_name->clear();
        m_quest_title->clear();
        m_quest_followup->clear();
        m_quest_location->clear();
        m_updating_ui = false;
        return;
    }

    m_quest_card->setEnabled(true);
    const QString title = QString::fromStdString(q->title);
    const QString name = QString::fromStdString(q->name);
    m_quest_banner_title->setText(title.isEmpty() ? name : title);
    m_quest_banner_badge->setText(q->map_location.empty() ? "Global" : QString::fromStdString(q->map_location));

    m_quest_name->setText(name);
    m_quest_title->setText(title);
    m_quest_followup->setText(QString::fromStdString(q->follow_up_quest));
    m_quest_location->setText(QString::fromStdString(q->map_location));

    m_updating_ui = false;
}

void GameDataEditorWidget::populate_entity_form(const gamedata::EntityClass* ec) {
    m_updating_ui = true;
    if (!ec) {
        m_entity_card->setEnabled(false);
        m_entity_banner_title->setText("No Entity Class Selected");
        m_entity_banner_badge->setText("");
        m_entity_name->clear();
        m_entity_title->clear();
        m_entity_level_hidden->setChecked(false);
        m_entity_freezable->setChecked(true);
        m_entity_stunnable->setChecked(true);
        m_entity_grabbable->setChecked(true);
        m_entity_magic_slider->setValue(0);
        m_entity_magic_spin->setValue(0.0);
        m_entity_phys_slider->setValue(0);
        m_entity_phys_spin->setValue(0.0);
        m_updating_ui = false;
        return;
    }

    m_entity_card->setEnabled(true);
    const QString title = QString::fromStdString(ec->title);
    const QString name = QString::fromStdString(ec->name);
    m_entity_banner_title->setText(title.isEmpty() ? name : title);
    m_entity_banner_badge->setText(name);

    m_entity_name->setText(name);
    m_entity_title->setText(title);
    m_entity_level_hidden->setChecked(ec->level_hidden);
    m_entity_freezable->setChecked(ec->freezable);
    m_entity_stunnable->setChecked(ec->stunnable);
    m_entity_grabbable->setChecked(ec->grabbable);

    m_entity_magic_slider->setValue((int)(ec->magic_resistance * 100.0f));
    m_entity_magic_spin->setValue(ec->magic_resistance);
    m_entity_phys_slider->setValue((int)(ec->physical_resistance * 100.0f));
    m_entity_phys_spin->setValue(ec->physical_resistance);

    m_updating_ui = false;
}

void GameDataEditorWidget::populate_guide_form(const gamedata::GuideTarget* gt) {
    m_updating_ui = true;
    if (!gt) {
        m_guide_card->setEnabled(false);
        m_guide_banner_title->setText("No Guide Target Selected");
        m_guide_banner_badge->setText("");
        m_guide_name->clear();
        m_guide_level->clear();
        m_guide_object->clear();
        m_guide_carry->clear();
        m_guide_show_after_load->setChecked(false);
        m_guide_portal_table->setRowCount(0);
        m_updating_ui = false;
        return;
    }

    m_guide_card->setEnabled(true);
    const QString name = QString::fromStdString(gt->name);
    m_guide_banner_title->setText(name);
    m_guide_banner_badge->setText(guide_type_to_string(gt->type));

    int idx = m_guide_type->findData(gt->type);
    if (idx >= 0) m_guide_type->setCurrentIndex(idx);

    m_guide_name->setText(name);
    m_guide_level->setText(QString::fromStdString(gt->level_name));
    m_guide_object->setText(QString::fromStdString(gt->object_identifier));
    m_guide_carry->setText(QString::fromStdString(gt->carry_object_identifier));
    m_guide_show_after_load->setChecked(gt->show_only_after_scene_load);

    m_guide_portal_table->setRowCount((int)gt->portal_hint.size());
    for (int r = 0; r < (int)gt->portal_hint.size(); ++r) {
        auto* it0 = new QTableWidgetItem(QString::fromStdString(gt->portal_hint[r].level_name));
        auto* it1 = new QTableWidgetItem(QString::fromStdString(gt->portal_hint[r].object_identifier));
        m_guide_portal_table->setItem(r, 0, it0);
        m_guide_portal_table->setItem(r, 1, it1);
    }

    m_updating_ui = false;
}

void GameDataEditorWidget::apply_item_changes() {
    if (m_updating_ui) return;
    auto* cur = m_item_tree->currentItem();
    if (!cur) return;
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx < 0 || idx >= (int)m_data.items.size()) return;

    auto& it = m_data.items[idx];
    it.name = m_item_name->text().trimmed().toStdString();
    it.title = m_item_title->text().trimmed().toStdString();
    it.type = m_item_type->currentData().toInt();
    it.level = m_item_level->value();
    it.unique = m_item_unique->isChecked();
    it.min_damage = m_item_min_dmg->value();
    it.max_damage = m_item_max_dmg->value();
    it.short_description = m_item_short_desc->text().trimmed().toStdString();
    it.description = m_item_desc->toPlainText().toStdString();

    it.has_name = !it.name.empty();
    it.has_title = !it.title.empty();
    it.has_type = true;
    it.has_level = true;
    it.has_unique = true;
    it.has_min_damage = true;
    it.has_max_damage = true;
    it.has_short_description = !it.short_description.empty();
    it.has_description = !it.description.empty();

    const QString display_title = it.title.empty() ? QString::fromStdString(it.name) : QString::fromStdString(it.title);
    cur->setText(0, display_title);
    cur->setText(1, item_type_to_string(it.type));
    cur->setText(2, QString::fromStdString(it.name));
    cur->setText(3, QString("Lv. %1").arg(it.level));
    cur->setText(4, (it.type == gamedata::Item::WEAPON || it.min_damage > 0 || it.max_damage > 0)
        ? QString("%1 ~ %2").arg(it.min_damage).arg(it.max_damage) : "-");

    m_item_banner_title->setText(display_title);
    m_item_banner_badge->setText(item_type_to_string(it.type));

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::apply_skill_changes() {
    if (m_updating_ui) return;
    auto* cur = m_skill_tree->currentItem();
    if (!cur) return;
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx < 0 || idx >= (int)m_data.skills.size()) return;

    auto& sk = m_data.skills[idx];
    sk.name = m_skill_name->text().trimmed().toStdString();
    sk.title = m_skill_title->text().trimmed().toStdString();
    sk.mana_cost = m_skill_mana->value();
    sk.min_damage = m_skill_min_dmg->value();
    sk.max_damage = m_skill_max_dmg->value();
    sk.description = m_skill_desc->toPlainText().toStdString();

    sk.has_name = !sk.name.empty();
    sk.has_title = !sk.title.empty();
    sk.has_mana_cost = true;
    sk.has_min_damage = true;
    sk.has_max_damage = true;
    sk.has_description = !sk.description.empty();

    const QString display_title = sk.title.empty() ? QString::fromStdString(sk.name) : QString::fromStdString(sk.title);
    cur->setText(0, display_title);
    cur->setText(1, QString::fromStdString(sk.name));
    cur->setText(2, QString("%1 MP").arg(sk.mana_cost));
    cur->setText(3, QString("%1 ~ %2").arg(sk.min_damage).arg(sk.max_damage));

    m_skill_banner_title->setText(display_title);
    m_skill_banner_badge->setText(QString("⚡ %1 MP").arg(sk.mana_cost));

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::apply_quest_changes() {
    if (m_updating_ui) return;
    auto* cur = m_quest_tree->currentItem();
    if (!cur) return;
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx < 0 || idx >= (int)m_data.quests.size()) return;

    auto& q = m_data.quests[idx];
    q.name = m_quest_name->text().trimmed().toStdString();
    q.title = m_quest_title->text().trimmed().toStdString();
    q.follow_up_quest = m_quest_followup->text().trimmed().toStdString();
    q.map_location = m_quest_location->text().trimmed().toStdString();

    q.has_name = !q.name.empty();
    q.has_title = !q.title.empty();
    q.has_follow_up_quest = !q.follow_up_quest.empty();
    q.has_map_location = !q.map_location.empty();

    const QString display_title = q.title.empty() ? QString::fromStdString(q.name) : QString::fromStdString(q.title);
    cur->setText(0, display_title);
    cur->setText(1, QString::fromStdString(q.name));
    cur->setText(2, q.follow_up_quest.empty() ? "-" : QString::fromStdString(q.follow_up_quest));
    cur->setText(3, q.map_location.empty() ? "-" : QString::fromStdString(q.map_location));

    m_quest_banner_title->setText(display_title);
    m_quest_banner_badge->setText(q.map_location.empty() ? "Global" : QString::fromStdString(q.map_location));

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::apply_entity_changes() {
    if (m_updating_ui) return;
    auto* cur = m_entity_tree->currentItem();
    if (!cur) return;
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx < 0 || idx >= (int)m_data.entity_classes.size()) return;

    auto& ec = m_data.entity_classes[idx];
    ec.name = m_entity_name->text().trimmed().toStdString();
    ec.title = m_entity_title->text().trimmed().toStdString();
    ec.level_hidden = m_entity_level_hidden->isChecked();
    ec.freezable = m_entity_freezable->isChecked();
    ec.stunnable = m_entity_stunnable->isChecked();
    ec.grabbable = m_entity_grabbable->isChecked();
    ec.magic_resistance = (float)m_entity_magic_spin->value();
    ec.physical_resistance = (float)m_entity_phys_spin->value();

    ec.has_name = !ec.name.empty();
    ec.has_title = !ec.title.empty();
    ec.has_level_hidden = true;
    ec.has_freezable = true;
    ec.has_stunnable = true;
    ec.has_grabbable = true;
    ec.has_magic_resistance = (ec.magic_resistance > 0.0f);
    ec.has_physical_resistance = (ec.physical_resistance > 0.0f);

    const QString display_title = ec.title.empty() ? QString::fromStdString(ec.name) : QString::fromStdString(ec.title);
    QString flags;
    if (!ec.freezable) flags += "🧊Immune ";
    if (!ec.stunnable) flags += "⚡NoStun ";
    if (!ec.grabbable) flags += "✋NoGrab ";
    if (ec.level_hidden) flags += "👁️HideLvl ";
    if (flags.isEmpty()) flags = "Standard";

    QString res;
    if (ec.magic_resistance > 0.0f) res += QString("Mag:%1% ").arg((int)(ec.magic_resistance * 100));
    if (ec.physical_resistance > 0.0f) res += QString("Phys:%1% ").arg((int)(ec.physical_resistance * 100));
    if (res.isEmpty()) res = "None";

    cur->setText(0, display_title);
    cur->setText(1, QString::fromStdString(ec.name));
    cur->setText(2, flags);
    cur->setText(3, res);

    m_entity_banner_title->setText(display_title);

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::apply_guide_changes() {
    if (m_updating_ui) return;
    auto* cur = m_guide_tree->currentItem();
    if (!cur) return;
    int idx = cur->data(0, Qt::UserRole).toInt();
    if (idx < 0 || idx >= (int)m_data.guide_targets.size()) return;

    auto& gt = m_data.guide_targets[idx];
    gt.type = m_guide_type->currentData().toInt();
    gt.name = m_guide_name->text().trimmed().toStdString();
    gt.level_name = m_guide_level->text().trimmed().toStdString();
    gt.object_identifier = m_guide_object->text().trimmed().toStdString();
    gt.carry_object_identifier = m_guide_carry->text().trimmed().toStdString();
    gt.show_only_after_scene_load = m_guide_show_after_load->isChecked();

    gt.portal_hint.clear();
    for (int r = 0; r < m_guide_portal_table->rowCount(); ++r) {
        gamedata::GuideTarget::LevelObject lo;
        auto* it0 = m_guide_portal_table->item(r, 0);
        auto* it1 = m_guide_portal_table->item(r, 1);
        lo.level_name = it0 ? it0->text().trimmed().toStdString() : "";
        lo.object_identifier = it1 ? it1->text().trimmed().toStdString() : "";
        if (!lo.level_name.empty() || !lo.object_identifier.empty()) {
            gt.portal_hint.push_back(lo);
        }
    }

    gt.has_type = true;
    gt.has_name = !gt.name.empty();
    gt.has_level_name = !gt.level_name.empty();
    gt.has_object_identifier = !gt.object_identifier.empty();
    gt.has_carry_object_identifier = !gt.carry_object_identifier.empty();
    gt.has_show_only_after_scene_load = true;

    cur->setText(0, QString::fromStdString(gt.name));
    cur->setText(1, guide_type_to_string(gt.type));
    cur->setText(2, QString::fromStdString(gt.level_name));
    cur->setText(3, QString::fromStdString(gt.object_identifier));

    m_guide_banner_title->setText(QString::fromStdString(gt.name));
    m_guide_banner_badge->setText(guide_type_to_string(gt.type));

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::on_add_new() {
    const int tab = m_tab_widget->currentIndex();
    if (tab == 0) { // Item
        gamedata::Item it;
        it.name = "new_item_" + std::to_string(m_data.items.size() + 1);
        it.title = "New Item";
        it.type = gamedata::Item::WEAPON;
        it.level = 1;
        it.has_type = true;
        it.has_name = true;
        it.has_title = true;
        it.has_level = true;
        m_data.items.push_back(it);
        refresh_item_tab();
        m_item_tree->setCurrentItem(m_item_tree->topLevelItem(m_item_tree->topLevelItemCount() - 1));
    } else if (tab == 1) { // Skill
        gamedata::Skill sk;
        sk.name = "new_skill_" + std::to_string(m_data.skills.size() + 1);
        sk.title = "New Spell";
        sk.mana_cost = 10;
        sk.min_damage = 5;
        sk.max_damage = 10;
        sk.has_name = true;
        sk.has_title = true;
        sk.has_mana_cost = true;
        m_data.skills.push_back(sk);
        refresh_skill_tab();
        m_skill_tree->setCurrentItem(m_skill_tree->topLevelItem(m_skill_tree->topLevelItemCount() - 1));
    } else if (tab == 2) { // Quest
        gamedata::Quest q;
        q.name = "quest_" + std::to_string(m_data.quests.size() + 1);
        q.title = "New Quest";
        q.has_name = true;
        q.has_title = true;
        m_data.quests.push_back(q);
        refresh_quest_tab();
        m_quest_tree->setCurrentItem(m_quest_tree->topLevelItem(m_quest_tree->topLevelItemCount() - 1));
    } else if (tab == 3) { // Entity
        gamedata::EntityClass ec;
        ec.name = "new_entity_" + std::to_string(m_data.entity_classes.size() + 1);
        ec.title = "New Entity";
        ec.freezable = true;
        ec.stunnable = true;
        ec.grabbable = true;
        ec.has_name = true;
        ec.has_title = true;
        m_data.entity_classes.push_back(ec);
        refresh_entity_tab();
        m_entity_tree->setCurrentItem(m_entity_tree->topLevelItem(m_entity_tree->topLevelItemCount() - 1));
    } else if (tab == 4) { // Guide
        gamedata::GuideTarget gt;
        gt.name = "guide_target_" + std::to_string(m_data.guide_targets.size() + 1);
        gt.type = gamedata::GuideTarget::QUEST;
        gt.has_name = true;
        gt.has_type = true;
        m_data.guide_targets.push_back(gt);
        refresh_guide_tab();
        m_guide_tree->setCurrentItem(m_guide_tree->topLevelItem(m_guide_tree->topLevelItemCount() - 1));
    }

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::on_duplicate() {
    const int tab = m_tab_widget->currentIndex();
    if (tab == 0) {
        auto* cur = m_item_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.items.size()) {
            auto it = m_data.items[idx];
            it.name += "_copy";
            it.title += " (Copy)";
            m_data.items.push_back(it);
            refresh_item_tab();
            m_item_tree->setCurrentItem(m_item_tree->topLevelItem(m_item_tree->topLevelItemCount() - 1));
        }
    } else if (tab == 1) {
        auto* cur = m_skill_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.skills.size()) {
            auto sk = m_data.skills[idx];
            sk.name += "_copy";
            sk.title += " (Copy)";
            m_data.skills.push_back(sk);
            refresh_skill_tab();
            m_skill_tree->setCurrentItem(m_skill_tree->topLevelItem(m_skill_tree->topLevelItemCount() - 1));
        }
    } else if (tab == 2) {
        auto* cur = m_quest_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.quests.size()) {
            auto q = m_data.quests[idx];
            q.name += "_copy";
            q.title += " (Copy)";
            m_data.quests.push_back(q);
            refresh_quest_tab();
            m_quest_tree->setCurrentItem(m_quest_tree->topLevelItem(m_quest_tree->topLevelItemCount() - 1));
        }
    } else if (tab == 3) {
        auto* cur = m_entity_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.entity_classes.size()) {
            auto ec = m_data.entity_classes[idx];
            ec.name += "_copy";
            ec.title += " (Copy)";
            m_data.entity_classes.push_back(ec);
            refresh_entity_tab();
            m_entity_tree->setCurrentItem(m_entity_tree->topLevelItem(m_entity_tree->topLevelItemCount() - 1));
        }
    } else if (tab == 4) {
        auto* cur = m_guide_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.guide_targets.size()) {
            auto gt = m_data.guide_targets[idx];
            gt.name += "_copy";
            m_data.guide_targets.push_back(gt);
            refresh_guide_tab();
            m_guide_tree->setCurrentItem(m_guide_tree->topLevelItem(m_guide_tree->topLevelItemCount() - 1));
        }
    }

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::on_delete_current() {
    const int tab = m_tab_widget->currentIndex();
    if (tab == 0) {
        auto* cur = m_item_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.items.size()) {
            m_data.items.erase(m_data.items.begin() + idx);
            refresh_item_tab();
        }
    } else if (tab == 1) {
        auto* cur = m_skill_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.skills.size()) {
            m_data.skills.erase(m_data.skills.begin() + idx);
            refresh_skill_tab();
        }
    } else if (tab == 2) {
        auto* cur = m_quest_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.quests.size()) {
            m_data.quests.erase(m_data.quests.begin() + idx);
            refresh_quest_tab();
        }
    } else if (tab == 3) {
        auto* cur = m_entity_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.entity_classes.size()) {
            m_data.entity_classes.erase(m_data.entity_classes.begin() + idx);
            refresh_entity_tab();
        }
    } else if (tab == 4) {
        auto* cur = m_guide_tree->currentItem();
        if (!cur) return;
        int idx = cur->data(0, Qt::UserRole).toInt();
        if (idx >= 0 && idx < (int)m_data.guide_targets.size()) {
            m_data.guide_targets.erase(m_data.guide_targets.begin() + idx);
            refresh_guide_tab();
        }
    }

    m_modified = true;
    update_stats_chips();
    emit dataModified();
}

void GameDataEditorWidget::on_add_portal_hint() {
    int row = m_guide_portal_table->rowCount();
    m_guide_portal_table->insertRow(row);
    m_guide_portal_table->setItem(row, 0, new QTableWidgetItem("level_name"));
    m_guide_portal_table->setItem(row, 1, new QTableWidgetItem("object_id"));
    apply_guide_changes();
}

void GameDataEditorWidget::on_remove_portal_hint() {
    int row = m_guide_portal_table->currentRow();
    if (row >= 0) {
        m_guide_portal_table->removeRow(row);
        apply_guide_changes();
    }
}
