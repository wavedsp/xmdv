/************************************************************************
 *
 *  xmdv - Markdown Renderer
 *
 *  FILE:      MdDocument.cpp
 *
 *  PURPOSE:   Reads a Markdown file and renders it to styled text with
 *             MD4C. Counterpart of WinMDV src/document.cpp.
 *
 *             MD4C is a streaming parser: it calls back on every block and
 *             span as it walks the text, and the Renderer below appends
 *             text and records spans directly from those callbacks. There is
 *             no intermediate HTML or DOM, which is most of why a large file
 *             opens in a few ms.
 *
 *             Raw HTML is switched off in the parser, so <script> and the
 *             like are shown as text, never interpreted.
 *
 *             WinMDV relies on Windows for UTF-8 checks and the ANSI code
 *             page; here both are done by hand, so the only library used
 *             besides MD4C is GLib's Unicode tables for slugs.
 *
 *  Update:    2026.11 Created for xmdv, port of WinMDV
 *
 ************************************************************************/

#include "core/MdDocument.h"

#include "core/Emoji.h"
#include "core/Highlight.h"

#include <md4c.h>
extern "C" {
#include <entity.h>
}
#include <glib.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <stdexcept>

namespace xmdv::core {

// ===================== Palettes =====================

/*****************************************************************************
 * Colors
 *
 * The MarkText Ayu Dark and Ayu Light document colours, exactly the values
 * of WinMDV's RTF colour tables, in the same order.
 *
 *****************************************************************************/
const DocumentPalette& Colors(Theme theme) noexcept
{
    static const DocumentPalette dark{{
        {179, 177, 173}, {10, 14, 20}, {230, 225, 207}, {57, 186, 230},
        {19, 23, 33}, {191, 189, 182}, {255, 143, 64}, {194, 217, 76},
        {89, 194, 255}, {242, 150, 104}, {240, 113, 120}, {98, 106, 115},
        {38, 49, 60}, {255, 180, 84},
        {255, 143, 64}, {170, 217, 76}, {125, 133, 143}, {210, 166, 255},
        {255, 180, 84}, {89, 194, 255},
    }};
    static const DocumentPalette light{{
        {87, 95, 102}, {250, 250, 250}, {87, 95, 102}, {57, 158, 230},
        {240, 240, 240}, {87, 95, 102}, {250, 141, 62}, {134, 179, 0},
        {85, 180, 212}, {163, 122, 204}, {240, 113, 113}, {152, 157, 161},
        {219, 219, 219}, {230, 186, 126},
        {250, 141, 62}, {118, 160, 0}, {135, 140, 145}, {163, 122, 204},
        {219, 140, 40}, {57, 158, 230},
    }};
    return theme == Theme::AyuLight ? light : dark;
}

// ===================== Text encoding =====================

namespace {

/*****************************************************************************
 * DecodeNext
 *
 * Decodes the code point at `index` and advances past it. Returns false,
 * leaving `index` alone, for anything Windows' MB_ERR_INVALID_CHARS would
 * also reject: stray continuation bytes, overlong forms, surrogates, values
 * past U+10FFFF and sequences cut short.
 *
 *****************************************************************************/
bool DecodeNext(std::string_view bytes, std::size_t& index, char32_t& value) noexcept
{
    const auto lead = static_cast<unsigned char>(bytes[index]);
    if (lead < 0x80) {
        value = lead;
        ++index;
        return true;
    }
    std::size_t length = 0;
    char32_t minimum = 0;
    if (lead >= 0xc2 && lead <= 0xdf) {
        length = 2;
        minimum = 0x80;
        value = lead & 0x1f;
    } else if (lead >= 0xe0 && lead <= 0xef) {
        length = 3;
        minimum = 0x800;
        value = lead & 0x0f;
    } else if (lead >= 0xf0 && lead <= 0xf4) {
        length = 4;
        minimum = 0x10000;
        value = lead & 0x07;
    } else {
        return false;
    }
    if (index + length > bytes.size()) {
        return false;
    }
    for (std::size_t i = 1; i < length; ++i) {
        const auto next = static_cast<unsigned char>(bytes[index + i]);
        if ((next & 0xc0) != 0x80) {
            return false;
        }
        value = (value << 6) | (next & 0x3f);
    }
    if (value < minimum || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) {
        return false;
    }
    index += length;
    return true;
}

/*****************************************************************************
 * IncompleteTail
 *
 * Byte count of an unfinished UTF-8 sequence at the end of the text, or 0.
 *
 *****************************************************************************/
std::size_t IncompleteTail(std::string_view bytes) noexcept
{
    for (std::size_t length = 1; length <= 3 && length <= bytes.size(); ++length) {
        const auto ch = static_cast<unsigned char>(bytes[bytes.size() - length]);
        if ((ch & 0xc0) == 0x80) {
            continue;   // continuation byte
        }
        const std::size_t needed = ch >= 0xf0 ? 4 : ch >= 0xe0 ? 3 : ch >= 0xc0 ? 2 : 1;
        return needed > length ? length : 0;
    }
    return 0;
}

bool StartsWith(std::string_view text, std::string_view prefix) noexcept
{
    return text.substr(0, prefix.size()) == prefix;
}

} // namespace

bool IsUtf8(std::string_view bytes) noexcept
{
    std::size_t index = 0;
    char32_t value = 0;
    while (index < bytes.size()) {
        if (!DecodeNext(bytes, index, value)) {
            return false;
        }
    }
    return true;
}

long CountCodePoints(std::string_view text) noexcept
{
    long count = 0;
    for (const char ch : text) {
        if ((static_cast<unsigned char>(ch) & 0xc0) != 0x80) {
            ++count;
        }
    }
    return count;
}

void AppendUtf8(std::string& output, char32_t value)
{
    if (value < 0x80) {
        output += static_cast<char>(value);
    } else if (value < 0x800) {
        output += static_cast<char>(0xc0 | (value >> 6));
        output += static_cast<char>(0x80 | (value & 0x3f));
    } else if (value < 0x10000) {
        output += static_cast<char>(0xe0 | (value >> 12));
        output += static_cast<char>(0x80 | ((value >> 6) & 0x3f));
        output += static_cast<char>(0x80 | (value & 0x3f));
    } else {
        output += static_cast<char>(0xf0 | (value >> 18));
        output += static_cast<char>(0x80 | ((value >> 12) & 0x3f));
        output += static_cast<char>(0x80 | ((value >> 6) & 0x3f));
        output += static_cast<char>(0x80 | (value & 0x3f));
    }
}

std::string FromWindows1252(std::string_view bytes)
{
    // 0x80 to 0x9F; the rest of the code page is Latin-1.
    static constexpr char16_t high[32] = {
        0x20ac, 0x0081, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021,
        0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008d, 0x017d, 0x008f,
        0x0090, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014,
        0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0x009d, 0x017e, 0x0178,
    };
    std::string result;
    result.reserve(bytes.size() + bytes.size() / 4);
    for (const char ch : bytes) {
        const auto byte = static_cast<unsigned char>(ch);
        const char32_t value = byte >= 0x80 && byte < 0xa0 ? high[byte - 0x80] : byte;
        AppendUtf8(result, value);
    }
    return result;
}

// ===================== File reading =====================

std::string ReadMarkdown(const std::filesystem::path& path, Encoding& encoding)
{
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open this file.");
    }
    input.seekg(0, std::ios::end);
    const auto size = static_cast<std::streamoff>(input.tellg());
    if (size < 0 || size > 64 * 1024 * 1024) {
        throw std::runtime_error("File exceeds the 64 MB reader limit.");
    }
    input.seekg(0);
    std::string bytes(static_cast<std::size_t>(size), '\0');
    input.read(bytes.data(), size);
    // Fewer bytes than the size we just measured: the file is being rewritten.
    if (input.gcount() != size) {
        throw std::runtime_error("The file changed while it was being read.");
    }
    if (StartsWith(bytes, "\xef\xbb\xbf")) {
        bytes.erase(0, 3);
    }
    // Windows tools such as PowerShell 5 still write UTF-16 by default.
    const bool littleEndian = StartsWith(bytes, "\xff\xfe");
    if (littleEndian || StartsWith(bytes, "\xfe\xff")) {
        if (bytes.size() % 2 != 0) {
            throw std::runtime_error("Truncated UTF-16 file.");
        }
        std::string result;
        result.reserve(bytes.size());
        char32_t pending = 0;   // a high surrogate waiting for its low half
        for (std::size_t i = 2; i < bytes.size(); i += 2) {
            const auto a = static_cast<unsigned char>(bytes[i]);
            const auto b = static_cast<unsigned char>(bytes[i + 1]);
            const char32_t unit = littleEndian ? a | (b << 8) : (a << 8) | b;
            const bool high = unit >= 0xd800 && unit <= 0xdbff;
            const bool low = unit >= 0xdc00 && unit <= 0xdfff;
            if (pending != 0 && !low) {
                throw std::runtime_error("Invalid Unicode text.");
            }
            if (high) {
                pending = unit;
            } else if (low) {
                if (pending == 0) {
                    throw std::runtime_error("Invalid Unicode text.");
                }
                AppendUtf8(result, 0x10000 + ((pending - 0xd800) << 10) + (unit - 0xdc00));
                pending = 0;
            } else {
                AppendUtf8(result, unit);
            }
        }
        if (pending != 0) {
            throw std::runtime_error("Invalid Unicode text.");
        }
        encoding = Encoding::Utf16;
        return result;
    }
    if (IsUtf8(bytes)) {
        encoding = Encoding::Utf8;
        return bytes;
    }
    // A UTF-8 file caught mid-write by another program can only be broken at
    // the very end. Report that so the reader keeps its last good copy,
    // instead of showing the half file decoded as the wrong encoding. Only a
    // file already read as UTF-8 counts: a complete Windows-1252 file can end
    // in a byte such as 0xE9 (é) that looks like the start of a UTF-8
    // character.
    const auto tail = IncompleteTail(bytes);
    const bool partial = tail != 0 && IsUtf8(std::string_view(bytes).substr(0, bytes.size() - tail));
    if (partial && encoding == Encoding::Utf8) {
        throw std::runtime_error("This file ends inside a UTF-8 character.");
    }
    // Otherwise assume an older file saved in the Windows ANSI code page,
    // e.g. by Notepad before Windows 10 1903. Every byte has a meaning in
    // Windows-1252, so the whole file always opens.
    auto result = FromWindows1252(bytes);
    encoding = Encoding::Ansi;
    return result;
}

// ===================== Links and anchors =====================

std::string DecodeUrl(std::string_view text)
{
    if (text.find('%') == std::string_view::npos) {
        return std::string(text);
    }
    const auto hex = [](char ch) {
        if (ch >= '0' && ch <= '9') {
            return ch - '0';
        }
        if (ch >= 'a' && ch <= 'f') {
            return ch - 'a' + 10;
        }
        if (ch >= 'A' && ch <= 'F') {
            return ch - 'A' + 10;
        }
        return -1;
    };
    // Escapes are decoded as UTF-8 bytes, so %C3%A9 becomes one character.
    std::string decoded;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const int high = i + 2 < text.size() && text[i] == '%' ? hex(text[i + 1]) : -1;
        const int low = high >= 0 ? hex(text[i + 2]) : -1;
        if (low >= 0) {
            decoded += static_cast<char>(high * 16 + low);
            i += 2;
        } else {
            decoded += text[i];
        }
    }
    return IsUtf8(decoded) ? decoded : std::string(text);
}

/*****************************************************************************
 * Slug
 *
 * Follows the GitHub rule so links written for GitHub, MarkText or VS Code
 * land on the same heading: lower case, spaces to '-', punctuation and
 * symbols dropped except '-' and '_'. Characters beyond the Basic
 * Multilingual Plane, emoji mostly, are kept, as WinMDV keeps them: there
 * each is a surrogate pair, and surrogates are not punctuation.
 *
 *****************************************************************************/
std::string Slug(std::string_view text)
{
    std::string result;
    std::size_t index = 0;
    while (index < text.size()) {
        char32_t ch = 0;
        if (!DecodeNext(text, index, ch)) {
            ++index;    // titles come from validated text; skip anything else
            continue;
        }
        if (ch == U' ' || ch == U'\t') {
            result += '-';
        } else if (ch > 0xffff) {
            AppendUtf8(result, ch);
        } else if (!g_unichar_ispunct(ch) || ch == U'-' || ch == U'_') {
            AppendUtf8(result, g_unichar_tolower(ch));
        }
    }
    return result;
}

namespace {

// ===================== Entities and attributes =====================

// Out of range values and lone surrogates become U+FFFD, as CommonMark asks.
std::string Codepoint(unsigned value)
{
    if (value == 0 || value > 0x10ffff || (value >= 0xd800 && value <= 0xdfff)) {
        value = 0xfffd;
    }
    std::string result;
    AppendUtf8(result, value);
    return result;
}

std::string DecodeEntity(std::string_view entity)
{
    if (entity.size() > 3 && entity[1] == '#') {
        const bool hex = entity[2] == 'x' || entity[2] == 'X';
        unsigned value = 0;
        for (std::size_t i = hex ? 3 : 2; i + 1 < entity.size(); ++i) {
            const char ch = entity[i];
            unsigned digit = 99;   // anything >= 16 means not a digit
            if (ch >= '0' && ch <= '9') {
                digit = static_cast<unsigned>(ch - '0');
            }
            if (hex && ch >= 'a' && ch <= 'f') {
                digit = static_cast<unsigned>(ch - 'a' + 10);
            }
            if (hex && ch >= 'A' && ch <= 'F') {
                digit = static_cast<unsigned>(ch - 'A' + 10);
            }
            const unsigned base = hex ? 16 : 10;
            if (digit >= base || value > (0x10ffff - digit) / base) {
                return Codepoint(0xfffd);
            }
            value = value * base + digit;
        }
        return Codepoint(value);
    }
    const ENTITY* found = entity_lookup(entity.data(), static_cast<unsigned>(entity.size()));
    if (found == nullptr) {
        return std::string(entity);
    }
    return Codepoint(found->codepoints[0]) +
           (found->codepoints[1] != 0 ? Codepoint(found->codepoints[1]) : std::string());
}

// MD4C hands attributes (href, src) over as runs of plain text and entities.
std::string Attribute(const MD_ATTRIBUTE& attribute)
{
    std::string result;
    if (attribute.size == 0) {
        return result;
    }
    for (unsigned i = 0; attribute.substr_offsets[i] < attribute.size; ++i) {
        const auto start = attribute.substr_offsets[i];
        const auto end = attribute.substr_offsets[i + 1];
        const std::string_view text(attribute.text + start, end - start);
        result += attribute.substr_types[i] == MD_TEXT_ENTITY ? DecodeEntity(text) : std::string(text);
    }
    return result;
}

// ===================== Renderer =====================

struct List {
    unsigned next;    // number of the next ordered item
    bool ordered;
};

// An inline span waiting for its end.
struct OpenSpan {
    SpanKind kind;
    bool styled;      // false for span types shown as plain text
    long start;
    std::size_t byteStart;
    std::size_t link; // index into Document::links for links and images
    bool linked;      // `link` is set
};

// How an image is shown: as a link labelled with its alt text, as a
// picture, or not at all inside the alt text of a picture.
enum class Image { Link, Picture, Silent };

// Receives the MD4C callbacks and writes the text and its spans side by
// side. Unlike WinMDV's RTF, nothing re-lays the text out afterwards, so
// every recorded offset is exactly where the window will find it.
class Renderer {
public:
    explicit Renderer(const PictureCheck& check) : pictures(check) {}

    Document document;
    const PictureCheck& pictures;
    bool paragraph = false;
    bool code = false;
    bool cell = false;
    bool tableHeader = false;
    bool hideText = false;        // inside an image drawn as a picture: its alt text is not shown
    // Code lines end in '\n', the last one too. The newline is held back
    // until more code follows, so the block has no empty last line.
    bool pendingNewline = false;
    unsigned quoteDepth = 0;
    std::vector<List> lists;
    std::string prefix;           // bullet or number waiting for the item's first paragraph
    std::string pending;          // ordinary text not yet written, so a :shortcode: split
                                  // across MD4C text callbacks is still seen whole
    std::u32string codeText;      // the current code block, coloured when it ends
    std::string codeLanguage;
    std::vector<OpenSpan> spans;
    std::vector<Image> images;
    std::map<std::string, unsigned> slugs;   // every slug handed out, with its repeat count
    Span block;                   // the open paragraph
    Table table;                  // the open table
    // Headings cannot nest and nothing else is added to `headings` while one is
    // open, so the pointer stays valid until LeaveBlock clears it.
    Heading* heading = nullptr;
    std::string_view source;      // the whole Markdown, for SourceMark offsets

    long Position() const noexcept { return document.length; }

    // Notes that reader text from `position` on comes from `text` in the
    // source. Pointers MD4C makes up itself (line breaks, entities it
    // decoded) are not in the source and are skipped.
    void Mark(long position, const char* text)
    {
        if (text < source.data() || text >= source.data() + source.size()) {
            return;
        }
        const auto offset = static_cast<std::size_t>(text - source.data());
        auto& marks = document.sources;
        if (!marks.empty()) {
            position = std::max(position, marks.back().position);
            if (offset <= marks.back().offset) {
                return;
            }
            if (position == marks.back().position) {
                marks.back().offset = offset;
                return;
            }
        }
        marks.push_back({position, offset});
    }

    void Append(char32_t ch)
    {
        AppendUtf8(document.text, ch);
        ++document.length;
    }

    void EndParagraph()
    {
        if (!paragraph) {
            return;
        }
        block.end = Position();
        document.spans.push_back(block);
        pendingNewline = false;
        Append(U'\n');
        paragraph = false;
    }

    void StartParagraph(SpanKind kind = SpanKind::Paragraph, unsigned level = 0)
    {
        EndParagraph();
        block = Span{};
        block.kind = kind;
        block.start = Position();
        block.level = level;
        block.listDepth = static_cast<unsigned>(lists.size());
        block.quoteDepth = quoteDepth;
        block.marker = !prefix.empty();
        paragraph = true;
        if (!prefix.empty()) {
            const auto marker = std::move(prefix);
            prefix.clear();
            Write(marker);
        }
    }

    // `text` is valid UTF-8: RenderMarkdown checks the whole input first,
    // and MD4C only splits it at ASCII delimiters.
    void Write(std::string_view text)
    {
        if (!paragraph && !cell) {
            StartParagraph();
        }
        std::size_t index = 0;
        while (index < text.size()) {
            char32_t ch = 0;
            if (!DecodeNext(text, index, ch)) {
                throw std::runtime_error("This file is not valid UTF-8.");
            }
            if (heading != nullptr) {
                AppendUtf8(heading->title, ch == U'\n' ? U' ' : ch);
            }
            if (ch == U'\r') {
                continue;
            }
            // A table row is one line and its cells are split by tabs, so
            // neither may appear inside a cell.
            if (cell && (ch == U'\n' || ch == U'\t')) {
                ch = U' ';
            }
            if (ch == U'\n' && code) {
                // A blank code line: the newline held back before it is due.
                if (pendingNewline) {
                    Append(U'\n');
                }
                pendingNewline = true;
                continue;
            }
            if (pendingNewline) {
                Append(U'\n');
                pendingNewline = false;
            }
            // A hard line break stays inside the paragraph: U+2028 breaks the
            // line in Pango but does not end the buffer line, so the
            // paragraph keeps its spacing and hanging indent.
            Append(ch == U'\n' ? U'\u2028' : ch);
        }
    }

    void Flush()
    {
        if (pending.empty()) {
            return;
        }
        const auto text = ReplaceEmoji(pending);
        pending.clear();
        Write(text);
    }

    /*************************************************************************
     * WriteCode
     *
     * Writes a code block's text with a Syntax span over each coloured run.
     * The characters are exactly those of the plain block. A run that
     * starts after a held-back newline starts after that newline.
     *
     *************************************************************************/
    void WriteCode(std::string_view language, std::u32string_view text)
    {
        // Ink by Token; Plain keeps the block's own colour.
        static constexpr Ink kInks[] = {Ink::CodeText, Ink::Keyword,  Ink::String, Ink::Comment, Ink::Number,
                                        Ink::Function, Ink::Type,     Ink::String, Ink::Heading6};
        std::size_t at = 0;
        for (const auto& run : Highlight(language, text)) {
            std::string piece;
            for (const char32_t ch : text.substr(at, run.length)) {
                AppendUtf8(piece, ch);
            }
            at += run.length;
            if (run.token == Token::Plain) {
                Write(piece);
                continue;
            }
            const long start = Position() + (pendingNewline ? 1 : 0);
            Write(piece);
            if (Position() > start) {
                Span span;
                span.kind = SpanKind::Syntax;
                span.start = start;
                span.end = Position();
                span.ink = kInks[static_cast<std::size_t>(run.token)];
                document.spans.push_back(span);
            }
        }
    }

    void CodeBlock(std::string_view language, std::u32string_view text)
    {
        StartParagraph(SpanKind::CodeBlock);
        code = true;
        WriteCode(language, text);
        EndParagraph();
        code = false;
    }

    void AddCode(std::string_view text)
    {
        std::size_t index = 0;
        while (index < text.size()) {
            char32_t ch = 0;
            if (!DecodeNext(text, index, ch)) {
                throw std::runtime_error("This file is not valid UTF-8.");
            }
            codeText += ch;
        }
    }

    // Puts the U+FFFC that stands for a picture where its alt text would be.
    void AddPicture(const std::string& target)
    {
        Picture picture;
        picture.position = Position();
        picture.target = target;
        picture.listDepth = static_cast<unsigned>(lists.size());
        picture.quoteDepth = quoteDepth;
        picture.columns = cell ? table.columns : 0;
        document.pictures.push_back(std::move(picture));
        Append(U'\ufffc');
    }

    void EnterBlock(MD_BLOCKTYPE type, void* detail)
    {
        Flush();
        switch (type) {
        case MD_BLOCK_QUOTE:
            EndParagraph();
            ++quoteDepth;
            break;
        case MD_BLOCK_UL:
            lists.push_back({1, false});
            break;
        case MD_BLOCK_OL:
            lists.push_back({static_cast<MD_BLOCK_OL_DETAIL*>(detail)->start, true});
            break;
        case MD_BLOCK_LI: {
            EndParagraph();
            const auto* item = static_cast<MD_BLOCK_LI_DETAIL*>(detail);
            if (item->is_task) {
                prefix = item->task_mark == ' ' ? "\u2610\t" : "\u2611\t";
            } else if (!lists.empty() && lists.back().ordered) {
                prefix = std::to_string(lists.back().next++) + ".\t";
            } else {
                prefix = "\u2022\t";
            }
            break;
        }
        case MD_BLOCK_P:
            StartParagraph();
            break;
        case MD_BLOCK_H: {
            const auto level = static_cast<MD_BLOCK_H_DETAIL*>(detail)->level;
            StartParagraph(SpanKind::Heading, level);
            document.headings.push_back({{}, {}, level, Position()});
            heading = &document.headings.back();
            break;
        }
        case MD_BLOCK_CODE:
            StartParagraph(SpanKind::CodeBlock);
            code = true;
            codeText.clear();
            codeLanguage = Attribute(static_cast<MD_BLOCK_CODE_DETAIL*>(detail)->lang);
            break;
        case MD_BLOCK_HR:
            StartParagraph(SpanKind::Rule);
            Write("\u2014\u2014\u2014\u2014\u2014\u2014\u2014\u2014\u2014\u2014");
            EndParagraph();
            break;
        case MD_BLOCK_TABLE: {
            EndParagraph();
            const auto columns = static_cast<MD_BLOCK_TABLE_DETAIL*>(detail)->col_count;
            table = Table{};
            table.start = Position();
            table.columns = columns;
            table.listDepth = static_cast<unsigned>(lists.size());
            table.quoteDepth = quoteDepth;
            table.align.assign(columns, Align::Default);
            break;
        }
        case MD_BLOCK_TR:
            table.rows.push_back({Position(), 0, tableHeader, {}});
            break;
        case MD_BLOCK_THEAD:
            tableHeader = true;
            break;
        case MD_BLOCK_TH:
        case MD_BLOCK_TD: {
            cell = true;
            Append(U'\t');
            auto& row = table.rows.back();
            const auto column = row.cells.size();
            row.cells.push_back({Position(), 0});
            const auto align = static_cast<MD_BLOCK_TD_DETAIL*>(detail)->align;
            if (column < table.align.size()) {
                table.align[column] = align == MD_ALIGN_LEFT     ? Align::Left
                                      : align == MD_ALIGN_CENTER ? Align::Center
                                      : align == MD_ALIGN_RIGHT  ? Align::Right
                                                                 : Align::Default;
            }
            break;
        }
        default:
            break;
        }
    }

    void LeaveBlock(MD_BLOCKTYPE type)
    {
        Flush();
        switch (type) {
        case MD_BLOCK_H: {
            // Repeated titles get -1, -2 and so on, as GitHub numbers them. A
            // number that collides with a real title ("A", "A-1", "A") moves on
            // to the next free one, so every anchor is unique.
            const auto base = Slug(heading->title);
            auto slug = base;
            if (slugs.count(slug) != 0) {
                auto& repeat = slugs[base];
                do {
                    slug = base + "-" + std::to_string(++repeat);
                } while (slugs.count(slug) != 0);
            }
            slugs.emplace(slug, 0);
            heading->slug = slug;
            heading = nullptr;
            EndParagraph();
            break;
        }
        case MD_BLOCK_P:
        case MD_BLOCK_LI:
            EndParagraph();
            prefix.clear();
            break;
        case MD_BLOCK_CODE:
            WriteCode(codeLanguage, codeText);
            codeText.clear();
            EndParagraph();
            code = false;
            break;
        case MD_BLOCK_QUOTE:
            EndParagraph();
            --quoteDepth;
            break;
        case MD_BLOCK_UL:
        case MD_BLOCK_OL:
            EndParagraph();
            lists.pop_back();
            break;
        case MD_BLOCK_THEAD:
            tableHeader = false;
            break;
        case MD_BLOCK_TH:
        case MD_BLOCK_TD:
            table.rows.back().cells.back().end = Position();
            cell = false;
            break;
        case MD_BLOCK_TR:
            table.rows.back().end = Position();
            Append(U'\n');
            break;
        case MD_BLOCK_TABLE:
            table.end = Position();
            document.tables.push_back(std::move(table));
            table = Table{};
            break;
        default:
            break;
        }
    }

    void EnterSpan(MD_SPANTYPE type, void* detail)
    {
        Flush();
        if (!paragraph && !cell) {
            StartParagraph();
        }
        OpenSpan open{SpanKind::Strong, true, Position(), document.text.size(), 0, false};
        switch (type) {
        case MD_SPAN_EM:
            open.kind = SpanKind::Emphasis;
            break;
        case MD_SPAN_STRONG:
            open.kind = SpanKind::Strong;
            break;
        case MD_SPAN_DEL:
            open.kind = SpanKind::Strike;
            break;
        case MD_SPAN_CODE:
            open.kind = SpanKind::Code;
            break;
        case MD_SPAN_A: {
            const auto& href = static_cast<MD_SPAN_A_DETAIL*>(detail)->href;
            open.kind = SpanKind::Link;
            open.link = document.links.size();
            open.linked = true;
            document.links.push_back({Attribute(href), Position(), 0, {}});
            break;
        }
        case MD_SPAN_IMG: {
            // An image inside the alt text of a picture is not shown at all.
            if (hideText) {
                images.push_back(Image::Silent);
                open.styled = false;
                break;
            }
            // A picture the window can draw goes inline; anything else (a
            // remote URL, a missing file) becomes a link labelled with the
            // alt text that opens the picture in the default viewer. Either
            // way the image is a link, so clicking a picture opens it too.
            const auto target = Attribute(static_cast<MD_SPAN_IMG_DETAIL*>(detail)->src);
            open.kind = SpanKind::Link;
            open.link = document.links.size();
            open.linked = true;
            document.links.push_back({target, Position(), 0, {}});
            if (pictures && pictures(target)) {
                images.push_back(Image::Picture);
                // Not underlined: the link is the picture itself.
                open.styled = false;
                spans.push_back(open);
                AddPicture(target);
                hideText = true;
                return;
            }
            images.push_back(Image::Link);
            spans.push_back(open);
            Write("[Image: ");
            return;
        }
        default:
            open.styled = false;
            break;
        }
        spans.push_back(open);
    }

    void LeaveSpan(MD_SPANTYPE type)
    {
        Flush();
        if (type == MD_SPAN_IMG) {
            const auto image = images.back();
            images.pop_back();
            if (image == Image::Picture) {
                hideText = false;
            } else if (image == Image::Link) {
                Write("]");
            }
        }
        const auto open = spans.back();
        spans.pop_back();
        if (open.linked) {
            auto& link = document.links[open.link];
            link.end = Position();
            link.label = document.text.substr(open.byteStart);
        }
        if (!open.styled) {
            return;
        }
        Span span;
        span.kind = open.kind;
        span.start = open.start;
        span.end = Position();
        document.spans.push_back(span);
    }
};

struct CallbackContext {
    Renderer* renderer;
    std::exception_ptr error;
};

template <typename Action>
int Guard(void* data, Action&& action)
{
    auto& context = *static_cast<CallbackContext*>(data);
    try {
        action(*context.renderer);
        return 0;
    } catch (...) {
        context.error = std::current_exception();
        return 1;
    }
}

} // namespace

// ===================== Public entry =====================

std::size_t FrontMatter(std::string_view markdown, std::string_view& yaml)
{
    const auto lineEnd = [&](std::size_t from) {
        const auto end = markdown.find('\n', from);
        return end == std::string_view::npos ? markdown.size() : end;
    };
    const auto line = [&](std::size_t from, std::size_t to) {
        auto text = markdown.substr(from, to - from);
        while (!text.empty() && (text.back() == '\r' || text.back() == ' ' || text.back() == '\t')) {
            text.remove_suffix(1);
        }
        return text;
    };
    const auto first = lineEnd(0);
    if (line(0, first) != "---") {
        return 0;
    }
    for (std::size_t at = first + 1; at < markdown.size();) {
        const auto end = lineEnd(at);
        const auto text = line(at, end);
        if (text == "---" || text == "...") {
            yaml = markdown.substr(first + 1, at - first - 1);
            return std::min(end + 1, markdown.size());
        }
        at = end + 1;
    }
    return 0;
}

std::size_t SourceOffset(const Document& document, std::string_view markdown, long position)
{
    const auto& marks = document.sources;
    const auto after = std::upper_bound(marks.begin(), marks.end(), position,
                                        [](long value, const SourceMark& mark) { return value < mark.position; });
    if (after == marks.begin()) {
        return 0;
    }
    const auto& mark = *std::prev(after);
    // Walks on through the run, one reader character per source code
    // point, but never past the end of its line: markup and entities can
    // make the two differ, and the line is what matters most.
    std::size_t offset = std::min(mark.offset, markdown.size());
    for (long left = position - mark.position; left > 0 && offset < markdown.size(); --left) {
        const auto byte = static_cast<unsigned char>(markdown[offset]);
        if (byte == '\r' || byte == '\n') {
            break;
        }
        ++offset;
        while (offset < markdown.size() && (static_cast<unsigned char>(markdown[offset]) & 0xc0) == 0x80) {
            ++offset;
        }
    }
    return offset;
}

SourcePlace LocateSource(std::string_view markdown, std::size_t offset)
{
    SourcePlace place;
    offset = std::min(offset, markdown.size());
    for (std::size_t i = 0; i < offset; ++i) {
        const auto byte = static_cast<unsigned char>(markdown[i]);
        if (byte == '\r' || byte == '\n') {
            const bool pair = byte == '\r' && i + 1 < markdown.size() && markdown[i + 1] == '\n';
            if (pair && i + 1 >= offset) {
                break;              // the offset is between CR and LF; stay on this line
            }
            if (pair) {
                ++i;
            }
            ++place.line;
            place.column = 1;
            continue;
        }
        if ((byte & 0xc0) != 0x80) {
            ++place.column;         // not a UTF-8 continuation byte
        }
    }
    return place;
}

Document RenderMarkdown(std::string_view markdown, const PictureCheck& pictures)
{
    if (markdown.size() > std::numeric_limits<MD_SIZE>::max()) {
        throw std::runtime_error("Markdown is too large.");
    }
    if (!IsUtf8(markdown)) {
        throw std::runtime_error("This file is not valid UTF-8.");
    }
    Renderer renderer(pictures);
    renderer.source = markdown;
    // Front matter is metadata for static site generators and note apps, not
    // part of the text; it is shown as a YAML block, as MarkText does, rather
    // than read as a rule and a heading.
    std::string_view yaml;
    if (const auto body = FrontMatter(markdown, yaml)) {
        if (!yaml.empty()) {
            renderer.Mark(renderer.Position(), yaml.data());
            renderer.AddCode(yaml);
            const auto text = std::move(renderer.codeText);
            renderer.codeText.clear();
            renderer.CodeBlock("yaml", text);
        }
        markdown.remove_prefix(body);
    }
    MD_PARSER parser{};
    parser.flags = MD_FLAG_TABLES | MD_FLAG_STRIKETHROUGH | MD_FLAG_TASKLISTS |
                   MD_FLAG_PERMISSIVEAUTOLINKS | MD_FLAG_NOHTML;   // GitHub flavour, minus raw HTML
    // MD4C is C and cannot unwind a C++ exception; one thrown in a callback
    // is parked in the CallbackContext, the parse aborted, and the exception
    // rethrown after.
    CallbackContext context{&renderer, nullptr};
    parser.enter_block = [](MD_BLOCKTYPE type, void* detail, void* data) {
        return Guard(data, [&](Renderer& output) { output.EnterBlock(type, detail); });
    };
    parser.leave_block = [](MD_BLOCKTYPE type, void*, void* data) {
        return Guard(data, [&](Renderer& output) { output.LeaveBlock(type); });
    };
    parser.enter_span = [](MD_SPANTYPE type, void* detail, void* data) {
        return Guard(data, [&](Renderer& output) { output.EnterSpan(type, detail); });
    };
    parser.leave_span = [](MD_SPANTYPE type, void*, void* data) {
        return Guard(data, [&](Renderer& output) { output.LeaveSpan(type); });
    };
    parser.text = [](MD_TEXTTYPE type, const MD_CHAR* text, MD_SIZE size, void* data) {
        return Guard(data, [&](Renderer& output) {
            if (output.hideText) {
                return;
            }
            if (output.code) {
                output.Mark(output.Position() + static_cast<long>(output.codeText.size()), text);
                output.AddCode(type == MD_TEXT_NULLCHAR ? std::string_view("\ufffd") : std::string_view(text, size));
                return;
            }
            if (type == MD_TEXT_NORMAL) {
                output.Mark(output.Position() + CountCodePoints(output.pending), text);
                output.pending.append(text, size);
                return;
            }
            output.Flush();
            output.Mark(output.Position(), text);
            if (type == MD_TEXT_SOFTBR) {
                output.Write(" ");
            } else if (type == MD_TEXT_BR) {
                output.Write("\n");
            } else if (type == MD_TEXT_NULLCHAR) {
                output.Write("\ufffd");
            } else if (type == MD_TEXT_ENTITY) {
                output.Write(DecodeEntity({text, size}));
            } else {
                output.Write({text, size});
            }
        });
    };
    const int result = md_parse(markdown.data(), static_cast<MD_SIZE>(markdown.size()), &parser, &context);
    if (context.error) {
        std::rethrow_exception(context.error);
    }
    if (result != 0) {
        throw std::runtime_error("Markdown parsing failed.");
    }
    renderer.Flush();
    renderer.EndParagraph();
    return std::move(renderer.document);
}

} // namespace xmdv::core
