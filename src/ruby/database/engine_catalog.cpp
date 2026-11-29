#include "engine_catalog.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <unordered_set>

namespace ruby::database {

namespace {
std::string to_lower(const std::string& s) {
    std::string out = s;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

std::string html_escape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 16);
    for (char c : s) {
        switch (c) {
        case '&': out += "&amp;"; break;
        case '<': out += "&lt;"; break;
        case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break;
        default: out += c; break;
        }
    }
    return out;
}

std::string join_str(const std::vector<std::string>& v, const char* sep) {
    std::string out;
    for (size_t i = 0; i < v.size(); ++i) {
        if (i > 0) out += sep;
        out += v[i];
    }
    return out;
}
} // namespace

EngineCatalog& EngineCatalog::instance() {
    static EngineCatalog s_inst;
    return s_inst;
}

EngineCatalog::EngineCatalog() {
    load();
}

void EngineCatalog::load() {
    QFile f(QStringLiteral(":/catalog/ruby_engine_catalog.json"));
    if (!f.open(QIODevice::ReadOnly)) {
        return;
    }
    const QByteArray raw = f.readAll();
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(raw, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return;
    }

    const QJsonObject root = doc.object();
    m_catalog_version = root.value(QStringLiteral("catalog_version")).toString().toStdString();

    std::unordered_set<std::string> rec_set;
    const QJsonArray luaArr = root.value(QStringLiteral("lua_apis")).toArray();
    m_lua_apis.reserve(static_cast<size_t>(luaArr.size()));
    for (const QJsonValue& v : luaArr) {
        const QJsonObject o = v.toObject();
        CatalogLuaApi api;
        api.id = o.value(QStringLiteral("id")).toString().toStdString();
        api.name = o.value(QStringLiteral("name")).toString().toStdString();
        api.full_name = o.value(QStringLiteral("full_name")).toString().toStdString();
        api.receiver = o.value(QStringLiteral("receiver")).toString().toStdString();
        api.call_style = o.value(QStringLiteral("call_style")).toString().toStdString();
        api.context = o.value(QStringLiteral("context")).toString().toStdString();
        for (const QJsonValue& av : o.value(QStringLiteral("availability")).toArray())
            api.availability.push_back(av.toString().toStdString());
        api.signature = o.value(QStringLiteral("signature")).toString().toStdString();
        for (const QJsonValue& pv : o.value(QStringLiteral("params")).toArray()) {
            const QJsonObject po = pv.toObject();
            CatalogParam p;
            p.name = po.value(QStringLiteral("name")).toString().toStdString();
            p.type = po.value(QStringLiteral("type")).toString().toStdString();
            p.optional = po.value(QStringLiteral("optional")).toBool();
            p.default_val = po.value(QStringLiteral("default")).toString().toStdString();
            api.params.push_back(std::move(p));
        }
        api.return_type = o.value(QStringLiteral("return_type")).toString().toStdString();
        for (const QJsonValue& rc : o.value(QStringLiteral("return_counts")).toArray())
            api.return_counts.push_back(rc.toInt());
        for (const QJsonValue& bf : o.value(QStringLiteral("build_flags")).toArray())
            api.build_flags.push_back(bf.toString().toStdString());
        for (const QJsonValue& rg : o.value(QStringLiteral("runtime_guards")).toArray())
            api.runtime_guards.push_back(rg.toString().toStdString());
        api.registration_provenance = o.value(QStringLiteral("registration_provenance")).toString().toStdString();
        api.implementation_provenance = o.value(QStringLiteral("implementation_provenance")).toString().toStdString();
        api.summary = o.value(QStringLiteral("summary")).toString().toStdString();
        api.description = o.value(QStringLiteral("description")).toString().toStdString();
        api.example = o.value(QStringLiteral("example")).toString().toStdString();
        api.overlay_provenance = o.value(QStringLiteral("overlay_provenance")).toString().toStdString();

        const size_t idx = m_lua_apis.size();
        m_by_receiver[to_lower(api.receiver)].push_back(idx);
        m_by_full_name[to_lower(api.full_name)].push_back(idx);
        m_by_name[to_lower(api.name)].push_back(idx);
        if (!api.receiver.empty() && rec_set.insert(api.receiver).second) {
            m_receivers.push_back(api.receiver);
        }
        m_lua_apis.push_back(std::move(api));
    }
    std::sort(m_receivers.begin(), m_receivers.end());

    const QJsonArray evArr = root.value(QStringLiteral("lua_events")).toArray();
    m_lua_events.reserve(static_cast<size_t>(evArr.size()));
    for (const QJsonValue& v : evArr) {
        const QJsonObject o = v.toObject();
        CatalogLuaEvent ev;
        ev.id = o.value(QStringLiteral("id")).toString().toStdString();
        ev.name = o.value(QStringLiteral("name")).toString().toStdString();
        ev.owner = o.value(QStringLiteral("owner")).toString().toStdString();
        ev.context = o.value(QStringLiteral("context")).toString().toStdString();
        ev.arg_count = o.value(QStringLiteral("arg_count")).toInt(-1);
        ev.provenance = o.value(QStringLiteral("provenance")).toString().toStdString();
        m_lua_events.push_back(std::move(ev));
    }

    const QJsonArray compArr = root.value(QStringLiteral("components")).toArray();
    m_components.reserve(static_cast<size_t>(compArr.size()));
    for (const QJsonValue& v : compArr) {
        const QJsonObject o = v.toObject();
        CatalogComponent c;
        c.id = o.value(QStringLiteral("id")).toString().toStdString();
        c.short_name = o.value(QStringLiteral("short_name")).toString().toStdString();
        c.class_name = o.value(QStringLiteral("class_name")).toString().toStdString();
        for (const QJsonValue& al : o.value(QStringLiteral("aliases")).toArray())
            c.aliases.push_back(al.toString().toStdString());
        c.extension_tag = o.value(QStringLiteral("extension_tag")).toInt(0);
        for (const QJsonValue& fv : o.value(QStringLiteral("fields")).toArray()) {
            const QJsonObject fo = fv.toObject();
            CatalogComponentField fld;
            fld.name = fo.value(QStringLiteral("name")).toString().toStdString();
            fld.tag = fo.value(QStringLiteral("tag")).toInt(0);
            fld.label = fo.value(QStringLiteral("label")).toString().toStdString();
            fld.proto_type = fo.value(QStringLiteral("proto_type")).toString().toStdString();
            fld.wire_type = fo.value(QStringLiteral("wire_type")).toString().toStdString();
            fld.type_name = fo.value(QStringLiteral("type_name")).toString().toStdString();
            fld.schema_default = fo.value(QStringLiteral("schema_default")).toString().toStdString();
            fld.runtime_default = fo.value(QStringLiteral("runtime_default")).toString().toStdString();
            c.fields.push_back(std::move(fld));
        }
        c.summary = o.value(QStringLiteral("summary")).toString().toStdString();
        c.description = o.value(QStringLiteral("description")).toString().toStdString();
        c.example = o.value(QStringLiteral("example")).toString().toStdString();
        c.provenance = o.value(QStringLiteral("provenance")).toString().toStdString();

        const size_t idx = m_components.size();
        for (const auto& al : c.aliases) {
            m_comp_by_alias[to_lower(al)] = idx;
        }
        m_components.push_back(std::move(c));
    }

    const QJsonArray enumArr = root.value(QStringLiteral("enums")).toArray();
    m_enums.reserve(static_cast<size_t>(enumArr.size()));
    for (const QJsonValue& v : enumArr) {
        const QJsonObject o = v.toObject();
        CatalogEnum en;
        en.name = o.value(QStringLiteral("name")).toString().toStdString();
        en.fqn = o.value(QStringLiteral("fqn")).toString().toStdString();
        for (const QJsonValue& vv : o.value(QStringLiteral("values")).toArray()) {
            const QJsonObject vo = vv.toObject();
            en.values.push_back({
                vo.value(QStringLiteral("name")).toString().toStdString(),
                vo.value(QStringLiteral("number")).toInt(0)
            });
        }
        const size_t idx = m_enums.size();
        m_enum_by_name[to_lower(en.name)] = idx;
        m_enums.push_back(std::move(en));
    }

    const QJsonArray cppArr = root.value(QStringLiteral("cpp_plugins")).toArray();
    m_cpp_plugins.reserve(static_cast<size_t>(cppArr.size()));
    for (const QJsonValue& v : cppArr) {
        const QJsonObject o = v.toObject();
        CatalogCppPlugin cpp;
        cpp.id = o.value(QStringLiteral("id")).toString().toStdString();
        cpp.name = o.value(QStringLiteral("name")).toString().toStdString();
        cpp.ns = o.value(QStringLiteral("namespace")).toString().toStdString();
        cpp.kind = o.value(QStringLiteral("kind")).toString().toStdString();
        cpp.signature = o.value(QStringLiteral("signature")).toString().toStdString();
        cpp.provenance = o.value(QStringLiteral("provenance")).toString().toStdString();
        cpp.summary = o.value(QStringLiteral("summary")).toString().toStdString();
        cpp.description = o.value(QStringLiteral("description")).toString().toStdString();
        cpp.example = o.value(QStringLiteral("example")).toString().toStdString();
        const size_t idx = m_cpp_plugins.size();
        m_cpp_by_name[to_lower(cpp.name)] = idx;
        m_cpp_plugins.push_back(std::move(cpp));
    }

    m_loaded = true;
}

std::vector<const CatalogLuaApi*> EngineCatalog::find_lua_by_receiver(const std::string& receiver) const {
    std::vector<const CatalogLuaApi*> out;
    auto it = m_by_receiver.find(to_lower(receiver));
    if (it != m_by_receiver.end()) {
        out.reserve(it->second.size());
        for (size_t idx : it->second) out.push_back(&m_lua_apis[idx]);
    }
    return out;
}

std::vector<const CatalogLuaApi*> EngineCatalog::find_lua_by_full_name(const std::string& full_name) const {
    std::vector<const CatalogLuaApi*> out;
    auto it = m_by_full_name.find(to_lower(full_name));
    if (it != m_by_full_name.end()) {
        out.reserve(it->second.size());
        for (size_t idx : it->second) out.push_back(&m_lua_apis[idx]);
    }
    return out;
}

std::vector<const CatalogLuaApi*> EngineCatalog::find_lua_by_name(const std::string& name) const {
    std::vector<const CatalogLuaApi*> out;
    auto it = m_by_name.find(to_lower(name));
    if (it != m_by_name.end()) {
        out.reserve(it->second.size());
        for (size_t idx : it->second) out.push_back(&m_lua_apis[idx]);
    }
    return out;
}

const CatalogComponent* EngineCatalog::find_component(const std::string& name_or_alias) const {
    auto it = m_comp_by_alias.find(to_lower(name_or_alias));
    if (it == m_comp_by_alias.end()) return nullptr;
    return &m_components[it->second];
}

const CatalogEnum* EngineCatalog::find_enum(const std::string& name) const {
    auto it = m_enum_by_name.find(to_lower(name));
    if (it == m_enum_by_name.end()) return nullptr;
    return &m_enums[it->second];
}

const CatalogCppPlugin* EngineCatalog::find_cpp_plugin(const std::string& name) const {
    auto it = m_cpp_by_name.find(to_lower(name));
    if (it == m_cpp_by_name.end()) return nullptr;
    return &m_cpp_plugins[it->second];
}

bool EngineCatalog::resolve_provenance_location(const std::string& provenance,
                                                QString& out_abs_path,
                                                int& out_line) {
    if (provenance.empty()) return false;
    const size_t colon = provenance.rfind(':');
    std::string rel = provenance;
    out_line = 1;
    if (colon != std::string::npos) {
        rel = provenance.substr(0, colon);
        try {
            out_line = std::max(1, std::stoi(provenance.substr(colon + 1)));
        } catch (...) {
            out_line = 1;
        }
    }

    QString qrel = QString::fromStdString(rel);
    QString root;
    if (qrel.startsWith(QStringLiteral("CaverEngine/"))) {
        qrel = qrel.mid(QStringLiteral("CaverEngine/").size());
        QByteArray env = qgetenv("CAVER_ENGINE_PATH");
        if (!env.isEmpty()) root = QString::fromUtf8(env);
#ifdef RUBY_CAVER_ENGINE_PATH
        if (root.isEmpty()) root = QStringLiteral(RUBY_CAVER_ENGINE_PATH);
#endif
    } else if (qrel.startsWith(QStringLiteral("ReCaver-SDK/"))) {
        qrel = qrel.mid(QStringLiteral("ReCaver-SDK/").size());
        QByteArray env = qgetenv("RECAVER_SDK_PATH");
        if (!env.isEmpty()) root = QString::fromUtf8(env);
#ifdef RUBY_RECAVER_SDK_PATH
        if (root.isEmpty()) root = QStringLiteral(RUBY_RECAVER_SDK_PATH);
#endif
    }
    if (root.isEmpty()) return false;
    const QString candidate = QDir(root).filePath(qrel);
    if (!QFileInfo::exists(candidate)) return false;
    out_abs_path = candidate;
    return true;
}

std::string EngineCatalog::format_lua_html(const CatalogLuaApi& api) const {
    std::ostringstream ss;
    ss << "<div style='font-family:monospace; font-size:13px; color:#61afef; font-weight:bold;'>"
       << html_escape(api.signature) << "</div>";
    ss << "<div style='font-size:11px; color:#98c379; margin-top:4px;'>"
       << "Context: <b>" << html_escape(join_str(api.availability, ", ")) << "</b>"
       << " &middot; Call: <code>" << html_escape(api.call_style) << "</code></div>";
    if (!api.summary.empty()) {
        ss << "<div style='margin-top:6px; color:#dcdfe4;'>" << html_escape(api.summary) << "</div>";
    }
    if (!api.description.empty()) {
        ss << "<div style='margin-top:4px; color:#abb2bf;'>" << html_escape(api.description) << "</div>";
    }
    if (!api.runtime_guards.empty()) {
        ss << "<div style='margin-top:6px; font-size:11px; color:#e5c07b;'>Guards: "
           << html_escape(join_str(api.runtime_guards, ", ")) << "</div>";
    }
    if (!api.build_flags.empty()) {
        ss << "<div style='margin-top:2px; font-size:11px; color:#d19a66;'>Build flags: "
           << html_escape(join_str(api.build_flags, ", ")) << "</div>";
    }
    if (!api.example.empty()) {
        ss << "<pre style='background:#181a1f; padding:6px 8px; border-radius:4px; margin-top:6px; color:#e5c07b;'>"
           << html_escape(api.example) << "</pre>";
    }
    ss << "<div style='margin-top:6px; font-size:10px; color:#7f848e;'>"
       << "Reg: " << html_escape(api.registration_provenance);
    if (!api.implementation_provenance.empty()) {
        ss << "<br/>Impl: " << html_escape(api.implementation_provenance);
    }
    ss << "</div>";
    return ss.str();
}

std::string EngineCatalog::format_component_html(const CatalogComponent& comp) const {
    std::ostringstream ss;
    ss << "<div style='font-size:13px; color:#e5c07b; font-weight:bold;'>Component: "
       << html_escape(comp.short_name) << " <span style='color:#7f848e;'>(" << html_escape(comp.class_name) << ")</span></div>";
    if (comp.extension_tag > 0) {
        ss << "<div style='font-size:11px; color:#98c379;'>Extension tag: " << comp.extension_tag
           << " &middot; Fields: " << comp.fields.size() << "</div>";
    }
    if (!comp.summary.empty()) {
        ss << "<div style='margin-top:6px; color:#dcdfe4;'>" << html_escape(comp.summary) << "</div>";
    }
    if (!comp.description.empty()) {
        ss << "<div style='margin-top:4px; color:#abb2bf;'>" << html_escape(comp.description) << "</div>";
    }
    ss << "<div style='margin-top:6px; font-size:10px; color:#7f848e;'>Provenance: "
       << html_escape(comp.provenance) << "</div>";
    return ss.str();
}

std::string EngineCatalog::format_field_html(const CatalogComponent& comp, const CatalogComponentField& fld) const {
    std::ostringstream ss;
    const std::string& t = fld.type_name.empty() ? fld.proto_type : fld.type_name;
    ss << "<div style='font-family:monospace; font-size:13px; color:#61afef; font-weight:bold;'>"
       << html_escape(comp.short_name) << "." << html_escape(fld.name) << " : " << html_escape(t) << "</div>";
    ss << "<div style='font-size:11px; color:#98c379; margin-top:4px;'>Tag: " << fld.tag
       << " &middot; Wire: " << html_escape(fld.wire_type)
       << " &middot; Label: " << html_escape(fld.label) << "</div>";
    if (!fld.schema_default.empty() || !fld.runtime_default.empty()) {
        ss << "<div style='font-size:11px; color:#abb2bf; margin-top:4px;'>";
        if (!fld.schema_default.empty()) ss << "Schema default: <code>" << html_escape(fld.schema_default) << "</code> ";
        if (!fld.runtime_default.empty()) ss << "Runtime default: <code>" << html_escape(fld.runtime_default) << "</code>";
        ss << "</div>";
    }
    return ss.str();
}

std::string EngineCatalog::format_enum_html(const CatalogEnum& en) const {
    std::ostringstream ss;
    ss << "<div style='font-size:13px; color:#c678dd; font-weight:bold;'>Enum " << html_escape(en.name) << "</div>";
    ss << "<div style='margin-top:4px; font-size:11px; color:#abb2bf;'>";
    for (size_t i = 0; i < en.values.size() && i < 12; ++i) {
        ss << "<code>" << html_escape(en.values[i].name) << "</code> = " << en.values[i].number << "<br/>";
    }
    if (en.values.size() > 12) ss << "... (" << en.values.size() << " values)";
    ss << "</div>";
    return ss.str();
}

std::string EngineCatalog::format_cpp_html(const CatalogCppPlugin& cpp) const {
    std::ostringstream ss;
    ss << "<div style='font-family:monospace; font-size:12px; color:#61afef; font-weight:bold;'>"
       << html_escape(cpp.signature) << "</div>";
    ss << "<div style='font-size:11px; color:#98c379; margin-top:4px;'>" << html_escape(cpp.ns)
       << " &middot; " << html_escape(cpp.kind) << "</div>";
    if (!cpp.description.empty()) {
        ss << "<div style='margin-top:4px; color:#abb2bf;'>" << html_escape(cpp.description) << "</div>";
    }
    ss << "<div style='margin-top:6px; font-size:10px; color:#7f848e;'>Provenance: "
       << html_escape(cpp.provenance) << "</div>";
    return ss.str();
}

} // namespace ruby::database
