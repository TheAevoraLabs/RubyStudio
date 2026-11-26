#pragma once
// ============================================================================
// gamedata_codec.h — gamedata.gdata protobuf binary codec
// Matches Swordigo CaverEngine GameData.proto specification
// ============================================================================

#include <vector>
#include <string>
#include <cstdint>
#include <QByteArray>

namespace gamedata {

using RawField = std::vector<uint8_t>;

// ─── Item (Tag 1) ────────────────────────────────────────────────────────────
struct Item {
    enum Type {
        CONSUMABLE = 1,
        WEAPON     = 2,
        ARMOR      = 3,
        TRINKET    = 4,
        QUEST      = 5
    };

    int         type              = WEAPON;
    std::string name;                      // identifier e.g. "brasssword"
    std::string title;                     // display name e.g. "Brass Sword"
    std::string short_description;         // e.g. "+0 damage"
    std::string description;               // lore/text e.g. "Good for killing insects."
    bool        unique            = false; // legendary/unique flag
    int32_t     min_damage        = 0;
    int32_t     max_damage        = 0;
    int32_t     level             = 1;

    bool has_type              = false;
    bool has_name              = false;
    bool has_title             = false;
    bool has_short_description = false;
    bool has_description       = false;
    bool has_unique            = false;
    bool has_min_damage        = false;
    bool has_max_damage        = false;
    bool has_level             = false;

    std::vector<RawField> raw_fields;
};

// ─── Skill (Tag 2) ───────────────────────────────────────────────────────────
struct Skill {
    std::string name;                      // identifier e.g. "bolt", "fireball"
    std::string title;                     // display name e.g. "Magic Bolt"
    std::string description;
    int32_t     mana_cost         = 0;
    int32_t     min_damage        = 0;
    int32_t     max_damage        = 0;

    bool has_name        = false;
    bool has_title       = false;
    bool has_description = false;
    bool has_mana_cost   = false;
    bool has_min_damage  = false;
    bool has_max_damage  = false;

    std::vector<RawField> raw_fields;
};

// ─── Quest (Tag 3) ───────────────────────────────────────────────────────────
struct Quest {
    std::string name;                      // identifier e.g. "vaseQuest"
    std::string title;                     // display name e.g. "Recover the Vase"
    std::string follow_up_quest;           // chained quest id
    std::string map_location;              // target level/scene name

    bool has_name            = false;
    bool has_title           = false;
    bool has_follow_up_quest = false;
    bool has_map_location    = false;

    std::vector<RawField> raw_fields;
};

// ─── EntityClass (Tag 4) ─────────────────────────────────────────────────────
struct EntityClass {
    std::string name;                      // identifier e.g. "monster", "boss_corruptor"
    std::string title;                     // display name e.g. "Corruptor"
    bool        level_hidden        = false;
    bool        freezable           = true;
    bool        stunnable           = true;
    bool        grabbable           = true;
    float       magic_resistance    = 0.0f;
    float       physical_resistance = 0.0f;

    bool has_name                = false;
    bool has_title               = false;
    bool has_level_hidden        = false;
    bool has_freezable           = false;
    bool has_stunnable           = false;
    bool has_grabbable           = false;
    bool has_magic_resistance    = false;
    bool has_physical_resistance = false;

    std::vector<RawField> raw_fields;
};

// ─── GuideTarget (Tag 5) ─────────────────────────────────────────────────────
struct GuideTarget {
    enum Type {
        UNKNOWN  = 0,
        QUESTGET = 1,
        QUEST    = 2,
        SPELL    = 3,
        KEY      = 4
    };

    struct LevelObject {
        std::string level_name;
        std::string object_identifier;
        std::vector<RawField> raw_fields;
    };

    int         type                         = UNKNOWN;
    std::string name;                        // target id e.g. "quest01_find_master"
    std::string level_name;                  // destination level
    std::string object_identifier;           // objective object
    std::string carry_object_identifier;     // required item / carry object
    bool        show_only_after_scene_load   = false;
    std::vector<LevelObject> portal_hint;

    bool has_type                       = false;
    bool has_name                       = false;
    bool has_level_name                 = false;
    bool has_object_identifier          = false;
    bool has_carry_object_identifier    = false;
    bool has_show_only_after_scene_load = false;

    std::vector<RawField> raw_fields;
};

// ─── GameData Root Container ─────────────────────────────────────────────────
struct GameData {
    std::vector<Item>        items;
    std::vector<Skill>       skills;
    std::vector<Quest>       quests;
    std::vector<EntityClass> entity_classes;
    std::vector<GuideTarget> guide_targets;

    std::vector<RawField>    raw_fields;
};

// ─── Codec Functions ─────────────────────────────────────────────────────────
GameData decode(const std::vector<uint8_t>& data);
GameData decode(const QByteArray& data);

std::vector<uint8_t> encode(const GameData& gd);
QByteArray encode_bytes(const GameData& gd);

} // namespace gamedata
