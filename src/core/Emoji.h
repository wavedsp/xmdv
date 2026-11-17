/************************************************************************
 *
 *  xmdv - Emoji Shortcodes
 *
 *  FILE:      Emoji.h
 *
 *  PURPOSE:   GitHub style :shortcode: emoji, for the few hundred names
 *             people actually type in READMEs and notes. Counterpart of
 *             WinMDV src/emoji.h.
 *
 *  Update:    2026.11 Ported from WinMDV
 *
 ************************************************************************/

#pragma once

#include <string>
#include <string_view>

namespace xmdv::core {

// The UTF-8 emoji for a shortcode name without its colons ("rocket"), or an
// empty view when the name is not known.
std::string_view Emoji(std::string_view name);

// Replaces every known :name: in UTF-8 `text`; unknown names and anything
// that only looks like one (a time such as 10:30:00) stay as they are.
std::string ReplaceEmoji(std::string_view text);

} // namespace xmdv::core
