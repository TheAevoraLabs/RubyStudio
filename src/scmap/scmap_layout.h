#pragma once
// ============================================================================
// scmap_layout.h — Map node layout algorithm (ported from JS editor)
// ============================================================================

#include "scmap_codec.h"
#include <QString>
#include <vector>
#include <unordered_map>
#include <string>
#include <tuple>

namespace scmap {

struct LayoutNode {
    QString id;
    QString zone;
    QString title;
    int type        = 0;
    bool hidden     = false;
    bool has_portal = false;
    int treasures   = 0;
    QString parent;
    int hid_idx     = 0;
    bool unreachable= false;
    double x = 0, y = 0;

    QString positioned_from;
    std::size_t portal_index = 0;

    Node* source_node = nullptr;
    Zone* source_zone = nullptr;
};

struct LayoutEdge {
    QString a, b;
    bool forward = true;
    bool backward = true;
    bool draws_in_game = true;
};

struct Layout {
    std::vector<LayoutNode>  nodes;
    std::vector<LayoutEdge>  edges;
    std::vector<LayoutEdge>  game_edges;
    std::unordered_map<std::string, LayoutNode*> by_name;
#if defined(RUBY_NATIVE_SCMAP)
    std::vector<Caver::MapEditor::Issue> issues;
#endif
    std::vector<std::tuple<std::string, std::string, int>> zones; // name, title, count
};

Layout compute(ScMap& map);

} // namespace scmap
