/************************************************************************
 *
 *  xmdv - Code Highlighting
 *
 *  FILE:      Highlight.cpp
 *
 *  PURPOSE:   A table of language rules and one small lexer that applies
 *             them. Each language says how its comments and strings look
 *             and lists its keywords; a few switches cover the rest
 *             ($variables, @decorators, #directives, markup tags, YAML and
 *             INI keys). Diffs are coloured line by line. Port of WinMDV
 *             src/highlight.cpp.
 *
 *             The text is UTF-32, so run lengths are in the unit the
 *             window counts in: GtkTextBuffer offsets are code points. Rules and keywords are ASCII; characters past ASCII
 *             count as letters, so names in other scripts stay one word.
 *
 *  Update:    2026.11 Ported from WinMDV
 *
 ************************************************************************/

#include "core/Highlight.h"

#include <algorithm>
#include <string>
#include <unordered_set>

namespace xmdv::core {

namespace {

using Char = char32_t;
using View = std::basic_string_view<Char>;
using Text = std::basic_string<Char>;

struct Language {
    std::string_view names;         // space separated fence names
    std::string_view lineComment;   // "" when the language has none
    std::string_view lineComment2;
    std::string_view blockOpen;
    std::string_view blockClose;
    std::string_view quotes;        // characters that open a string
    Char escape = '\\';             // 0 when strings have no escape character
    bool ignoreCase = false;        // keywords match in any case
    bool variables = false;         // $name is a variable
    bool decorators = false;        // @name is a decorator or directive
    bool directives = false;        // # at the start of a line (C preprocessor)
    bool capitalTypes = false;      // Capitalised names are types
    bool dashedNames = false;       // Verb-Noun names are commands (PowerShell)
    bool markup = false;            // <tag attribute="value"> (XML, HTML)
    bool keys = false;              // "key:" at the start of a line (YAML)
    bool sections = false;          // [section] and "key =" lines (INI, TOML)
    bool tripleQuotes = false;      // """ and ''' strings (Python)
    std::string_view keywords;      // space separated
};

const Language Languages[] = {
    {"c cpp c++ cc cxx h hpp hxx hh ino cuda", "//", "", "/*", "*/", "\"'", '\\', false, false, false, true, false,
      false, false, false, false, false,
      "if else for while do switch case default break continue return goto try catch throw true false NULL "
      "nullptr new delete this const constexpr consteval constinit static extern inline volatile mutable "
      "auto void bool char wchar_t char8_t char16_t char32_t short int long float double signed unsigned "
      "struct class union enum namespace using typedef typename template public private protected "
      "virtual override final friend operator sizeof alignof decltype noexcept static_cast dynamic_cast "
      "const_cast reinterpret_cast static_assert concept requires co_await co_return co_yield export module import"},
    {"cs csharp c# cake", "//", "", "/*", "*/", "\"'", '\\', false, false, false, true, true,
      false, false, false, false, false,
      "if else for foreach while do switch case default break continue return goto try catch finally throw "
      "true false null new this base const static readonly void bool byte sbyte char short ushort int uint "
      "long ulong float double decimal string object dynamic var class struct record interface enum "
      "namespace using public private protected internal sealed abstract virtual override async await "
      "in out ref params is as typeof sizeof nameof lock yield get set init value where event delegate "
      "operator implicit explicit checked unchecked fixed unsafe stackalloc partial required with"},
    {"java kotlin kt scala groovy gradle", "//", "", "/*", "*/", "\"'", '\\', false, false, true, false, true,
      false, false, false, false, false,
      "if else for while do switch case default break continue return try catch finally throw throws "
      "true false null new this super const static final void boolean byte char short int long float "
      "double class interface enum extends implements package import public private protected abstract "
      "synchronized volatile transient native instanceof var val fun object when is in out data sealed "
      "open override companion lateinit def"},
    {"js javascript jsx mjs cjs ts typescript tsx node", "//", "", "/*", "*/", "\"'`", '\\', false, false,
      true, false, true, false, false, false, false, false,
      "if else for while do switch case default break continue return try catch finally throw "
      "true false null undefined new this super const let var function class extends import export from "
      "as async await yield typeof instanceof in of delete void static get set interface type enum "
      "implements private public protected readonly declare namespace keyof infer any unknown never "
      "string number boolean symbol bigint object"},
    {"json jsonc json5 geojson webmanifest", "//", "", "/*", "*/", "\"", '\\', false, false, false, false,
      false, false, false, false, false, false, "true false null"},
    {"py python python3 py3 gyp", "#", "", "", "", "\"'", '\\', false, false, true, false, true,
      false, false, false, false, true,
      "if elif else for while break continue return pass try except finally raise with as def class "
      "lambda yield import from global nonlocal assert del in is not and or True False None async await "
      "match case self print"},
    {"ps1 powershell pwsh ps psm1 psd1 posh", "#", "", "<#", "#>", "\"'", '`', true, true, false, false,
      false, true, false, false, false, false,
      "if elseif else for foreach while do until switch break continue return try catch finally throw "
      "trap function filter param begin process end class enum using in exit -eq -ne -gt -ge -lt -le "
      "-like -notlike -match -notmatch -contains -notcontains -in -notin -and -or -not -is -isnot -replace "
      "-split -join $true $false $null"},
    {"sh bash shell zsh ksh console shellsession terminal", "#", "", "", "", "\"'", '\\', false, true, false,
      false, false, false, false, false, false, false,
      "if then else elif fi for in do done while until case esac function return break continue "
      "export local readonly declare set unset shift source alias echo exit true false sudo cd"},
    {"bat cmd batch", "rem ", "::", "", "", "\"", 0, true, false, false, false, false,
      false, false, false, false, false,
      "if else for in do goto call set setlocal endlocal echo exit not exist defined errorlevel off on"},
    {"rs rust", "//", "", "/*", "*/", "\"", '\\', false, false, false, false, true,
      false, false, false, false, false,
      "if else for while loop match break continue return fn let mut const static struct enum impl "
      "trait type where pub crate mod use self Self super as in ref move async await dyn unsafe extern "
      "true false i8 i16 i32 i64 i128 isize u8 u16 u32 u64 u128 usize f32 f64 bool char str"},
    {"go golang", "//", "", "/*", "*/", "\"'`", '\\', false, false, false, false, false,
      false, false, false, false, false,
      "if else for range switch case default break continue return goto fallthrough func var const "
      "type struct interface map chan package import go defer select true false nil iota "
      "int int8 int16 int32 int64 uint uint8 uint16 uint32 uint64 uintptr float32 float64 string bool "
      "byte rune error any"},
    {"swift", "//", "", "/*", "*/", "\"", '\\', false, false, true, false, true,
      false, false, false, false, false,
      "if else for in while repeat switch case default break continue return guard defer do try catch "
      "throw throws func let var class struct enum protocol extension import init deinit self super "
      "true false nil public private internal fileprivate open static override mutating async await"},
    {"sql mysql psql postgresql postgres tsql plsql sqlite kql kusto", "--", "//", "/*", "*/", "'\"", 0, true,
      false, false, false, false, false, false, false, false, false,
      "select from where and or not in is null like between join inner left right outer full cross on "
      "as group by order having limit offset union all distinct insert into values update set delete "
      "create table view index drop alter add column primary key foreign references default case when "
      "then else end exists top with asc desc count sum avg min max true false declare begin commit "
      "rollback procedure function returns return int integer varchar nvarchar text date datetime "
      "project extend summarize take sort let render"},
    {"yaml yml", "#", "", "", "", "\"'", '\\', false, false, false, false, false,
      false, false, true, false, false, "true false null yes no on off"},
    {"ini toml cfg conf properties editorconfig gitconfig reg", "#", ";", "", "", "\"'", '\\', false, false,
      false, false, false, false, false, false, true, false, "true false"},
    {"xml html htm xhtml svg xaml xsl xslt plist csproj vcxproj props targets resx vue", "", "", "<!--", "-->",
      "\"'", 0, false, false, false, false, false, false, true, false, false, false, ""},
    {"css scss less sass", "", "", "/*", "*/", "\"'", '\\', false, false, true, false, false,
      false, false, false, false, false, "important inherit initial none auto"},
    {"cmake", "#", "", "", "", "\"", '\\', true, true, false, false, false, false, false, false, false, false,
      "if elseif else endif foreach endforeach while endwhile function endfunction macro endmacro "
      "set unset option project add_executable add_library target_link_libraries include message return"},
    {"lua", "--", "", "--[[", "]]", "\"'", '\\', false, false, false, false, false,
      false, false, false, false, false,
      "if then else elseif end for in do while repeat until function local return break and or not "
      "true false nil"},
    {"rb ruby", "#", "", "", "", "\"'", '\\', false, false, false, false, true,
      false, false, false, false, false,
      "if elsif else unless case when while until for in do end def class module return yield begin "
      "rescue ensure raise self nil true false and or not require include attr_accessor"},
    {"php", "//", "#", "/*", "*/", "\"'", '\\', true, true, false, false, false,
      false, false, false, false, false,
      "if else elseif for foreach while do switch case default break continue return try catch finally "
      "throw function class interface trait extends implements new public private protected static "
      "const echo array true false null namespace use as"},
};

bool Contains(std::string_view list, std::string_view word)
{
    for (std::size_t start = 0; start < list.size();) {
        auto end = list.find(' ', start);
        if (end == std::string_view::npos) {
            end = list.size();
        }
        if (list.substr(start, end - start) == word) {
            return true;
        }
        start = end + 1;
    }
    return false;
}

Char LowerChar(Char ch) { return ch >= 'A' && ch <= 'Z' ? static_cast<Char>(ch + ('a' - 'A')) : ch; }
bool Alpha(Char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch >= 0x80; }
bool Digit(Char ch) { return ch >= '0' && ch <= '9'; }
bool Upper(Char ch) { return ch >= 'A' && ch <= 'Z'; }
bool Word(Char ch) { return Alpha(ch) || Digit(ch) || ch == '_'; }

Text Lower(View text)
{
    Text result(text);
    std::transform(result.begin(), result.end(), result.begin(), LowerChar);
    return result;
}

Text Widen(std::string_view text) { return Text(text.begin(), text.end()); }

bool StartsWith(View text, std::string_view prefix)
{
    return text.size() >= prefix.size() && std::equal(prefix.begin(), prefix.end(), text.begin(),
                                                      [](char a, Char b) { return static_cast<Char>(a) == b; });
}

// Collects runs, merging neighbours of the same kind.
class Output {
public:
    std::vector<TokenRun> runs;
    void Add(std::size_t length, Token token)
    {
        if (length == 0) {
            return;
        }
        if (!runs.empty() && runs.back().token == token) {
            runs.back().length += length;
        } else {
            runs.push_back({length, token});
        }
    }
};

std::vector<TokenRun> Diff(View code)
{
    Output output;
    for (std::size_t start = 0; start < code.size();) {
        auto end = code.find('\n', start);
        end = end == View::npos ? code.size() : end + 1;
        const auto line = code.substr(start, end - start);
        Token token = Token::Plain;
        if (StartsWith(line, "+++") || StartsWith(line, "---") || StartsWith(line, "diff ") ||
            StartsWith(line, "index ")) {
            token = Token::Comment;
        } else if (StartsWith(line, "+")) {
            token = Token::Added;
        } else if (StartsWith(line, "-")) {
            token = Token::Removed;
        } else if (StartsWith(line, "@@")) {
            token = Token::Type;
        }
        output.Add(line.size(), token);
        start = end;
    }
    return output.runs;
}

class Lexer {
public:
    Lexer(const Language& language, View code)
        : rules(language), text(code), blockClose(Widen(language.blockClose))
    {
        for (std::size_t start = 0; start < rules.keywords.size();) {
            auto end = rules.keywords.find(' ', start);
            if (end == std::string_view::npos) {
                end = rules.keywords.size();
            }
            const auto word = Widen(rules.keywords.substr(start, end - start));
            keywords.insert(rules.ignoreCase ? Lower(word) : word);
            start = end + 1;
        }
    }

    std::vector<TokenRun> Run()
    {
        while (at < text.size()) {
            Step();
        }
        return output.runs;
    }

private:
    const Language& rules;
    View text;
    Text blockClose;
    std::unordered_set<Text> keywords;
    Output output;
    std::size_t at = 0;
    bool inTag = false;

    Char Peek(std::size_t offset = 0) const { return at + offset < text.size() ? text[at + offset] : Char(0); }

    bool LineStart() const
    {
        for (std::size_t i = at; i > 0; --i) {
            const Char ch = text[i - 1];
            if (ch == '\n') {
                return true;
            }
            if (ch != ' ' && ch != '\t') {
                return false;
            }
        }
        return true;
    }

    bool StartsHere(std::string_view token) const
    {
        if (token.empty() || text.size() - at < token.size()) {
            return false;
        }
        const auto here = text.substr(at, token.size());
        return StartsWith(rules.ignoreCase ? View(Lower(here)) : here, token);
    }

    std::size_t LineEnd() const
    {
        const auto end = text.find('\n', at);
        return end == View::npos ? text.size() : end;
    }

    void Take(std::size_t end, Token token)
    {
        output.Add(end - at, token);
        at = end;
    }

    bool KeywordAt(View word) const { return keywords.count(rules.ignoreCase ? Lower(word) : Text(word)) != 0; }

    bool Quote(Char ch) const { return ch < 0x80 && rules.quotes.find(static_cast<char>(ch)) != std::string_view::npos; }

    // A line comment marker counts only where it cannot be part of a word, a
    // variable ($#) or a URL (http://#).
    bool LineComment(std::string_view marker) const
    {
        if (!StartsHere(marker)) {
            return false;
        }
        if (marker == "#" && at > 0 && (Word(text[at - 1]) || text[at - 1] == '$' || text[at - 1] == '{')) {
            return false;
        }
        if (marker == "rem " && !LineStart()) {
            return false;
        }
        return true;
    }

    void String(Char quote)
    {
        const bool triple = rules.tripleQuotes && Peek(1) == quote && Peek(2) == quote;
        const bool multiline = triple || quote == '`';
        std::size_t end = at + (triple ? 3 : 1);
        while (end < text.size()) {
            const Char ch = text[end];
            if (rules.escape != 0 && ch == rules.escape && !(rules.escape == '`' && quote == '`')) {
                end += 2;
                continue;
            }
            if (ch == '\n' && !multiline) {
                break;
            }
            if (triple) {
                if (ch == quote && text.substr(end, 3) == Text(3, quote)) {
                    end += 3;
                    break;
                }
            } else if (ch == quote) {
                ++end;
                break;
            }
            ++end;
        }
        Take(std::min(end, text.size()), Token::String);
    }

    bool NamePart(Char ch) const { return Word(ch) || ch == '-' || ch == ':' || ch == '.'; }

    void Markup()
    {
        const Char ch = Peek();
        if (!inTag && ch == '<' && (Alpha(Peek(1)) || Peek(1) == '/' || Peek(1) == '?' || Peek(1) == '!')) {
            std::size_t end = at + 1;
            while (end < text.size() && (text[end] == '/' || text[end] == '?' || text[end] == '!')) {
                ++end;
            }
            while (end < text.size() && NamePart(text[end])) {
                ++end;
            }
            Take(end, Token::Keyword);
            inTag = true;
            return;
        }
        if (inTag) {
            if (ch == '>' || (ch == '/' && Peek(1) == '>') || (ch == '?' && Peek(1) == '>')) {
                Take(at + (ch == '>' ? 1 : 2), Token::Keyword);
                inTag = false;
                return;
            }
            if (ch == '"' || ch == '\'') {
                String(ch);
                return;
            }
            if (Word(ch)) {
                std::size_t end = at;
                while (end < text.size() && NamePart(text[end])) {
                    ++end;
                }
                Take(end, Token::Type);
                return;
            }
            Take(at + 1, Token::Plain);
            return;
        }
        if (ch == '&') {
            std::size_t end = at + 1;
            while (end < text.size() && end - at < 12 && (Word(text[end]) || text[end] == '#')) {
                ++end;
            }
            if (end < text.size() && text[end] == ';') {
                Take(end + 1, Token::Number);
                return;
            }
        }
        Take(at + 1, Token::Plain);
    }

    // "key:" in YAML, "key =" and "[section]" in INI and TOML.
    bool Key()
    {
        if (!LineStart()) {
            return false;
        }
        const auto end = LineEnd();
        if (rules.sections && Peek() == '[') {
            Take(end, Token::Type);
            return true;
        }
        std::size_t from = at;
        if (rules.keys && Peek() == '-' && Peek(1) == ' ') {
            from += 2;
        }
        const Char separator = rules.keys ? ':' : '=';
        std::size_t stop = from;
        while (stop < end && text[stop] != separator && text[stop] != '#' && text[stop] != '"' &&
               text[stop] != '\'') {
            ++stop;
        }
        if (stop == from || stop >= end || text[stop] == '#' || text[stop] == '"' || text[stop] == '\'') {
            return false;
        }
        if (rules.keys && stop + 1 < end && text[stop + 1] != ' ' && text[stop + 1] != '\t') {
            return false;
        }
        Take(from, Token::Plain);
        std::size_t keyEnd = stop;
        while (keyEnd > at && (text[keyEnd - 1] == ' ' || text[keyEnd - 1] == '\t')) {
            --keyEnd;
        }
        Take(keyEnd, Token::Type);
        return true;
    }

    void Step()
    {
        const Char ch = Peek();
        if (!rules.blockOpen.empty() && StartsHere(rules.blockOpen)) {
            const auto close = text.find(blockClose, at + rules.blockOpen.size());
            Take(close == View::npos ? text.size() : close + blockClose.size(), Token::Comment);
            return;
        }
        if (!rules.lineComment.empty() && LineComment(rules.lineComment)) {
            Take(LineEnd(), Token::Comment);
            return;
        }
        if (!rules.lineComment2.empty() && LineComment(rules.lineComment2)) {
            Take(LineEnd(), Token::Comment);
            return;
        }
        if (rules.markup) {
            Markup();
            return;
        }
        if ((rules.keys || rules.sections) && Key()) {
            return;
        }
        if (Quote(ch)) {
            // An apostrophe inside a word ("don't", Rust's 'a lifetimes aside) is not a string.
            if (ch != '\'' || at == 0 || !Word(text[at - 1])) {
                String(ch);
                return;
            }
        }
        if (rules.directives && ch == '#' && LineStart()) {
            std::size_t end = at + 1;
            while (end < text.size() && (text[end] == ' ' || text[end] == '\t')) {
                ++end;
            }
            while (end < text.size() && Word(text[end])) {
                ++end;
            }
            Take(end, Token::Keyword);
            return;
        }
        if (rules.variables && ch == '$' && (Word(Peek(1)) || Peek(1) == '{' || Peek(1) == '(')) {
            std::size_t end = at + 1;
            if (text[end] == '{') {
                const auto close = text.find('}', end);
                end = close == View::npos || close > LineEnd() ? end + 1 : close + 1;
            } else if (text[end] == '(') {
                ++end;
            } else {
                while (end < text.size() && (Word(text[end]) || text[end] == ':')) {
                    ++end;
                }
            }
            const auto word = text.substr(at, end - at);
            Take(end, KeywordAt(word) ? Token::Keyword : Token::Type);
            return;
        }
        if (rules.decorators && ch == '@' && (Alpha(Peek(1)) || Peek(1) == '_')) {
            std::size_t end = at + 1;
            while (end < text.size() && (Word(text[end]) || text[end] == '.' || text[end] == '-')) {
                ++end;
            }
            Take(end, Token::Function);
            return;
        }
        if (rules.dashedNames && ch == '-' && Alpha(Peek(1)) && (at == 0 || !Word(text[at - 1]))) {
            std::size_t end = at + 1;
            while (end < text.size() && Word(text[end])) {
                ++end;
            }
            const auto word = text.substr(at, end - at);
            Take(end, KeywordAt(word) ? Token::Keyword : Token::Type);
            return;
        }
        if (Digit(ch) && (at == 0 || !Word(text[at - 1]))) {
            std::size_t end = at + 1;
            while (end < text.size() &&
                   (Word(text[end]) || (text[end] == '.' && end + 1 < text.size() && Digit(text[end + 1])))) {
                ++end;
            }
            Take(end, Token::Number);
            return;
        }
        if (Alpha(ch) || ch == '_') {
            std::size_t end = at + 1;
            while (end < text.size() && Word(text[end])) {
                ++end;
            }
            // Get-ChildItem, Set-Location: one name with its dashes.
            bool dashed = false;
            while (rules.dashedNames && end + 1 < text.size() && text[end] == '-' && Alpha(text[end + 1])) {
                dashed = true;
                ++end;
                while (end < text.size() && Word(text[end])) {
                    ++end;
                }
            }
            const auto word = text.substr(at, end - at);
            std::size_t next = end;
            while (next < text.size() && text[next] == ' ') {
                ++next;
            }
            Token token = Token::Plain;
            if (dashed) {
                token = Token::Function;
            } else if (KeywordAt(word)) {
                token = Token::Keyword;
            } else if (next < text.size() && text[next] == '(') {
                token = Token::Function;
            } else if (rules.capitalTypes && Upper(ch) && word.size() > 1) {
                token = Token::Type;
            }
            Take(end, token);
            return;
        }
        Take(at + 1, Token::Plain);
    }
};

} // namespace

std::vector<TokenRun> Highlight(std::string_view language, std::u32string_view code)
{
    std::string name(language);
    std::transform(name.begin(), name.end(), name.begin(),
                   [](char ch) { return ch >= 'A' && ch <= 'Z' ? static_cast<char>(ch + ('a' - 'A')) : ch; });
    if (name == "diff" || name == "patch" || name == "udiff") {
        return Diff(code);
    }
    for (const auto& rules : Languages) {
        if (!name.empty() && Contains(rules.names, name)) {
            return Lexer(rules, code).Run();
        }
    }
    if (code.empty()) {
        return {};
    }
    return {{code.size(), Token::Plain}};
}

} // namespace xmdv::core
