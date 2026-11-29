#pragma once
// ============================================================================
// engine_catalog.h — Deterministic CaverEngine / FileRift / SDK Catalog Loader
//   Loads :/catalog/ruby_engine_catalog.json once and provides O(1) indexed
//   lookup for FileRiftLS, ScriptIDEWidget, and DocViewerDialog.
// ============================================================================

#include <QString>
#include <string>
#include <vector>
#include <unordered_map>

namespace ruby::database {

struct CatalogParam {
    std::string name;
    std::string type;
    bool optional = false;
    std::string default_val;
};

struct CatalogLuaApi {
    std::string id;
    std::string name;
    std::string full_name;
    std::string receiver;
    std::string call_style; // "dot", "method", "global"
    std::string context;    // "scene_lua", "mod_lua", "shared_mod_scene", "console_only"
    std::vector<std::string> availability;
    std::string signature;
    std::vector<CatalogParam> params;
    std::string return_type;
    std::vector<int> return_counts;
    std::vector<std::string> build_flags;
    std::vector<std::string> runtime_guards;
    std::string registration_provenance;
    std::string implementation_provenance;
    std::string summary;
    std::string description;
    std::string example;
    std::string overlay_provenance;
};

struct CatalogLuaEvent {
    std::string id;
    std::string name;
    std::string owner;
    std::string context;
    int arg_count = -1;
    std::string provenance;
};

struct CatalogComponentField {
    std::string name;
    int tag = 0;
    std::string label;
    std::string proto_type;
    std::string wire_type;
    std::string type_name;
    std::string schema_default;
    std::string runtime_default;
};

struct CatalogComponent {
    std::string id;
    std::string short_name;
    std::string class_name;
    std::vector<std::string> aliases;
    int extension_tag = 0;
    std::vector<CatalogComponentField> fields;
    std::string summary;
    std::string description;
    std::string example;
    std::string provenance;
};

struct CatalogEnumValue {
    std::string name;
    int number = 0;
};

struct CatalogEnum {
    std::string name;
    std::string fqn;
    std::vector<CatalogEnumValue> values;
};

struct CatalogCppPlugin {
    std::string id;
    std::string name;
    std::string ns;
    std::string kind;
    std::string signature;
    std::string provenance;
    std::string summary;
    std::string description;
    std::string example;
};

class EngineCatalog {
public:
    static EngineCatalog& instance();

    bool is_loaded() const { return m_loaded; }
    const std::string& catalog_version() const { return m_catalog_version; }

    const std::vector<CatalogLuaApi>& lua_apis() const { return m_lua_apis; }
    const std::vector<CatalogLuaEvent>& lua_events() const { return m_lua_events; }
    const std::vector<CatalogComponent>& components() const { return m_components; }
    const std::vector<CatalogEnum>& enums() const { return m_enums; }
    const std::vector<CatalogCppPlugin>& cpp_plugins() const { return m_cpp_plugins; }

    // Fast indexed queries
    std::vector<const CatalogLuaApi*> find_lua_by_receiver(const std::string& receiver) const;
    std::vector<const CatalogLuaApi*> find_lua_by_full_name(const std::string& full_name) const;
    std::vector<const CatalogLuaApi*> find_lua_by_name(const std::string& name) const;
    const std::vector<std::string>& lua_receivers() const { return m_receivers; }

    const CatalogComponent* find_component(const std::string& name_or_alias) const;
    const CatalogEnum* find_enum(const std::string& name) const;
    const CatalogCppPlugin* find_cpp_plugin(const std::string& name) const;

    // Provenance path resolution against local CAVER_ENGINE_PATH / RECAVER_SDK_PATH
    static bool resolve_provenance_location(const std::string& provenance,
                                            QString& out_abs_path,
                                            int& out_line);

    // Rich HTML formatting shared by Hover, Completion Details, and DocViewer
    std::string format_lua_html(const CatalogLuaApi& api) const;
    std::string format_component_html(const CatalogComponent& comp) const;
    std::string format_field_html(const CatalogComponent& comp, const CatalogComponentField& fld) const;
    std::string format_enum_html(const CatalogEnum& en) const;
    std::string format_cpp_html(const CatalogCppPlugin& cpp) const;

private:
    EngineCatalog();
    void load();

    bool m_loaded = false;
    std::string m_catalog_version;

    std::vector<CatalogLuaApi> m_lua_apis;
    std::vector<CatalogLuaEvent> m_lua_events;
    std::vector<CatalogComponent> m_components;
    std::vector<CatalogEnum> m_enums;
    std::vector<CatalogCppPlugin> m_cpp_plugins;

    std::vector<std::string> m_receivers;
    std::unordered_map<std::string, std::vector<size_t>> m_by_receiver;
    std::unordered_map<std::string, std::vector<size_t>> m_by_full_name;
    std::unordered_map<std::string, std::vector<size_t>> m_by_name;
    std::unordered_map<std::string, size_t> m_comp_by_alias;
    std::unordered_map<std::string, size_t> m_enum_by_name;
    std::unordered_map<std::string, size_t> m_cpp_by_name;
};

} // namespace ruby::database
