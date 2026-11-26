// ============================================================================
// gamedata_codec.cpp — gamedata.gdata protobuf binary codec
// Matches Swordigo CaverEngine GameData.proto specification
// ============================================================================

#include "gamedata_codec.h"
#include <stdexcept>
#include <cstring>

namespace gamedata {

// ─── Low-level protobuf wire helpers ──────────────────────────────────────────

static uint64_t read_varint(const std::vector<uint8_t>& buf, size_t& i) {
    uint64_t result = 0;
    int shift = 0;
    while (i < buf.size()) {
        uint8_t b = buf[i++];
        if (shift < 64) result |= (uint64_t)(b & 0x7f) << shift;
        if (!(b & 0x80)) break;
        shift += 7;
        if (shift > 63) throw std::runtime_error("varint too long");
    }
    return result;
}

static std::vector<uint8_t> write_varint(uint64_t n) {
    std::vector<uint8_t> out;
    do {
        uint8_t b = n & 0x7f;
        n >>= 7;
        if (n) b |= 0x80;
        out.push_back(b);
    } while (n);
    return out;
}

static std::vector<uint8_t> concat(const std::vector<std::vector<uint8_t>>& parts) {
    size_t total = 0;
    for (const auto& p : parts) total += p.size();
    std::vector<uint8_t> out;
    out.reserve(total);
    for (const auto& p : parts) out.insert(out.end(), p.begin(), p.end());
    return out;
}

static std::vector<uint8_t> write_tag(int field_num, int wire_type) {
    return write_varint((uint64_t)(field_num << 3) | (uint64_t)wire_type);
}

static std::vector<uint8_t> write_string_field(int field_num, const std::string& s) {
    std::vector<uint8_t> bytes(s.begin(), s.end());
    auto tag = write_tag(field_num, 2);
    auto len = write_varint(bytes.size());
    return concat({tag, len, bytes});
}

static std::vector<uint8_t> write_varint_field(int field_num, uint64_t n) {
    auto tag = write_tag(field_num, 0);
    auto val = write_varint(n);
    return concat({tag, val});
}

static std::vector<uint8_t> write_bytes_field(int field_num, const std::vector<uint8_t>& data) {
    auto tag = write_tag(field_num, 2);
    auto len = write_varint(data.size());
    return concat({tag, len, data});
}

static std::vector<uint8_t> write_float_field(int field_num, float val) {
    auto tag = write_tag(field_num, 5);
    std::vector<uint8_t> bytes(4);
    std::memcpy(bytes.data(), &val, 4);
    return concat({tag, bytes});
}

// A decoded field
struct Field {
    int field_num = 0;
    int wire = 0;
    uint64_t value_int = 0;
    std::vector<uint8_t> value_bytes;
    std::vector<uint8_t> raw;  // raw bytes including tag
};

static std::vector<Field> decode_message(const std::vector<uint8_t>& buf) {
    std::vector<Field> fields;
    size_t i = 0;
    while (i < buf.size()) {
        size_t start = i;
        uint64_t tag_val = read_varint(buf, i);
        int field_num = (int)(tag_val >> 3);
        int wire      = (int)(tag_val & 7);

        Field f;
        f.field_num = field_num;
        f.wire      = wire;

        if (wire == 0) {
            f.value_int = read_varint(buf, i);
        } else if (wire == 1) {
            if (i + 8 > buf.size()) throw std::runtime_error("truncated wire1");
            f.value_bytes.assign(buf.begin() + i, buf.begin() + i + 8);
            i += 8;
        } else if (wire == 2) {
            uint64_t len = read_varint(buf, i);
            if (i + len > buf.size()) throw std::runtime_error("truncated wire2");
            f.value_bytes.assign(buf.begin() + i, buf.begin() + i + (size_t)len);
            i += (size_t)len;
        } else if (wire == 5) {
            if (i + 4 > buf.size()) throw std::runtime_error("truncated wire5");
            f.value_bytes.assign(buf.begin() + i, buf.begin() + i + 4);
            i += 4;
        } else {
            throw std::runtime_error(std::string("unsupported wire type ") + std::to_string(wire));
        }

        f.raw.assign(buf.begin() + start, buf.begin() + i);
        fields.push_back(std::move(f));
    }
    return fields;
}

// ─── Item ────────────────────────────────────────────────────────────────────

static Item decode_item(const std::vector<uint8_t>& buf) {
    Item item;
    for (const auto& f : decode_message(buf)) {
        if (f.field_num == 1 && f.wire == 0) {
            item.type = (int)f.value_int; item.has_type = true;
        } else if (f.field_num == 2 && f.wire == 2) {
            item.name = std::string(f.value_bytes.begin(), f.value_bytes.end()); item.has_name = true;
        } else if (f.field_num == 3 && f.wire == 2) {
            item.title = std::string(f.value_bytes.begin(), f.value_bytes.end()); item.has_title = true;
        } else if (f.field_num == 4 && f.wire == 2) {
            item.short_description = std::string(f.value_bytes.begin(), f.value_bytes.end()); item.has_short_description = true;
        } else if (f.field_num == 5 && f.wire == 2) {
            item.description = std::string(f.value_bytes.begin(), f.value_bytes.end()); item.has_description = true;
        } else if (f.field_num == 6 && f.wire == 0) {
            item.unique = (f.value_int != 0); item.has_unique = true;
        } else if (f.field_num == 7 && f.wire == 0) {
            item.min_damage = (int32_t)f.value_int; item.has_min_damage = true;
        } else if (f.field_num == 8 && f.wire == 0) {
            item.max_damage = (int32_t)f.value_int; item.has_max_damage = true;
        } else if (f.field_num == 9 && f.wire == 0) {
            item.level = (int32_t)f.value_int; item.has_level = true;
        } else {
            item.raw_fields.push_back(f.raw);
        }
    }
    return item;
}

static std::vector<uint8_t> encode_item(const Item& item) {
    std::vector<std::vector<uint8_t>> parts;
    if (item.has_type) parts.push_back(write_varint_field(1, (uint64_t)item.type));
    if (item.has_name || !item.name.empty()) parts.push_back(write_string_field(2, item.name));
    if (item.has_title || !item.title.empty()) parts.push_back(write_string_field(3, item.title));
    if (item.has_short_description || !item.short_description.empty()) parts.push_back(write_string_field(4, item.short_description));
    if (item.has_description || !item.description.empty()) parts.push_back(write_string_field(5, item.description));
    if (item.has_unique) parts.push_back(write_varint_field(6, item.unique ? 1 : 0));
    if (item.has_min_damage) parts.push_back(write_varint_field(7, (uint64_t)item.min_damage));
    if (item.has_max_damage) parts.push_back(write_varint_field(8, (uint64_t)item.max_damage));
    if (item.has_level) parts.push_back(write_varint_field(9, (uint64_t)item.level));
    for (const auto& r : item.raw_fields) parts.push_back(r);
    return concat(parts);
}

// ─── Skill ───────────────────────────────────────────────────────────────────

static Skill decode_skill(const std::vector<uint8_t>& buf) {
    Skill s;
    for (const auto& f : decode_message(buf)) {
        if (f.field_num == 1 && f.wire == 2) {
            s.name = std::string(f.value_bytes.begin(), f.value_bytes.end()); s.has_name = true;
        } else if (f.field_num == 2 && f.wire == 2) {
            s.title = std::string(f.value_bytes.begin(), f.value_bytes.end()); s.has_title = true;
        } else if (f.field_num == 3 && f.wire == 2) {
            s.description = std::string(f.value_bytes.begin(), f.value_bytes.end()); s.has_description = true;
        } else if (f.field_num == 4 && f.wire == 0) {
            s.mana_cost = (int32_t)f.value_int; s.has_mana_cost = true;
        } else if (f.field_num == 5 && f.wire == 0) {
            s.min_damage = (int32_t)f.value_int; s.has_min_damage = true;
        } else if (f.field_num == 6 && f.wire == 0) {
            s.max_damage = (int32_t)f.value_int; s.has_max_damage = true;
        } else {
            s.raw_fields.push_back(f.raw);
        }
    }
    return s;
}

static std::vector<uint8_t> encode_skill(const Skill& s) {
    std::vector<std::vector<uint8_t>> parts;
    if (s.has_name || !s.name.empty()) parts.push_back(write_string_field(1, s.name));
    if (s.has_title || !s.title.empty()) parts.push_back(write_string_field(2, s.title));
    if (s.has_description || !s.description.empty()) parts.push_back(write_string_field(3, s.description));
    if (s.has_mana_cost) parts.push_back(write_varint_field(4, (uint64_t)s.mana_cost));
    if (s.has_min_damage) parts.push_back(write_varint_field(5, (uint64_t)s.min_damage));
    if (s.has_max_damage) parts.push_back(write_varint_field(6, (uint64_t)s.max_damage));
    for (const auto& r : s.raw_fields) parts.push_back(r);
    return concat(parts);
}

// ─── Quest ───────────────────────────────────────────────────────────────────

static Quest decode_quest(const std::vector<uint8_t>& buf) {
    Quest q;
    for (const auto& f : decode_message(buf)) {
        if (f.field_num == 1 && f.wire == 2) {
            q.name = std::string(f.value_bytes.begin(), f.value_bytes.end()); q.has_name = true;
        } else if (f.field_num == 2 && f.wire == 2) {
            q.title = std::string(f.value_bytes.begin(), f.value_bytes.end()); q.has_title = true;
        } else if (f.field_num == 3 && f.wire == 2) {
            q.follow_up_quest = std::string(f.value_bytes.begin(), f.value_bytes.end()); q.has_follow_up_quest = true;
        } else if (f.field_num == 4 && f.wire == 2) {
            q.map_location = std::string(f.value_bytes.begin(), f.value_bytes.end()); q.has_map_location = true;
        } else {
            q.raw_fields.push_back(f.raw);
        }
    }
    return q;
}

static std::vector<uint8_t> encode_quest(const Quest& q) {
    std::vector<std::vector<uint8_t>> parts;
    if (q.has_name || !q.name.empty()) parts.push_back(write_string_field(1, q.name));
    if (q.has_title || !q.title.empty()) parts.push_back(write_string_field(2, q.title));
    if (q.has_follow_up_quest || !q.follow_up_quest.empty()) parts.push_back(write_string_field(3, q.follow_up_quest));
    if (q.has_map_location || !q.map_location.empty()) parts.push_back(write_string_field(4, q.map_location));
    for (const auto& r : q.raw_fields) parts.push_back(r);
    return concat(parts);
}

// ─── EntityClass ─────────────────────────────────────────────────────────────

static EntityClass decode_entity_class(const std::vector<uint8_t>& buf) {
    EntityClass ec;
    for (const auto& f : decode_message(buf)) {
        if (f.field_num == 1 && f.wire == 2) {
            ec.name = std::string(f.value_bytes.begin(), f.value_bytes.end()); ec.has_name = true;
        } else if (f.field_num == 2 && f.wire == 2) {
            ec.title = std::string(f.value_bytes.begin(), f.value_bytes.end()); ec.has_title = true;
        } else if (f.field_num == 3 && f.wire == 0) {
            ec.level_hidden = (f.value_int != 0); ec.has_level_hidden = true;
        } else if (f.field_num == 4 && f.wire == 0) {
            ec.freezable = (f.value_int != 0); ec.has_freezable = true;
        } else if (f.field_num == 5 && f.wire == 0) {
            ec.stunnable = (f.value_int != 0); ec.has_stunnable = true;
        } else if (f.field_num == 6 && f.wire == 0) {
            ec.grabbable = (f.value_int != 0); ec.has_grabbable = true;
        } else if (f.field_num == 7 && f.wire == 5 && f.value_bytes.size() >= 4) {
            std::memcpy(&ec.magic_resistance, f.value_bytes.data(), 4);
            ec.has_magic_resistance = true;
        } else if (f.field_num == 8 && f.wire == 5 && f.value_bytes.size() >= 4) {
            std::memcpy(&ec.physical_resistance, f.value_bytes.data(), 4);
            ec.has_physical_resistance = true;
        } else {
            ec.raw_fields.push_back(f.raw);
        }
    }
    return ec;
}

static std::vector<uint8_t> encode_entity_class(const EntityClass& ec) {
    std::vector<std::vector<uint8_t>> parts;
    if (ec.has_name || !ec.name.empty()) parts.push_back(write_string_field(1, ec.name));
    if (ec.has_title || !ec.title.empty()) parts.push_back(write_string_field(2, ec.title));
    if (ec.has_level_hidden) parts.push_back(write_varint_field(3, ec.level_hidden ? 1 : 0));
    if (ec.has_freezable) parts.push_back(write_varint_field(4, ec.freezable ? 1 : 0));
    if (ec.has_stunnable) parts.push_back(write_varint_field(5, ec.stunnable ? 1 : 0));
    if (ec.has_grabbable) parts.push_back(write_varint_field(6, ec.grabbable ? 1 : 0));
    if (ec.has_magic_resistance) parts.push_back(write_float_field(7, ec.magic_resistance));
    if (ec.has_physical_resistance) parts.push_back(write_float_field(8, ec.physical_resistance));
    for (const auto& r : ec.raw_fields) parts.push_back(r);
    return concat(parts);
}

// ─── GuideTarget ─────────────────────────────────────────────────────────────

static GuideTarget::LevelObject decode_level_object(const std::vector<uint8_t>& buf) {
    GuideTarget::LevelObject lo;
    for (const auto& f : decode_message(buf)) {
        if (f.field_num == 1 && f.wire == 2) {
            lo.level_name = std::string(f.value_bytes.begin(), f.value_bytes.end());
        } else if (f.field_num == 2 && f.wire == 2) {
            lo.object_identifier = std::string(f.value_bytes.begin(), f.value_bytes.end());
        } else {
            lo.raw_fields.push_back(f.raw);
        }
    }
    return lo;
}

static std::vector<uint8_t> encode_level_object(const GuideTarget::LevelObject& lo) {
    std::vector<std::vector<uint8_t>> parts;
    if (!lo.level_name.empty()) parts.push_back(write_string_field(1, lo.level_name));
    if (!lo.object_identifier.empty()) parts.push_back(write_string_field(2, lo.object_identifier));
    for (const auto& r : lo.raw_fields) parts.push_back(r);
    return concat(parts);
}

static GuideTarget decode_guide_target(const std::vector<uint8_t>& buf) {
    GuideTarget gt;
    for (const auto& f : decode_message(buf)) {
        if (f.field_num == 1 && f.wire == 0) {
            gt.type = (int)f.value_int; gt.has_type = true;
        } else if (f.field_num == 2 && f.wire == 2) {
            gt.name = std::string(f.value_bytes.begin(), f.value_bytes.end()); gt.has_name = true;
        } else if (f.field_num == 3 && f.wire == 2) {
            gt.level_name = std::string(f.value_bytes.begin(), f.value_bytes.end()); gt.has_level_name = true;
        } else if (f.field_num == 4 && f.wire == 2) {
            gt.object_identifier = std::string(f.value_bytes.begin(), f.value_bytes.end()); gt.has_object_identifier = true;
        } else if (f.field_num == 5 && f.wire == 2) {
            gt.carry_object_identifier = std::string(f.value_bytes.begin(), f.value_bytes.end()); gt.has_carry_object_identifier = true;
        } else if (f.field_num == 6 && f.wire == 0) {
            gt.show_only_after_scene_load = (f.value_int != 0); gt.has_show_only_after_scene_load = true;
        } else if (f.field_num == 7 && f.wire == 2) {
            gt.portal_hint.push_back(decode_level_object(f.value_bytes));
        } else {
            gt.raw_fields.push_back(f.raw);
        }
    }
    return gt;
}

static std::vector<uint8_t> encode_guide_target(const GuideTarget& gt) {
    std::vector<std::vector<uint8_t>> parts;
    if (gt.has_type) parts.push_back(write_varint_field(1, (uint64_t)gt.type));
    if (gt.has_name || !gt.name.empty()) parts.push_back(write_string_field(2, gt.name));
    if (gt.has_level_name || !gt.level_name.empty()) parts.push_back(write_string_field(3, gt.level_name));
    if (gt.has_object_identifier || !gt.object_identifier.empty()) parts.push_back(write_string_field(4, gt.object_identifier));
    if (gt.has_carry_object_identifier || !gt.carry_object_identifier.empty()) parts.push_back(write_string_field(5, gt.carry_object_identifier));
    if (gt.has_show_only_after_scene_load) parts.push_back(write_varint_field(6, gt.show_only_after_scene_load ? 1 : 0));
    for (const auto& ph : gt.portal_hint) {
        auto ph_bytes = encode_level_object(ph);
        parts.push_back(write_bytes_field(7, ph_bytes));
    }
    for (const auto& r : gt.raw_fields) parts.push_back(r);
    return concat(parts);
}

// ─── GameData Root ───────────────────────────────────────────────────────────

GameData decode(const std::vector<uint8_t>& data) {
    GameData gd;
    for (const auto& f : decode_message(data)) {
        if (f.field_num == 1 && f.wire == 2) {
            gd.items.push_back(decode_item(f.value_bytes));
        } else if (f.field_num == 2 && f.wire == 2) {
            gd.skills.push_back(decode_skill(f.value_bytes));
        } else if (f.field_num == 3 && f.wire == 2) {
            gd.quests.push_back(decode_quest(f.value_bytes));
        } else if (f.field_num == 4 && f.wire == 2) {
            gd.entity_classes.push_back(decode_entity_class(f.value_bytes));
        } else if (f.field_num == 5 && f.wire == 2) {
            gd.guide_targets.push_back(decode_guide_target(f.value_bytes));
        } else {
            gd.raw_fields.push_back(f.raw);
        }
    }
    return gd;
}

GameData decode(const QByteArray& data) {
    std::vector<uint8_t> vec(data.begin(), data.end());
    return decode(vec);
}

std::vector<uint8_t> encode(const GameData& gd) {
    std::vector<std::vector<uint8_t>> parts;
    for (const auto& item : gd.items) {
        auto b = encode_item(item);
        parts.push_back(write_bytes_field(1, b));
    }
    for (const auto& skill : gd.skills) {
        auto b = encode_skill(skill);
        parts.push_back(write_bytes_field(2, b));
    }
    for (const auto& quest : gd.quests) {
        auto b = encode_quest(quest);
        parts.push_back(write_bytes_field(3, b));
    }
    for (const auto& ec : gd.entity_classes) {
        auto b = encode_entity_class(ec);
        parts.push_back(write_bytes_field(4, b));
    }
    for (const auto& gt : gd.guide_targets) {
        auto b = encode_guide_target(gt);
        parts.push_back(write_bytes_field(5, b));
    }
    for (const auto& r : gd.raw_fields) {
        parts.push_back(r);
    }
    return concat(parts);
}

QByteArray encode_bytes(const GameData& gd) {
    auto vec = encode(gd);
    return QByteArray(reinterpret_cast<const char*>(vec.data()), (qsizetype)vec.size());
}

} // namespace gamedata
