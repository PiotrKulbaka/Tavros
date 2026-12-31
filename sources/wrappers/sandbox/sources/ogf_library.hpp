#pragma once

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

// Files on the disk: the search of models and of their motions. All strings are UTF-8
namespace tavros::sandbox::ogf
{
    using file_data = std::vector<std::byte>;

    inline std::filesystem::path to_path(std::string_view utf8)
    {
        return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
    }

    inline std::string to_utf8(const std::filesystem::path& path)
    {
        const auto s = path.generic_u8string();
        return {s.begin(), s.end()};
    }

    inline std::string to_lower(std::string s)
    {
        for (char& c : s) {
            if (c >= 'A' && c <= 'Z') {
                c = static_cast<char>(c - 'A' + 'a');
            }
        }
        return s;
    }

    inline std::string trim(std::string_view s)
    {
        constexpr std::string_view k_junk = " \t\r\n\"";
        const auto                 first = s.find_first_not_of(k_junk);
        if (first == std::string_view::npos) {
            return {};
        }
        return std::string(s.substr(first, s.find_last_not_of(k_junk) - first + 1));
    }

    /// Empty if the file cannot be read
    inline file_data read_file(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            return {};
        }
        const auto size = static_cast<std::streamoff>(file.tellg());
        if (size <= 0) {
            return {};
        }
        file_data data(static_cast<std::size_t>(size));
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(data.data()), size)) {
            return {};
        }
        return data;
    }

    /// Every .ogf in the folder and its subfolders, paths relative to the root, sorted
    inline std::vector<std::string> scan_models(const std::filesystem::path& root)
    {
        namespace fs = std::filesystem;
        std::vector<std::string>         found;
        std::error_code                  ec;
        fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec);
        for (; !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
            std::error_code entry_error;
            if (it->is_regular_file(entry_error) && to_lower(to_utf8(it->path().extension())) == ".ogf") {
                found.push_back(to_utf8(it->path().lexically_relative(root)));
            }
        }
        std::sort(found.begin(), found.end());
        return found;
    }

    // '*' matches any sequence of characters
    inline bool wildcard_match(std::string_view pattern, std::string_view text) noexcept
    {
        std::size_t p = 0, t = 0, star = std::string_view::npos, mark = 0;
        while (t < text.size()) {
            if (p < pattern.size() && pattern[p] == '*') {
                star = p++;
                mark = t;
            } else if (p < pattern.size() && pattern[p] == text[t]) {
                ++p;
                ++t;
            } else if (star != std::string_view::npos) {
                p = star + 1;
                t = ++mark;
            } else {
                return false;
            }
        }
        while (p < pattern.size() && pattern[p] == '*') {
            ++p;
        }
        return p == pattern.size();
    }

    /**
     * @brief Finds the .omf files of a motion reference of a model.
     * @details The reference is relative to the "meshes" folder of the game, so the folder of the model
     *          and all folders above it are tried, each with and without "meshes".
     */
    inline std::vector<std::filesystem::path> find_motion_files(std::string ref, const std::filesystem::path& model_path)
    {
        namespace fs = std::filesystem;
        std::replace(ref.begin(), ref.end(), '\\', '/');
        const fs::path relative = to_path(ref + ".omf");

        std::vector<fs::path> found;
        std::error_code       ec;
        for (fs::path dir = model_path.parent_path();; dir = dir.parent_path()) {
            for (const fs::path& base : {dir, dir / "meshes"}) {
                if (ref.find('*') == std::string::npos) {
                    if (fs::is_regular_file(base / relative, ec)) {
                        found.push_back(base / relative);
                    }
                } else {
                    const std::string      mask = to_lower(to_utf8(relative.filename()));
                    fs::directory_iterator it(base / relative.parent_path(), ec);
                    for (; !ec && it != fs::directory_iterator(); it.increment(ec)) {
                        if (wildcard_match(mask, to_lower(to_utf8(it->path().filename())))) {
                            found.push_back(it->path());
                        }
                    }
                }
                if (!found.empty()) {
                    std::sort(found.begin(), found.end());
                    return found;
                }
            }
            if (dir == dir.parent_path() || dir.empty()) {
                return found;
            }
        }
    }
} // namespace tavros::sandbox::ogf
