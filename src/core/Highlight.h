/************************************************************************
 *
 *  xmdv - Code Highlighting
 *
 *  FILE:      Highlight.h
 *
 *  PURPOSE:   Splits the text of a fenced code block into coloured runs
 *             (keywords, strings, comments, numbers ...) for the common
 *             languages named after the opening fence. It is a lexer, not a
 *             parser: good enough to read code, and it never fails; a
 *             language it does not know comes back as one plain run.
 *             Counterpart of WinMDV src/highlight.h.
 *
 *  Update:    2026.11 Ported from WinMDV
 *
 ************************************************************************/

#pragma once

#include <cstddef>
#include <string_view>
#include <vector>

namespace xmdv::core {

enum class Token { Plain, Keyword, String, Comment, Number, Function, Type, Added, Removed };

struct TokenRun {
    std::size_t length;         // code points
    Token token;
};

// The runs cover `code` exactly, in order. `language` is the fence's info
// word ("cpp", "Python", "ps1" ...), matched without regard to case.
std::vector<TokenRun> Highlight(std::string_view language, std::u32string_view code);

} // namespace xmdv::core
