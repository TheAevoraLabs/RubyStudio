// ============================================================================
// scmap_layout.cpp — Map node layout algorithm (ported from JS editor)
// ============================================================================
// DIR_VEC: direction -> unit step on canvas (y down).
// Game angles: E=0, then 45-degree steps counter-clockwise.
// const DIR_VEC={1:[1,0],2:[R2,-R2],3:[0,-1],4:[-R2,-R2],5:[-1,0],6:[-R2,R2],7:[0,1],8:[R2,R2]};

#include "scmap_layout.h"
#include <cmath>
#include <set>
#include <map>
#include <functional>

namespace scmap {

#if defined(RUBY_NATIVE_SCMAP)
Layout compute(ScMap& map) {
    auto preview = Caver::MapEditor::BuildPreview(map);
    Layout result;
    std::map<std::string, int> interiorIndices;
    std::size_t index = 0;
    for (auto& zone : map.zones) {
        result.zones.emplace_back(zone.name, zone.title, static_cast<int>(zone.nodes.size()));
        for (auto& node : zone.nodes) {
            const auto& placement = preview.nodes[index++];
            auto& entry = result.nodes.emplace_back();
            entry.id = QString::fromStdString(node.level_name);
            entry.zone = QString::fromStdString(zone.name);
            entry.title = QString::fromStdString(placement.title);
            if (entry.title.isEmpty())
                entry.title = entry.id;
            entry.type = node.type;
            entry.hidden = node.hidden;
            entry.has_portal = placement.hasPortal;
            entry.treasures = placement.treasures;
            entry.parent = QString::fromStdString(placement.parent);
            if (!entry.parent.isEmpty())
                entry.hid_idx = ++interiorIndices[placement.parent];
            entry.positioned_from = QString::fromStdString(placement.positionedFrom);
            entry.portal_index = placement.portalIndex;
            entry.unreachable = !placement.reached;
            entry.x = placement.x / 54.0;
            entry.y = -placement.y / 54.0;
            entry.source_node = &node;
            entry.source_zone = &zone;
        }
    }
    for (const auto& link : preview.links)
        result.edges.push_back({QString::fromStdString(link.from), QString::fromStdString(link.to),
                                link.forward, link.backward, link.drawsInGame});
    for (const auto& link : preview.gameLinks)
        result.game_edges.push_back({QString::fromStdString(link.from), QString::fromStdString(link.to),
                                     link.forward, link.backward, link.drawsInGame});
    for (auto& node : result.nodes)
        result.by_name[node.id.toStdString()] = &node;
    result.issues = std::move(preview.issues);
    return result;
}
#else
static constexpr double R2 = 0.7071067811865476; // 1/sqrt(2)

// direction index 1-8 -> {dx, dy}
static const std::pair<double,double> DIR_VEC[9] = {
    {0,0},          // 0 unused
    { 1,  0},       // 1 E
    { R2,-R2},      // 2 NE
    { 0, -1},       // 3 N
    {-R2,-R2},      // 4 NW
    {-1,  0},       // 5 W
    {-R2, R2},      // 6 SW
    { 0,  1},       // 7 S
    { R2, R2},      // 8 SE
};

Layout compute(ScMap& map) {
    // Collect all {node, zone} pairs
    struct Entry { Node* n; Zone* z; };
    std::vector<Entry> all;
    for (auto& z : map.zones)
        for (auto& n : z.nodes)
            all.push_back({&n, &z});

    // byName: level_name -> entry index
    std::map<std::string, int> by_name_idx;
    for (int i = 0; i < (int)all.size(); ++i) {
        const std::string& nm = all[i].n->level_name;
        if (by_name_idx.find(nm) == by_name_idx.end())
            by_name_idx[nm] = i;
    }

    // BFS/DFS to place nodes
    std::map<std::string, std::pair<double,double>> pos;
    std::map<std::string, std::string> parent_of;
    std::set<std::string>  visited;
    std::set<std::string>  unreachable_set;

    std::function<void(int)> rec = [&](int idx) {
        const std::string& cur = all[idx].n->level_name;
        auto& cp = pos.at(cur);
        for (const auto& pt : all[idx].n->portals) {
            if (pt.has_ignore_in_positioning && pt.ignore_in_positioning != 0) continue;
            auto it = by_name_idx.find(pt.destination_name);
            if (it == by_name_idx.end()) continue;
            const std::string& dn = pt.destination_name;
            if (visited.count(dn)) continue;
            visited.insert(dn);
            if (all[it->second].n->hidden) {
                parent_of[dn] = parent_of.count(cur) ? parent_of.at(cur) : cur;
                pos[dn] = cp;
            } else {
                int d = pt.direction;
                double dx = 1.0, dy = 0.0;
                if (d >= 1 && d <= 8) {
                    dx = DIR_VEC[d].first;
                    dy = DIR_VEC[d].second;
                } else {
                    const auto& portals = all[idx].n->portals;
                    size_t num_p = std::max<size_t>(1, portals.size());
                    size_t p_idx = 0;
                    for (size_t pi = 0; pi < portals.size(); ++pi) {
                        if (&portals[pi] == &pt) { p_idx = pi; break; }
                    }
                    double angle = (2.0 * 3.14159265358979323846 * p_idx) / num_p;
                    dx = std::cos(angle) * 1.5;
                    dy = std::sin(angle) * 1.5;
                }
                pos[dn] = {cp.first + dx, cp.second + dy};
            }
            rec(it->second);
        }
    };

    if (!all.empty()) {
        const std::string& first = all[0].n->level_name;
        visited.insert(first);
        pos[first] = {0.0, 0.0};
        rec(0);

        // Handle unreachable nodes in an organized 2D grid instead of a single horizontal line
        double max_y = 0;
        for (auto& [nm, p] : pos) max_y = std::max(max_y, p.second);
        int unreach_count = 0;
        for (int i = 0; i < (int)all.size(); ++i) {
            const std::string& nm = all[i].n->level_name;
            if (visited.count(nm)) continue;
            auto before = visited;
            visited.insert(nm);
            int col = unreach_count % 6;
            int row = unreach_count / 6;
            pos[nm] = {col * 2.2, max_y + 2.5 + row * 2.0};
            rec(i);
            unreach_count++;
            for (const auto& k : visited)
                if (!before.count(k)) unreachable_set.insert(k);
        }
    }

    // Count extra treasures from hidden children
    std::map<std::string, int> extra;
    for (const auto& e : all) {
        const std::string& nm = e.n->level_name;
        if (parent_of.count(nm)) {
            const std::string& par = parent_of.at(nm);
            extra[par] += e.n->num_treasures;
        }
    }

    // Build LayoutNode list
    std::map<std::string, int> hid_idx;
    Layout layout;
    for (auto& e : all) {
        Node* n = e.n;
        const std::string& nm = n->level_name;
        auto [px, py] = pos.count(nm) ? pos.at(nm) : std::make_pair(0.0, 0.0);

        int hi = 0;
        if (parent_of.count(nm)) {
            const std::string& par = parent_of.at(nm);
            hi = ++hid_idx[par];
        }

        LayoutNode ln;
        ln.id          = QString::fromStdString(nm);
        ln.zone        = QString::fromStdString(e.z->name);
        ln.title       = n->title.empty() ? ln.id : QString::fromStdString(n->title);
        ln.type        = n->type;
        ln.hidden      = n->hidden;
        ln.has_portal  = n->has_portal;
        ln.treasures   = n->num_treasures + (extra.count(nm) ? extra.at(nm) : 0);
        ln.parent      = parent_of.count(nm) ? QString::fromStdString(parent_of.at(nm)) : QString();
        ln.hid_idx     = hi;
        ln.unreachable = unreachable_set.count(nm) > 0;
        ln.x           = px;
        ln.y           = py;
        ln.source_node = n;
        ln.source_zone = e.z;
        layout.nodes.push_back(ln);
    }

    // Edges (unique pairs, undirected)
    std::set<std::string> seen_edges;
    for (const auto& e : all) {
        const std::string& a = e.n->level_name;
        for (const auto& pt : e.n->portals) {
            const std::string& b = pt.destination_name;
            if (b.empty() || !by_name_idx.count(b) || a == b) continue;
            std::string key = (a < b) ? (a + '\0' + b) : (b + '\0' + a);
            if (seen_edges.count(key)) continue;
            seen_edges.insert(key);
            LayoutEdge edge;
            edge.a = QString::fromStdString(a);
            edge.b = QString::fromStdString(b);
            layout.edges.push_back(edge);
        }
    }

    // Build by_name index
    for (auto& ln : layout.nodes)
        layout.by_name[ln.id.toStdString()] = &ln;

    // Zones summary
    for (const auto& z : map.zones) {
        layout.zones.emplace_back(z.name, z.title, (int)z.nodes.size());
    }

    return layout;
}

#endif

} // namespace scmap
