#pragma once
// ============================================================================
// scmap_codec.h — .scmap protobuf binary codec (ported faithfully from index.html)
// ============================================================================

#include <vector>
#include <string>
#include <cstdint>
#include <QByteArray>

#if defined(RUBY_CAVER) || defined(AEVORA_HAS_RECAVER)
#define RUBY_NATIVE_SCMAP 1
#include "caver/editor/MapEditorDocument.h"
#endif

namespace scmap {

#if defined(RUBY_NATIVE_SCMAP)
using Portal = Caver::MapEditor::Portal;
using Node = Caver::MapEditor::Node;
using Zone = Caver::MapEditor::Zone;
using ScMap = Caver::MapEditor::Document;
#else

using RawField = std::vector<uint8_t>;

struct Portal {
    std::string destination_name;
    int direction            = 0;   // 1=E,2=NE,3=N,4=NW,5=W,6=SW,7=S,8=SE
    int pass_direction       = -1;  // -1=unset, 0=both, 1=fwd, 2=bwd
    int ignore_in_positioning = -1; // -1=unset, 0=false, 1=true

    bool has_direction               = false;
    bool has_pass_direction          = false;
    bool has_ignore_in_positioning   = false;
    std::vector<RawField> raw_fields;
};

struct Node {
    std::string level_name;
    std::vector<Portal> portals;
    int  type                   = 0;
    bool hidden                 = false;
    int  experience_level       = -1;   // -1 = not set
    std::string music;
    bool has_portal             = false;
    int  num_treasures          = 0;
    std::string title;
    bool ignore_in_statistics   = false;

    bool has_type               = false;
    bool has_hidden             = false;
    bool has_experience_level   = false;
    bool has_music              = false;
    bool has_has_portal         = false;
    bool has_num_treasures      = false;
    bool has_title              = false;
    bool has_ignore_in_stats    = false;
    std::vector<RawField> raw_fields;
};

struct Zone {
    std::string name;
    std::string title;
    bool has_title              = false;
    std::vector<Node> nodes;
    int  experience_level       = -1;
    bool has_experience_level   = false;
    std::string music;
    bool has_music              = false;
    std::vector<RawField> raw_fields;
};

struct ScMap {
    std::vector<Zone> zones;
    std::vector<RawField> raw_fields;
};

#endif

ScMap decode(const std::vector<uint8_t>& data);
ScMap decode(const QByteArray& data);

std::vector<uint8_t> encode(const ScMap& map);
QByteArray encode_bytes(const ScMap& map);

} // namespace scmap
