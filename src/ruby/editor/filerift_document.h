#pragma once

#include "tools/filerift.h"

#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
#include "caver/editor/FileRift.h"
#endif

#include <stdexcept>

namespace ruby::filerift {

inline constexpr char NativeBanner[] = "# Caver FileRift: ";
inline constexpr char LegacyBanner[] = "## FileRift decoded";

inline bool HasNativeBanner(const std::string& text) {
    return text.compare(0, sizeof(NativeBanner) - 1, NativeBanner) == 0;
}

inline bool HasLegacyBanner(const std::string& text) {
    return text.compare(0, sizeof(LegacyBanner) - 1, LegacyBanner) == 0;
}

inline bool IsNativeDocument(const std::string& text, const std::string& type = {}) {
    if (HasNativeBanner(text))
        return true;
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
    if (Caver::FileRift::Supports(type) && !HasLegacyBanner(text)) {
        // Legacy FileRift uses capitalized field names. Preserve that path for
        // loose legacy source with no banner.
        auto first = text.find_first_not_of(" \t\r\n");
        while (first != std::string::npos && text[first] == '#') {
            first = text.find('\n', first);
            if (first != std::string::npos)
                first = text.find_first_not_of(" \t\r\n", first);
        }
        return first == std::string::npos || !(text[first] >= 'A' && text[first] <= 'Z');
    }
#endif
    return false;
}

inline bool HasDocumentBanner(const std::string& text) {
    return HasNativeBanner(text) || HasLegacyBanner(text);
}

inline bool IsSourcePath(const std::string& path) {
    const auto extension = path.find_last_of('.');
    if (extension == std::string::npos)
        return false;
    const auto suffix = ::filerift::normalize_filetype(path.substr(extension));
    return suffix == "rift" || suffix == "filerift";
}

inline bool SupportsDocument(const std::string& type) {
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
    if (Caver::FileRift::Supports(::filerift::normalize_filetype(type)))
        return true;
#endif
    return ::filerift::is_supported_filetype(type);
}

inline std::string DetectDocumentType(const std::string& path, const std::string& text = {}) {
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
    if (const auto type = Caver::FileRift::DocumentType(text); !type.empty())
        return type;
    auto candidate = path;
    for (;;) {
        const auto extension = candidate.find_last_of('.');
        const auto separator = candidate.find_last_of("/\\");
        if (extension == std::string::npos || (separator != std::string::npos && separator > extension))
            break;
        const auto type = ::filerift::normalize_filetype(candidate.substr(extension));
        if (Caver::FileRift::Supports(type))
            return type;
        if (type != "md" && type != "rift" && type != "filerift")
            break;
        candidate.resize(extension);
    }
#endif
    return ::filerift::detect_filetype(path, text);
}

inline std::string DecodeDocument(const std::string& bytes, const std::string& type,
                                  std::string* error = nullptr) {
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
    const auto schema = ::filerift::normalize_filetype(type);
    if (Caver::FileRift::Supports(schema)) {
        std::string output;
        std::string reason;
        if (Caver::FileRift::ExportSource(bytes, schema, output, &reason)) {
            if (error) error->clear();
            return output;
        }
        if (!error)
            throw std::runtime_error(reason);
        *error = reason;
        return {};
    }
#endif
    auto output = ::filerift::decode_protobuf(bytes, type, error);
    if (!output.empty() && !HasDocumentBanner(output))
        output = "## FileRift decoded Swordigo file type: " + type + "\n\n" + output;
    return output;
}

inline std::string EncodeDocument(const std::string& text, const std::string& type) {
    if (IsNativeDocument(text, type)) {
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
        std::string output;
        std::string reason;
        const auto schema = type.empty() ? Caver::FileRift::DocumentType(text)
                                         : ::filerift::normalize_filetype(type);
        const bool ok = HasNativeBanner(text)
            ? Caver::FileRift::ImportMarkdown(text, schema, output, &reason)
            : Caver::FileRift::ImportSource(text, schema, output, &reason);
        if (ok)
            return output;
        throw std::runtime_error(reason);
#else
        throw std::runtime_error("This FileRift document requires the ReCaver schemas");
#endif
    }

    size_t start = 0;
    while (text.compare(start, sizeof(LegacyBanner) - 1, LegacyBanner) == 0) {
        const auto newline = text.find('\n', start);
        if (newline == std::string::npos)
            return {};
        start = text.find_first_not_of(" \t\r\n", newline + 1);
        if (start == std::string::npos)
            return {};
    }
    return ::filerift::recode_markup(text.substr(start), type);
}

inline std::string EditorSource(const std::string& text, const std::string& type) {
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
    if (HasNativeBanner(text)) {
        std::string source;
        if (Caver::FileRift::UnwrapSourceMarkdown(text, source))
            return source;
        std::string bytes;
        if (Caver::FileRift::ImportMarkdown(text, type, bytes) &&
            Caver::FileRift::ExportSource(bytes, type, source))
            return source;
    }
#endif
    return text;
}

inline std::string MarkdownForSource(const std::string& text, const std::string& type) {
    EncodeDocument(text, type);
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
    if (IsNativeDocument(text, type) && !HasNativeBanner(text))
        return Caver::FileRift::WrapSourceMarkdown(text, type);
#endif
    return text;
}

inline std::string RawProtobuf(const std::string& bytes, const std::string& type) {
#if AEVORA_HAS_RECAVER || defined(CAVER_MOBILE_EDITOR)
    std::string markdown, error;
    if (Caver::FileRift::ExportMarkdown(bytes, type, markdown, &error)) {
        const auto start = markdown.find("\n", markdown.find("```textproto"));
        const auto end = markdown.rfind("```");
        return markdown.substr(start + 1, end - start - 1);
    }
    throw std::runtime_error(error);
#else
    return DecodeDocument(bytes, type);
#endif
}

} // namespace ruby::filerift
