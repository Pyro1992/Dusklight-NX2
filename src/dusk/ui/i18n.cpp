#include "i18n.hpp"

#include <aurora/rmlui.hpp>

#include <algorithm>
#include <mutex>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "dusk/settings.h"

namespace dusk::ui::i18n {
namespace {

struct Entry {
    const char* en;
    const char* de;
};

constexpr Entry kGerman[] = {
#include "i18n_de.inc"
};

struct Pattern {
    std::vector<std::string_view> parts;  // literal text around each {}
    std::vector<std::string_view> outParts;
    size_t literalLength = 0;
};

struct Tables {
    std::unordered_map<std::string_view, std::string_view> exact;
    std::vector<Pattern> patterns;
};

std::vector<std::string_view> split_placeholders(std::string_view s) {
    std::vector<std::string_view> parts;
    size_t start = 0;
    for (size_t pos; (pos = s.find("{}", start)) != std::string_view::npos; start = pos + 2) {
        parts.push_back(s.substr(start, pos - start));
    }
    parts.push_back(s.substr(start));
    return parts;
}

const Tables& german() {
    static const Tables tables = [] {
        Tables t;
        for (const auto& e : kGerman) {
            std::string_view en = e.en;
            if (en.find("{}") == std::string_view::npos) {
                t.exact.emplace(en, e.de);
                continue;
            }
            Pattern p;
            p.parts = split_placeholders(en);
            p.outParts = split_placeholders(e.de);
            for (auto part : p.parts) {
                p.literalLength += part.size();
            }
            t.patterns.push_back(std::move(p));
        }
        // Prefer the most specific pattern.
        std::stable_sort(t.patterns.begin(), t.patterns.end(),
            [](const Pattern& a, const Pattern& b) { return a.literalLength > b.literalLength; });
        return t;
    }();
    return tables;
}

bool match_pattern(const Pattern& p, std::string_view in, std::string& out) {
    const auto& parts = p.parts;
    if (in.size() < p.literalLength || !in.starts_with(parts.front()) ||
        !in.ends_with(parts.back()))
    {
        return false;
    }
    std::vector<std::string_view> args;
    size_t pos = parts.front().size();
    const size_t end = in.size() - parts.back().size();
    if (pos > end) {
        return false;
    }
    for (size_t i = 1; i + 1 < parts.size(); ++i) {
        const size_t found = in.substr(0, end).find(parts[i], pos);
        if (parts[i].empty() || found == std::string_view::npos) {
            return false;
        }
        args.push_back(in.substr(pos, found - pos));
        pos = found + parts[i].size();
    }
    args.push_back(in.substr(pos, end - pos));
    out.clear();
    for (size_t i = 0; i < p.outParts.size(); ++i) {
        out += p.outParts[i];
        if (i < args.size() && i + 1 < p.outParts.size()) {
            out += args[i];
        }
    }
    return true;
}

bool translate_core(std::string_view in, std::string& out) {
    const auto& t = german();
    if (auto it = t.exact.find(in); it != t.exact.end()) {
        out.assign(it->second);
        return true;
    }
    for (const auto& p : t.patterns) {
        if (match_pattern(p, in, out)) {
            return true;
        }
    }
    return false;
}

bool german_active() {
    return getSettings().game.language.getValue() == GameLanguage::German;
}

constexpr std::string_view kSpace = " \t\r\n";

bool translate(const std::string& in, std::string& out) {
    if (!german_active() || in.empty() || in.find("{{") != std::string::npos) {
        return false;
    }
    const size_t first = in.find_first_not_of(kSpace);
    if (first == std::string::npos) {
        return false;
    }
    const size_t last = in.find_last_not_of(kSpace);
    const std::string_view core = std::string_view(in).substr(first, last - first + 1);

    static std::mutex mutex;
    static std::unordered_map<std::string, std::string> cache;
    static std::unordered_map<std::string, bool> misses;
    std::lock_guard lock(mutex);

    const std::string key(core);
    std::string translated;
    if (auto it = cache.find(key); it != cache.end()) {
        translated = it->second;
    } else if (misses.contains(key)) {
        return false;
    } else {
        if (cache.size() + misses.size() > 8192) {
            cache.clear();
            misses.clear();
        }
        if (!translate_core(core, translated)) {
            misses.emplace(key, true);
            return false;
        }
        cache.emplace(key, translated);
    }
    out.assign(in, 0, first);
    out += translated;
    out.append(in, last + 1);
    return true;
}

}  // namespace

void install() noexcept {
    aurora::rmlui::set_translator(&translate);
}

std::string tr(const std::string& text) {
    std::string out;
    return translate(text, out) ? out : text;
}

}  // namespace dusk::ui::i18n
