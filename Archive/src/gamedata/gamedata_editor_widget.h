#pragma once
// ============================================================================
// gamedata_editor_widget.h — Visual GUI Editor for Swordigo gamedata.gdata
// ============================================================================

#include <QWidget>
#include <QTabWidget>
#include <QTreeWidget>
#include <QScrollArea>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QSplitter>
#include <QSlider>
#include <QTableWidget>
#include "gamedata_codec.h"

class GameDataEditorWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameDataEditorWidget(QWidget* parent = nullptr);

    bool load_bytes(const QByteArray& data, const QString& filepath = QString());
    bool load_file(const QString& filepath);
    QByteArray encode_bytes() const;
    bool save_file(const QString& filepath = QString());

    const gamedata::GameData& data() const { return m_data; }
    gamedata::GameData& data() { return m_data; }

    bool is_modified() const { return m_modified; }
    void mark_clean();
    QString current_file_path() const { return m_filepath; }

signals:
    void dataModified();
    void saveRequested();

private slots:
    void on_tab_changed(int index);
    void on_search_changed(const QString& query);
    void on_item_selected();
    void on_skill_selected();
    void on_quest_selected();
    void on_entity_selected();
    void on_guide_selected();

    void apply_item_changes();
    void apply_skill_changes();
    void apply_quest_changes();
    void apply_entity_changes();
    void apply_guide_changes();

    void on_add_new();
    void on_duplicate();
    void on_delete_current();

    void on_add_portal_hint();
    void on_remove_portal_hint();

private:
    void setup_ui();
    void refresh_all_tabs();
    void refresh_item_tab();
    void refresh_skill_tab();
    void refresh_quest_tab();
    void refresh_entity_tab();
    void refresh_guide_tab();
    void update_stats_chips();

    void populate_item_form(const gamedata::Item* item);
    void populate_skill_form(const gamedata::Skill* skill);
    void populate_quest_form(const gamedata::Quest* quest);
    void populate_entity_form(const gamedata::EntityClass* ec);
    void populate_guide_form(const gamedata::GuideTarget* gt);

    gamedata::GameData m_data;
    QString m_filepath;
    bool m_modified = false;
    bool m_updating_ui = false;

    // Header UI
    QLabel* m_title_label = nullptr;
    QLabel* m_stats_chip = nullptr;
    QLineEdit* m_search_box = nullptr;
    QPushButton* m_save_btn = nullptr;
    QPushButton* m_add_btn = nullptr;
    QPushButton* m_dup_btn = nullptr;
    QPushButton* m_del_btn = nullptr;

    QTabWidget* m_tab_widget = nullptr;

    // ── Tab 1: Items ──
    QTreeWidget* m_item_tree = nullptr;
    QWidget* m_item_card = nullptr;
    QLabel* m_item_banner_title = nullptr;
    QLabel* m_item_banner_badge = nullptr;
    QLineEdit* m_item_name = nullptr;
    QLineEdit* m_item_title = nullptr;
    QComboBox* m_item_type = nullptr;
    QSpinBox* m_item_level = nullptr;
    QCheckBox* m_item_unique = nullptr;
    QSpinBox* m_item_min_dmg = nullptr;
    QSpinBox* m_item_max_dmg = nullptr;
    QLineEdit* m_item_short_desc = nullptr;
    QTextEdit* m_item_desc = nullptr;

    // ── Tab 2: Skills ──
    QTreeWidget* m_skill_tree = nullptr;
    QWidget* m_skill_card = nullptr;
    QLabel* m_skill_banner_title = nullptr;
    QLabel* m_skill_banner_badge = nullptr;
    QLineEdit* m_skill_name = nullptr;
    QLineEdit* m_skill_title = nullptr;
    QSpinBox* m_skill_mana = nullptr;
    QSpinBox* m_skill_min_dmg = nullptr;
    QSpinBox* m_skill_max_dmg = nullptr;
    QTextEdit* m_skill_desc = nullptr;

    // ── Tab 3: Quests ──
    QTreeWidget* m_quest_tree = nullptr;
    QWidget* m_quest_card = nullptr;
    QLabel* m_quest_banner_title = nullptr;
    QLabel* m_quest_banner_badge = nullptr;
    QLineEdit* m_quest_name = nullptr;
    QLineEdit* m_quest_title = nullptr;
    QLineEdit* m_quest_followup = nullptr;
    QLineEdit* m_quest_location = nullptr;

    // ── Tab 4: Entity Classes ──
    QTreeWidget* m_entity_tree = nullptr;
    QWidget* m_entity_card = nullptr;
    QLabel* m_entity_banner_title = nullptr;
    QLabel* m_entity_banner_badge = nullptr;
    QLineEdit* m_entity_name = nullptr;
    QLineEdit* m_entity_title = nullptr;
    QCheckBox* m_entity_level_hidden = nullptr;
    QCheckBox* m_entity_freezable = nullptr;
    QCheckBox* m_entity_stunnable = nullptr;
    QCheckBox* m_entity_grabbable = nullptr;
    QSlider* m_entity_magic_slider = nullptr;
    QDoubleSpinBox* m_entity_magic_spin = nullptr;
    QSlider* m_entity_phys_slider = nullptr;
    QDoubleSpinBox* m_entity_phys_spin = nullptr;

    // ── Tab 5: Guide Targets ──
    QTreeWidget* m_guide_tree = nullptr;
    QWidget* m_guide_card = nullptr;
    QLabel* m_guide_banner_title = nullptr;
    QLabel* m_guide_banner_badge = nullptr;
    QComboBox* m_guide_type = nullptr;
    QLineEdit* m_guide_name = nullptr;
    QLineEdit* m_guide_level = nullptr;
    QLineEdit* m_guide_object = nullptr;
    QLineEdit* m_guide_carry = nullptr;
    QCheckBox* m_guide_show_after_load = nullptr;
    QTableWidget* m_guide_portal_table = nullptr;
    QPushButton* m_guide_add_hint_btn = nullptr;
    QPushButton* m_guide_del_hint_btn = nullptr;
};
