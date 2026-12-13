// A small JSON reader for Luz's manifests: the whole document into a tree, strings in UTF-8.
#pragma once
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace luz {

struct Json {
    enum class Type { Null, Bool, Number, String, Array, Object } type = Type::Null;
    bool boolean = false;
    double number = 0;
    std::string string;
    std::vector<Json> array;
    std::vector<std::pair<std::string, Json>> object;

    // The member KEY of an object, or null when it is none or this is no object.
    const Json* get(std::string_view key) const;
    // The member KEY when it is a string, else FALLBACK.
    std::string str(std::string_view key, std::string_view fallback = {}) const;
};

// Parses TEXT. False, with ERR set ("line 3: expected ':'"), when it is no JSON.
bool parseJson(std::string_view text, Json& out, std::string* err);

// Encodes S as a JSON string literal (including surrounding quotes).
std::string jsonQuote(std::string_view s);

// What Luz shows about a mod, from its <mod>.luz.json.
struct ManifestInfo {
    std::string name, author, version, description;
};

// Reads the manifest at PATH. False when it isn't there or isn't a Luz manifest; ERR says why.
bool readManifestInfo(const std::wstring& path, ManifestInfo& out, std::string* err);

}  // namespace luz
