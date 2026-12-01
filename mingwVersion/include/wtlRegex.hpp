#pragma once
/**
 * wtlRegex.hpp — 正则表达式模块（C++17）
 *
 * 仅暴露 re 命名空间接口，实现位于 src/source/wtlRegex.cpp。
 *
 * 使用：
 *   auto numbers = re::findAll(R"(\d+)", "abc123def456");
 */

#include <functional>
#include <regex>
#include <string>
#include <vector>

using std::string;
using std::vector;

namespace re
{
    /// Flags supported by the regex helper functions.
    enum ReFlags {
        IGNORECASE = 1,
        I = 1,
        MULTILINE = 2,
        M = 2,
        NOMODEL = 0
    };

    /// Escape regex metacharacters for literal matching.
    string escape(const string &pattern);

    /// Return all non-overlapping matches in text.
    vector<string> findAll(const string &pattern, const string &text, int flags = NOMODEL);

    /// Return the first match in text, or an empty string when none exists.
    string search(const string &pattern, const string &text, int flags = NOMODEL);

    /// Replace all matches with a replacement string.
    string sub(const string &pattern, const string &repl, const string &text, int flags = NOMODEL);

    /// Replace all matches using a callback.
    string sub(const string &pattern,
               std::function<string(const std::smatch&)> callback,
               const string &text,
               int flags = NOMODEL);
}
