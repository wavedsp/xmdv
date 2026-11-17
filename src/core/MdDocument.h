/************************************************************************
 *
 *  xmdv - Markdown Document Model
 *
 *  FILE:      MdDocument.h
 *
 *  PURPOSE:   Turns a Markdown file into the styled text the reader
 *             displays, plus the headings and links the window needs for
 *             the contents sidebar and link clicks. Counterpart of WinMDV
 *             src/document.h.
 *
 *             WinMDV renders to RTF for RichEdit. GTK has no RTF reader, so
 *             here the renderer produces neutral data instead: the plain
 *             UTF-8 text, and style spans over it. Every offset is in
 *             Unicode code points, the unit GtkTextBuffer iterators count
 *             in, so the window can apply spans without converting.
 *
 *             No GTK or windowing dependency, so it is unit tested on its
 *             own.
 *
 *  Update:    2026.11 Created for xmdv, port of WinMDV
 *
 ************************************************************************/

#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace xmdv::core {

// The two MarkText palettes xmdv offers.
enum class Theme { AyuDark, AyuLight };

// How a file's bytes were decoded, remembered between reloads.
enum class Encoding { Unknown, Utf8, Utf16, Ansi };

struct Rgb {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;

    bool operator==(const Rgb& other) const noexcept
    {
        return red == other.red && green == other.green && blue == other.blue;
    }
};

// The document colours, numbered as WinMDV's RTF colour table so the two
// programs can be compared entry by entry.
enum class Ink {
    Body,       // 1 body text
    Page,       // 2 page
    Strong,     // 3 strong
    Link,       // 4 link, H2
    CodeFill,   // 5 code fill
    CodeText,   // 6 code text
    Heading1,   // 7 H1 orange
    Heading3,   // 8 H3 green
    Heading4,   // 9 H4 blue
    Heading5,   // 10 H5
    Heading6,   // 11 H6
    Quote,      // 12 quote text
    Rule,       // 13 rules, borders
    Emphasis,   // 14 emphasis
    Keyword,    // 15 code keyword
    String,     // 16 code string, added diff line
    Comment,    // 17 code comment
    Number,     // 18 code number
    Function,   // 19 code function
    Type,       // 20 code type
    Count
};

using DocumentPalette = std::array<Rgb, static_cast<std::size_t>(Ink::Count)>;

const DocumentPalette& Colors(Theme theme) noexcept;

// Positions are code point offsets into Document::text.
struct Heading {
    std::string title;
    std::string slug;           // GitHub style anchor, unique within the document
    unsigned level = 1;         // 1 to 6
    long position = 0;
};

struct Link {
    std::string target;         // href or image src exactly as written, entities decoded
    long start = 0;
    long end = 0;
    std::string label;          // visible text
};

enum class SpanKind {
    // Blocks. Each covers its text without the closing newline; a block
    // spans several buffer lines only for a code block, one per code line.
    Paragraph,
    Heading,                    // level = heading level
    CodeBlock,
    Rule,
    // Inline styles.
    Strong,
    Emphasis,
    Strike,
    Code,
    Link,                       // also images not drawn as pictures, shown as their label
    Syntax,                     // a coloured run inside a code block; `ink` is its colour
};

struct Span {
    SpanKind kind = SpanKind::Paragraph;
    long start = 0;
    long end = 0;
    Ink ink = Ink::Body;        // Syntax only
    unsigned level = 0;         // heading level
    unsigned listDepth = 0;     // blocks only: nesting inside lists
    unsigned quoteDepth = 0;    // blocks only: nesting inside block quotes
    bool marker = false;        // block starts with a bullet or number and a tab
};

enum class Align { Default, Left, Center, Right };

struct TableCell {
    long start = 0;             // after the tab that opens the cell
    long end = 0;
};

struct TableRow {
    long start = 0;             // the row's leading tab
    long end = 0;               // before the newline
    bool header = false;
    std::vector<TableCell> cells;
};

// Each row is one line, "\tcell\tcell\n": every cell follows a tab, so
// the window aligns columns with tab stops, the first one included.
struct Table {
    long start = 0;
    long end = 0;
    unsigned columns = 0;
    unsigned listDepth = 0;
    unsigned quoteDepth = 0;
    std::vector<Align> align;   // one per column
    std::vector<TableRow> rows;
};

// An image drawn as a picture. The text holds one U+FFFC OBJECT
// REPLACEMENT CHARACTER in its place, which the window swaps for the
// picture; the image's link covers that character, so clicking the
// picture opens it.
struct Picture {
    long position = 0;
    std::string target;         // image src exactly as written, entities decoded
    unsigned listDepth = 0;
    unsigned quoteDepth = 0;
    unsigned columns = 0;       // columns of the table it sits in, 0 outside tables
};

// Where a run of reader text came from, so a place in the reader can be
// found again in the Markdown file (Edit externally opens the editor there).
struct SourceMark {
    long position = 0;          // in Document::text
    std::size_t offset = 0;     // byte offset into the Markdown given to RenderMarkdown
};

struct Document {
    std::string text;           // UTF-8, '\n' between lines
    long length = 0;            // code points in `text`
    std::vector<Heading> headings;
    std::vector<Link> links;
    std::vector<Span> spans;    // in order of their end, inner before outer
    std::vector<Table> tables;
    std::vector<Picture> pictures;
    std::vector<SourceMark> sources;   // in reader order
};

// The Markdown byte offset of the text shown at reader `position`, found
// from the text run that holds it and kept on that run's line. 0 when
// nothing is known.
std::size_t SourceOffset(const Document& document, std::string_view markdown, long position);

// A byte offset into UTF-8 Markdown as an editor counts it: line and
// column 1 based, the column in code points, as GtkTextIter counts.
struct SourcePlace {
    std::size_t line = 1;
    std::size_t column = 1;
};
SourcePlace LocateSource(std::string_view markdown, std::size_t offset);

// Says whether the window can draw the image `target` names. Images it
// cannot draw (remote URLs, missing files) are shown as "[Image: alt]"
// links instead.
using PictureCheck = std::function<bool(const std::string& target)>;

// True when the bytes are strict UTF-8: no overlong forms, surrogates or
// values past U+10FFFF. Null bytes are allowed.
bool IsUtf8(std::string_view bytes) noexcept;

// Number of code points in valid UTF-8 text.
long CountCodePoints(std::string_view text) noexcept;

// Appends one code point as UTF-8.
void AppendUtf8(std::string& output, char32_t value);

// Decodes bytes as Windows-1252. The five bytes the code page leaves
// undefined become the C1 control of the same value, as Windows does.
std::string FromWindows1252(std::string_view bytes);

// Returns UTF-8. Accepts UTF-8 with or without a BOM and UTF-16 with a BOM;
// anything else is decoded as Windows-1252, the legacy code page of the
// Windows files this reader most often meets.
// `encoding` is in and out: pass what the last good read found (Unknown on
// first load), and it is updated to what this read found. A file known to
// be UTF-8 that now ends mid-character is a write still in progress and
// throws; on first load the same bytes are taken as Windows-1252, since a
// complete legacy file can end in what looks like a UTF-8 lead byte.
// Also throws for files over 64 MB and for short reads.
std::string ReadMarkdown(const std::filesystem::path& path, Encoding& encoding);

std::string Slug(std::string_view text);

// Decodes %XX escapes in a link target. Returns the text unchanged when the
// decoded bytes are not valid UTF-8, so a stray '%' still finds its file.
std::string DecodeUrl(std::string_view text);

// YAML front matter: "---" alone on the first line, closed by a "---" or
// "..." line. Returns the byte offset where the Markdown body starts, 0
// when there is no front matter; `yaml` gets the lines in between.
std::size_t FrontMatter(std::string_view markdown, std::string_view& yaml);

// Throws when the Markdown is not valid UTF-8 or cannot be parsed. Front
// matter is shown as a YAML code block, :shortcode: emoji in ordinary text
// are replaced, and code blocks get Syntax spans for their language.
// Without `pictures`, every image is shown as a link.
Document RenderMarkdown(std::string_view markdown, const PictureCheck& pictures = {});

} // namespace xmdv::core
