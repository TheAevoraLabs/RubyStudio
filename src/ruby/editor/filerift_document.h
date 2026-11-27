#pragma once

#include "tools/filerift.h"

#if AEVORA_HAS_RECAVER
#include "caver/editor/FileRift.h"
#endif

#include <stdexcept>

namespace ruby::filerift {

inline constexpr char NativeBanner[] = "# Caver FileRift: ";
inline constexpr char LegacyBanner[] = "## FileRift decoded";

inline bool IsNativeDocument(const std::string& text) {
    return text.compare(0, sizeof(NativeBanner) - 1, NativeBanner) == 0;
}

inline bool HasDocumentBanner(const std::string& text) {
    return IsNativeDocument(text) || text.compare(0, sizeof(LegacyBanner) - 1, LegacyBanner) == 0;
}

inline std::string DetectDocumentType(const std::string& path, const std::string& text = {}) {
#if AEVORA_HAS_RECAVER
    if (const auto type = Caver::FileRift::DocumentType(text); !type.empty())
        return type;
    const auto extension = path.find_last_of('.');
    if (extension != std::string::npos) {
        const auto type = ::filerift::normalize_filetype(path.substr(extension));
        if (Caver::FileRift::Supports(type))
            return type;
    }
#endif
    return ::filerift::detect_filetype(path, text);
}

inline std::string DecodeDocument(const std::string& bytes, const std::string& type,
                                  std::string* error = nullptr) {
#if AEVORA_HAS_RECAVER
    const auto schema = ::filerift::normalize_filetype(type);
    if (Caver::FileRift::Supports(schema)) {
        std::string output;
        std::string reason;
        if (Caver::FileRift::ExportMarkdown(bytes, schema, output, &reason)) {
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
    if (IsNativeDocument(text)) {
#if AEVORA_HAS_RECAVER
        std::string output;
        std::string reason;
        const auto schema = type.empty() ? Caver::FileRift::DocumentType(text)
                                         : ::filerift::normalize_filetype(type);
        if (Caver::FileRift::ImportMarkdown(text, schema, output, &reason))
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

} // namespace ruby::filerift
