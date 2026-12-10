// ============================================================================
// scmap_codec.cpp — .scmap protobuf binary codec (ported faithfully from index.html)
// ============================================================================

#include "scmap_codec.h"
#include <stdexcept>
#include <cstring>

namespace scmap {

#if defined(RUBY_NATIVE_SCMAP)
ScMap decode(const QByteArray& data) {
    return Caver::MapEditor::Decode(data.toStdString());
}

ScMap decode(const std::vector<uint8_t>& data) {
    return Caver::MapEditor::Decode(std::string(data.begin(), data.end()));
}

QByteArray encode_bytes(const ScMap& map) {
    return QByteArray::fromStdString(Caver::MapEditor::Encode(map));
}

std::vector<uint8_t> encode(const ScMap& map) {
    const auto bytes = Caver::MapEditor::Encode(map);
    return {bytes.begin(), bytes.end()};
}
#else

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
    for (auto& p : parts) total += p.size();
    std::vector<uint8_t> out;
    out.reserve(total);
    for (auto& p : parts) out.insert(out.end(), p.begin(), p.end());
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

// A decoded field
struct Field {
    int field_num;
    int wire;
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

// ─── Portal ──────────────────────────────────────────────────────────────────

static Portal decode_portal(const std::vector<uint8_t>& buf) {
    Portal p;
    for (const auto& f : decode_message(buf)) {
        if (f.field_num == 1 && f.wire == 2)
            p.destination_name = std::string(f.value_bytes.begin(), f.value_bytes.end());
        else if (f.field_num == 2 && f.wire == 0) {
            p.direction = (int)f.value_int; p.has_direction = true;
        }
        else if (f.field_num == 3 && f.wire == 0) {
            p.pass_direction = (int)f.value_int; p.has_pass_direction = true;
        }
        else if (f.field_num == 4 && f.wire == 0) {
            p.ignore_in_positioning = (int)f.value_int; p.has_ignore_in_positioning = true;
        }
        else
            p.raw_fields.push_back(f.raw);
    }
    return p;
}

static std::vector<uint8_t> encode_portal(const Portal& p) {
    std::vector<std::vector<uint8_t>> parts;
    if (!p.destination_name.empty())
        parts.push_back(write_string_field(1, p.destination_name));
    if (p.has_direction)
        parts.push_back(write_varint_field(2, (uint64_t)p.direction));
    if (p.has_pass_direction)
        parts.push_back(write_varint_field(3, (uint64_t)p.pass_direction));
    if (p.has_ignore_in_positioning)
        parts.push_back(write_varint_field(4, (uint64_t)p.ignore_in_positioning));
    for (const auto& r : p.raw_fields)
        parts.push_back(r);
    return concat(parts);
}

// ─── Node ────────────────────────────────────────────────────────────────────

static Node decode_node(const std::vector<uint8_t>& buf) {
    Node n;
    for (const auto& f : decode_message(buf)) {
        if      (f.field_num == 2 && f.wire == 2)
            n.level_name = std::string(f.value_bytes.begin(), f.value_bytes.end());
        else if (f.field_num == 3 && f.wire == 2)
            n.portals.push_back(decode_portal(f.value_bytes));
        else if (f.field_num == 4 && f.wire == 0) {
            n.type = (int)f.value_int; n.has_type = true;
        }
        else if (f.field_num == 5 && f.wire == 0) {
            n.hidden = (f.value_int != 0); n.has_hidden = true;
        }
        else if (f.field_num == 6 && f.wire == 0) {
            n.experience_level = (int)f.value_int; n.has_experience_level = true;
        }
        else if (f.field_num == 7 && f.wire == 2) {
            n.music = std::string(f.value_bytes.begin(), f.value_bytes.end()); n.has_music = true;
        }
        else if (f.field_num == 8 && f.wire == 0) {
            n.has_portal = (f.value_int != 0); n.has_has_portal = true;
        }
        else if (f.field_num == 9 && f.wire == 0) {
            n.num_treasures = (int)f.value_int; n.has_num_treasures = true;
        }
        else if (f.field_num == 10 && f.wire == 2) {
            n.title = std::string(f.value_bytes.begin(), f.value_bytes.end()); n.has_title = true;
        }
        else if (f.field_num == 11 && f.wire == 0) {
            n.ignore_in_statistics = (f.value_int != 0); n.has_ignore_in_stats = true;
        }
        else
            n.raw_fields.push_back(f.raw);
    }
    return n;
}

static std::vector<uint8_t> encode_node(const Node& n) {
    std::vector<std::vector<uint8_t>> parts;
    if (!n.level_name.empty())
        parts.push_back(write_string_field(2, n.level_name));
    for (const auto& p : n.portals) {
        auto pb = encode_portal(p);
        parts.push_back(write_bytes_field(3, pb));
    }
    if (n.has_type)
        parts.push_back(write_varint_field(4, (uint64_t)n.type));
    if (n.has_hidden)
        parts.push_back(write_varint_field(5, n.hidden ? 1 : 0));
    if (n.has_experience_level)
        parts.push_back(write_varint_field(6, (uint64_t)n.experience_level));
    if (n.has_music && !n.music.empty())
        parts.push_back(write_string_field(7, n.music));
    if (n.has_has_portal)
        parts.push_back(write_varint_field(8, n.has_portal ? 1 : 0));
    if (n.has_num_treasures)
        parts.push_back(write_varint_field(9, (uint64_t)n.num_treasures));
    if (n.has_title && !n.title.empty())
        parts.push_back(write_string_field(10, n.title));
    if (n.has_ignore_in_stats)
        parts.push_back(write_varint_field(11, n.ignore_in_statistics ? 1 : 0));
    for (const auto& r : n.raw_fields)
        parts.push_back(r);
    return concat(parts);
}

// ─── Zone ────────────────────────────────────────────────────────────────────

static Zone decode_zone(const std::vector<uint8_t>& buf) {
    Zone z;
    for (const auto& f : decode_message(buf)) {
        if      (f.field_num == 1 && f.wire == 2)
            z.name = std::string(f.value_bytes.begin(), f.value_bytes.end());
        else if (f.field_num == 2 && f.wire == 2) {
            z.title = std::string(f.value_bytes.begin(), f.value_bytes.end()); z.has_title = true;
        }
        else if (f.field_num == 3 && f.wire == 2)
            z.nodes.push_back(decode_node(f.value_bytes));
        else if (f.field_num == 4 && f.wire == 0) {
            z.experience_level = (int)f.value_int; z.has_experience_level = true;
        }
        else if (f.field_num == 5 && f.wire == 2) {
            z.music = std::string(f.value_bytes.begin(), f.value_bytes.end()); z.has_music = true;
        }
        else
            z.raw_fields.push_back(f.raw);
    }
    return z;
}

static std::vector<uint8_t> encode_zone(const Zone& z) {
    std::vector<std::vector<uint8_t>> parts;
    if (!z.name.empty())
        parts.push_back(write_string_field(1, z.name));
    if (z.has_title && !z.title.empty())
        parts.push_back(write_string_field(2, z.title));
    for (const auto& n : z.nodes) {
        auto nb = encode_node(n);
        parts.push_back(write_bytes_field(3, nb));
    }
    if (z.has_experience_level)
        parts.push_back(write_varint_field(4, (uint64_t)z.experience_level));
    if (z.has_music && !z.music.empty())
        parts.push_back(write_string_field(5, z.music));
    for (const auto& r : z.raw_fields)
        parts.push_back(r);
    return concat(parts);
}

// ─── Top-level ScMap ─────────────────────────────────────────────────────────

ScMap decode(const std::vector<uint8_t>& data) {
    ScMap m;
    for (const auto& f : decode_message(data)) {
        if (f.field_num == 2 && f.wire == 2)
            m.zones.push_back(decode_zone(f.value_bytes));
        else
            m.raw_fields.push_back(f.raw);
    }
    return m;
}

ScMap decode(const QByteArray& data) {
    std::vector<uint8_t> v(
        reinterpret_cast<const uint8_t*>(data.constData()),
        reinterpret_cast<const uint8_t*>(data.constData()) + data.size()
    );
    return decode(v);
}

std::vector<uint8_t> encode(const ScMap& map) {
    std::vector<std::vector<uint8_t>> parts;
    for (const auto& z : map.zones) {
        auto zb = encode_zone(z);
        parts.push_back(write_bytes_field(2, zb));
    }
    for (const auto& r : map.raw_fields)
        parts.push_back(r);
    return concat(parts);
}

QByteArray encode_bytes(const ScMap& map) {
    auto v = encode(map);
    return QByteArray(reinterpret_cast<const char*>(v.data()), (int)v.size());
}

#endif

} // namespace scmap
