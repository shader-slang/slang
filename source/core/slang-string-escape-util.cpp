#include "slang-string-escape-util.h"

#include "slang-char-util.h"
#include "slang-com-helper.h"
#include "slang-memory-arena.h"
#include "slang-text-io.h"

namespace Slang
{

// !!!!!!!!!!!!!!!!!!!!!!!!!! SpaceStringEscapeHandler !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

class SpaceStringEscapeHandler : public StringEscapeHandler
{
public:
    typedef StringEscapeHandler Super;

    virtual bool isQuotingNeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE
    {
        return isEscapingNeeded(slice);
    }

    virtual bool isEscapingNeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE;
    virtual bool isUnescapingNeeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE;

    virtual SlangResult appendEscaped(const UnownedStringSlice& slice, StringBuilder& out)
        SLANG_OVERRIDE;
    virtual SlangResult appendUnescaped(const UnownedStringSlice& slice, StringBuilder& out)
        SLANG_OVERRIDE;
    virtual SlangResult lexQuoted(const char* cursor, const char** outCursor) SLANG_OVERRIDE;

    SpaceStringEscapeHandler()
        : Super('"')
    {
    }
};

bool SpaceStringEscapeHandler::isEscapingNeeded(const UnownedStringSlice& slice)
{
    return slice.indexOf(' ') >= 0;
}

bool SpaceStringEscapeHandler::isUnescapingNeeeded(const UnownedStringSlice& slice)
{
    SLANG_UNUSED(slice);
    // As it stands we never have to unescape
    return false;
}

SlangResult SpaceStringEscapeHandler::appendUnescaped(
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    if (slice.indexOf('"') >= 0)
    {
        return SLANG_FAIL;
    }

    out.append(slice);
    return SLANG_OK;
}

SlangResult SpaceStringEscapeHandler::appendEscaped(
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    if (slice.indexOf('"') >= 0)
    {
        return SLANG_FAIL;
    }
    out.append(slice);
    return SLANG_OK;
}

/* static */ SlangResult SpaceStringEscapeHandler::lexQuoted(
    const char* cursor,
    const char** outCursor)
{
    *outCursor = cursor;

    if (*cursor != m_quoteChar)
    {
        return SLANG_FAIL;
    }
    cursor++;

    for (;;)
    {
        const char c = *cursor;
        if (c == m_quoteChar)
        {
            *outCursor = cursor + 1;
            return SLANG_OK;
        }
        switch (c)
        {
        case 0:
        case '\n':
        case '\r':
            {
                // Didn't hit closing quote!
                return SLANG_FAIL;
            }
        default:
            {
                ++cursor;
                break;
            }
        }
    }
}


// !!!!!!!!!!!!!!!!!!!!!!!!!! CppStringEscapeHandler !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

class CppStringEscapeHandler : public StringEscapeHandler
{
public:
    typedef StringEscapeHandler Super;

    virtual bool isQuotingNeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE
    {
        SLANG_UNUSED(slice);
        return true;
    }
    virtual bool isEscapingNeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE;
    virtual bool isUnescapingNeeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE;
    virtual SlangResult appendEscaped(const UnownedStringSlice& slice, StringBuilder& out)
        SLANG_OVERRIDE;
    virtual SlangResult appendUnescaped(const UnownedStringSlice& slice, StringBuilder& out)
        SLANG_OVERRIDE;
    virtual SlangResult lexQuoted(const char* cursor, const char** outCursor) SLANG_OVERRIDE;

    CppStringEscapeHandler()
        : Super('"')
    {
    }
};

static char _getCppEscapedChar(char c)
{
    switch (c)
    {
    case '\b':
        return 'b';
    case '\f':
        return 'f';
    case '\n':
        return 'n';
    case '\r':
        return 'r';
    case '\a':
        return 'a';
    case '\t':
        return 't';
    case '\v':
        return 'v';
    case '\'':
        return '\'';
    case '\"':
        return '"';
    case '\\':
        return '\\';
    default:
        return 0;
    }
}

static char _getCppUnescapedChar(char c)
{
    switch (c)
    {
    case 'b':
        return '\b';
    case 'f':
        return '\f';
    case 'n':
        return '\n';
    case 'r':
        return '\r';
    case 'a':
        return '\a';
    case 't':
        return '\t';
    case 'v':
        return '\v';
    case '\'':
        return '\'';
    case '\"':
        return '"';
    case '\\':
        return '\\';
    default:
        return 0;
    }
}

bool CppStringEscapeHandler::isUnescapingNeeeded(const UnownedStringSlice& slice)
{
    return slice.indexOf('\\') >= 0;
}

/* static */ bool CppStringEscapeHandler::isEscapingNeeded(const UnownedStringSlice& slice)
{
    const char* cur = slice.begin();
    const char* const end = slice.end();

    for (; cur < end; ++cur)
    {
        const char c = *cur;

        switch (c)
        {
        case '\'':
        case '\"':
        case '\\':
            {
                // Strictly speaking ' shouldn't need a quote if in a C style string.
                return true;
            }
        default:
            {
                if (c < ' ' || c >= 0x7e)
                {
                    return true;
                }
                break;
            }
        }
    }
    return false;
}

SlangResult CppStringEscapeHandler::appendEscaped(
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    const char* start = slice.begin();
    const char* cur = start;
    const char* const end = slice.end();

    // TODO(JS): A cleverer implementation might support U and u prefixing for unicode characters.
    // For now we just stick with hex if it's not 'regular' ascii.

    for (; cur < end; ++cur)
    {
        const char c = *cur;
        const char escapedChar = _getCppEscapedChar(c);

        if (escapedChar)
        {
            // Flush
            if (start < cur)
            {
                out.append(start, cur);
            }

            out.appendChar('\\');
            out.appendChar(escapedChar);

            start = cur + 1;
        }
        else if (c < ' ' || c > 126)
        {
            // Flush
            if (start < cur)
            {
                out.append(start, cur);
            }

            // NOTE! There is a possible flaw around checking 'next' character (used for outputting
            // oct and hex) If a string is constructed appended in parts, the next character is not
            // available so the problem below can still occur.

            // Another solution to this problem would be to output "", but that makes some other
            // assumptions For example Slang doesn't support that style.

            // C++ greedily consumes hex/octal digits. This is a problem if we have bytes
            // 0, '1' as by default this will output as
            // "\x001" which is the single character byte 1.

            // Note this claims \x is followed with up to 3 hex digits
            // https://msdn.microsoft.com/en-us/library/69ze775t.aspx
            // But the following claims otherwise
            // https://en.cppreference.com/w/cpp/language/string_literal

            // On testing in Visual Studio hex can indeed be more than 3 digits

            // There is a problem outputting values in hex, because C++ allows *any* amount of hex
            // digits. We could work around with \u \U but they are later extensions (C++11) and
            // have other issue

            // The solution taken here is to always output as octal, because octal can be at most 3
            // digits.

            // Special case handling of 0
            if (c == 0 && !(cur + 1 < end && CharUtil::isOctalDigit(cur[1])))
            {
                // We can just output as (octal) "\0"
                out.append("\\0");
            }
            else
            {
                // A slightly more sophisticated implementation could output less digits if needed,
                // if not followed by an octal digit, but for now we go simple and output all 3
                // digits

                const uint32_t v = uint32_t(c);

                char buf[4];
                buf[0] = '\\';
                buf[1] = ((v >> 6) & 3) + '0';
                buf[2] = ((v >> 3) & 7) + '0';
                buf[3] = ((v >> 0) & 7) + '0';

                out.append(buf, buf + 4);
            }

            start = cur + 1;
        }
    }

    // Flush anything remaining
    if (start < end)
    {
        out.append(start, end);
    }
    return SLANG_OK;
}

SlangResult CppStringEscapeHandler::appendUnescaped(
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    const char* start = slice.begin();
    const char* cur = start;
    const char* const end = slice.end();

    while (cur < end)
    {
        const char c = *cur;

        if (c == '\\')
        {
            // Flush
            if (start < cur)
            {
                out.append(start, cur);
            }

            /// Next
            cur++;

            if (cur >= end)
            {
                // Missing character following '\'
                return SLANG_FAIL;
            }

            const char nextC = *cur++;

            // Need to handle various escape sequence cases
            switch (nextC)
            {
            case '\'':
            case '\"':
            case '\\':
            case '?':
            case 'a':
            case 'b':
            case 'f':
            case 'n':
            case 'r':
            case 't':
            case 'v':
                {
                    const char unescapedChar = _getCppUnescapedChar(nextC);
                    if (unescapedChar == 0)
                    {
                        // Don't know how to unescape that char
                        return SLANG_FAIL;
                    }
                    out.appendChar(unescapedChar);

                    start = cur;
                    break;
                }
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
                {
                    // Rewind back a character, as first digit is the 'nextC'
                    --cur;

                    // Don't need to check for enough characters, because there must be 1 - the
                    // nextC

                    // octal escape: up to 3 characters
                    int value = 0;

                    const char* octEnd = cur + 3;
                    octEnd = (octEnd > end) ? end : octEnd;

                    for (; cur < octEnd; ++cur)
                    {
                        const int digitValue = CharUtil::getOctalDigitValue(*cur);
                        if (digitValue < 0)
                        {
                            break;
                        }
                        value = (value << 3) | digitValue;
                    }
                    out.appendChar(char(value));

                    // Reset start
                    start = cur;
                    break;
                }
            case 'x':
                {
                    /// In the C++ standard we consume hex digits until we hit a non hex digit
                    uint32_t value = 0;
                    for (; cur < end && CharUtil::isHexDigit(*cur); ++cur)
                    {
                        const int digitValue = CharUtil::getHexDigitValue(*cur);
                        if (digitValue < 0)
                        {
                            return SLANG_FAIL;
                        }

                        value = (value << 4) | digitValue;
                    }

                    // If it's ascii, just output it
                    if (value < 0x80)
                    {
                        out.appendChar(char(value));
                    }
                    else
                    {
                        // It's arguable what is appropriate. We only decode/encode 4, which the
                        // current spec has, but 6 are possible, so lets go large.
                        const Index maxUtf8EncodeCount = 6;

                        char* chars = out.prepareForAppend(maxUtf8EncodeCount);
                        int numChars = encodeUnicodePointToUTF8(Char32(value), chars);
                        out.appendInPlace(chars, numChars);
                    }

                    // Reset start
                    start = cur;
                    break;
                }
            case 'u':
            case 'U':
                {
                    // u implies 4 hex digits
                    // U implies 6.

                    // Work out how many digits we need
                    const Count digitCount = (nextC == 'u') ? 4 : 6;

                    // Do we have enough?
                    if (end - cur < digitCount)
                    {
                        return SLANG_FAIL;
                    }

                    uint32_t value = 0;
                    for (Index i = 0; i < digitCount; ++i)
                    {
                        const int digitValue = CharUtil::getHexDigitValue(cur[i]);
                        if (digitValue < 0)
                        {
                            return SLANG_FAIL;
                        }
                        value = (value << 4) | digitValue;
                    }
                    cur += digitCount;

                    // Encode to Utf8
                    // If it's ascii, just output it
                    if (value < 0x80)
                    {
                        out.appendChar(char(value));
                    }
                    else
                    {
                        // It's arguable what is appropriate. We only decode/encode 4, which the
                        // current spec has, but 6 are possible, so lets go large.
                        const Index maxUtf8EncodeCount = 6;

                        char* chars = out.prepareForAppend(maxUtf8EncodeCount);
                        int numChars = encodeUnicodePointToUTF8(Char32(value), chars);
                        out.appendInPlace(chars, numChars);
                    }

                    // Reset start
                    start = cur;
                    break;
                }
            default:
                {
                    return SLANG_FAIL;
                }
            }
        }
        else
        {
            // Next char
            ++cur;
        }
    }

    if (start < end)
    {
        out.append(start, end);
    }

    return SLANG_OK;
}

SlangResult CppStringEscapeHandler::lexQuoted(const char* cursor, const char** outCursor)
{
    *outCursor = cursor;

    if (*cursor != m_quoteChar)
    {
        return SLANG_FAIL;
    }
    cursor++;

    for (;;)
    {
        const char c = *cursor;
        if (c == m_quoteChar)
        {
            *outCursor = cursor + 1;
            return SLANG_OK;
        }
        switch (c)
        {
        case 0:
        case '\n':
        case '\r':
            {
                // Didn't hit closing quote!
                return SLANG_FAIL;
            }
        case '\\':
            {
                ++cursor;
                // Need to handle various escape sequence cases
                switch (*cursor)
                {
                case '\'':
                case '\"':
                case '\\':
                case '?':
                case 'a':
                case 'b':
                case 'f':
                case 'n':
                case 'r':
                case 't':
                case 'v':
                    {
                        ++cursor;
                        break;
                    }
                case '0':
                case '1':
                case '2':
                case '3':
                case '4':
                case '5':
                case '6':
                case '7':
                    {
                        // octal escape: up to 3 characters
                        ++cursor;
                        for (int ii = 0; ii < 3; ++ii)
                        {
                            const char d = *cursor;
                            if (('0' <= d) && (d <= '7'))
                            {
                                ++cursor;
                                continue;
                            }
                            else
                            {
                                break;
                            }
                        }
                        break;
                    }
                case 'x':
                    {
                        // hexadecimal escape: any number of characters
                        ++cursor;
                        for (; CharUtil::isHexDigit(*cursor); ++cursor)
                            ;

                        // TODO: Unicode escape sequences
                        break;
                    }
                }
                break;
            }
        default:
            {
                ++cursor;
                break;
            }
        }
    }
}

// !!!!!!!!!!!!!!!!!!!!!!!!!! JSONStringEscapeHandler !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

class JSONStringEscapeHandler : public StringEscapeHandler
{
public:
    typedef StringEscapeHandler Super;

    virtual bool isQuotingNeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE
    {
        SLANG_UNUSED(slice);
        return true;
    }
    virtual bool isEscapingNeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE;
    virtual bool isUnescapingNeeeded(const UnownedStringSlice& slice) SLANG_OVERRIDE;
    virtual SlangResult appendEscaped(const UnownedStringSlice& slice, StringBuilder& out)
        SLANG_OVERRIDE;
    virtual SlangResult appendUnescaped(const UnownedStringSlice& slice, StringBuilder& out)
        SLANG_OVERRIDE;
    virtual SlangResult lexQuoted(const char* cursor, const char** outCursor) SLANG_OVERRIDE;

    JSONStringEscapeHandler()
        : Super('"')
    {
    }
};

bool JSONStringEscapeHandler::isUnescapingNeeeded(const UnownedStringSlice& slice)
{
    return slice.indexOf('\\') >= 0;
}

bool JSONStringEscapeHandler::isEscapingNeeded(const UnownedStringSlice& slice)
{
    const char* cur = slice.begin();
    const char* const end = slice.end();

    for (; cur < end; ++cur)
    {
        const char c = *cur;

        switch (c)
        {
        case '\"':
        case '\\':
        case '/':
            {
                return true;
            }
        default:
            {
                if (c < ' ' || c >= 0x7e)
                {
                    return true;
                }
                break;
            }
        }
    }
    return false;
}

SlangResult JSONStringEscapeHandler::lexQuoted(const char* cursor, const char** outCursor)
{
    // We've skipped the first "
    while (true)
    {
        const char c = *cursor++;

        switch (c)
        {
        case 0:
            return SLANG_FAIL;
        case '"':
            {
                *outCursor = cursor;
                return SLANG_OK;
            }
        case '\\':
            {
                const char nextC = *cursor;
                switch (nextC)
                {
                case '"':
                case '\\':
                case '/':
                case 'b':
                case 'f':
                case 'n':
                case 'r':
                case 't':
                    {
                        ++cursor;
                        break;
                    }
                case 'u':
                    {
                        cursor++;
                        for (Index i = 0; i < 4; ++i)
                        {
                            if (!CharUtil::isHexDigit(cursor[i]))
                            {
                                return SLANG_FAIL;
                            }
                        }
                        cursor += 4;
                        break;
                    }
                }
            }
        // Somewhat surprisingly it appears it's valid to have \r\n inside of quotes.
        default:
            break;
        }
    }
}

static char _getJSONEscapedChar(char c)
{
    switch (c)
    {
    case '\b':
        return 'b';
    case '\f':
        return 'f';
    case '\n':
        return 'n';
    case '\r':
        return 'r';
    case '\t':
        return 't';
    case '\\':
        return '\\';
    case '/':
        return '/';
    case '"':
        return '"';
    default:
        return 0;
    }
}

static char _getJSONUnescapedChar(char c)
{
    switch (c)
    {
    case 'b':
        return '\b';
    case 'f':
        return '\f';
    case 'n':
        return '\n';
    case 'r':
        return '\r';
    case 't':
        return '\t';
    case '\\':
        return '\\';
    case '/':
        return '/';
    case '"':
        return '"';
    default:
        return 0;
    }
}

static const char s_hex[] = "0123456789abcdef";

// The value _decodeWellFormedUTF8 returns for input that is not well-formed UTF-8.
static uint32_t const kInvalidCodePoint = ~uint32_t(0);

// Decode one well-formed UTF-8 sequence from the front of `ioSlice`, advancing past it.
// A sequence that is not well-formed UTF-8 — a stray continuation byte, a lead byte whose
// announced continuations are missing or malformed, an overlong encoding, or a value in
// the surrogate range or above U+10FFFF — leaves `ioSlice` unchanged and returns
// `kInvalidCodePoint`, so the caller can escape the offending byte as its value. The
// slice is expected to begin at a byte with the high bit set (the only caller enters the
// decode path only for such bytes), so an ASCII byte — well-formed on its own — is never
// decoded here and is reported invalid because no caller produces that case.
static uint32_t _decodeWellFormedUTF8(UnownedStringSlice& ioSlice)
{
    const Index length = ioSlice.getLength();
    SLANG_ASSERT(length > 0);
    const char* cur = ioSlice.begin();

    uint32_t codePoint = 0;
    unsigned int const leading = uint8_t(cur[0]);
    unsigned int mask = 0x80;

    Index count = 0;
    while (leading & mask)
    {
        count++;
        mask >>= 1;
    }

    // `count` is the announced length including the lead byte: 1 is a stray continuation
    // byte, and 5 or more is not a UTF-8 lead byte at all.
    if (count < 2 || count > 4 || count > length)
        return kInvalidCodePoint;

    // 0xC0 and 0xC1 only appear in overlong encodings of single-byte values.
    if (leading < 0xC2)
        return kInvalidCodePoint;

    for (Index i = 1; i < count; i++)
    {
        if ((uint8_t(cur[i]) & 0xC0) != 0x80)
            return kInvalidCodePoint;
    }

    codePoint = (leading & (mask - 1));
    for (Index i = 1; i < count; i++)
    {
        codePoint <<= 6;
        codePoint += (uint8_t(cur[i]) & 0x3F);
    }

    // Reject overlong encodings, surrogates, and values above the Unicode range.
    // kMinCodePointForLength is indexed by the announced sequence length; its first two
    // entries are never read, because every length below 2 was rejected above, and its
    // [2] entry can never fire, because a 2-byte lead that passes the 0xC2 check decodes
    // to at least 0x80 — both are kept so the table stays indexed by length.
    static uint32_t const kMinCodePointForLength[] = {0, 0, 0x80, 0x800, 0x10000};
    if (codePoint < kMinCodePointForLength[count] || codePoint > 0x10FFFF ||
        (codePoint >= 0xD800 && codePoint <= 0xDFFF))
        return kInvalidCodePoint;

    ioSlice = UnownedStringSlice(cur + count, ioSlice.end());
    return codePoint;
}

static void _appendHex16(uint32_t value, StringBuilder& out)
{
    // Let's go with hex
    char buf[] = "\\u0000";

    buf[2] = s_hex[(value >> 12) & 0xf];
    buf[3] = s_hex[(value >> 8) & 0xf];
    buf[4] = s_hex[(value >> 4) & 0xf];
    buf[5] = s_hex[(value >> 0) & 0xf];

    out.append(UnownedStringSlice(buf, 6));
}

// Parses exactly four hexadecimal digits starting at `cur` into `out`. Returns
// false (leaving `out` unmodified) if any of the four characters is not a hex
// digit. The caller is responsible for ensuring four characters are available.
static bool _parseHex4(const char* cur, uint32_t& out)
{
    uint32_t value = 0;
    for (Index i = 0; i < 4; ++i)
    {
        const char digitC = cur[i];

        uint32_t digitValue;
        if (digitC >= '0' && digitC <= '9')
        {
            digitValue = digitC - '0';
        }
        else if (digitC >= 'a' && digitC <= 'f')
        {
            digitValue = digitC - 'a' + 10;
        }
        else if (digitC >= 'A' && digitC <= 'F')
        {
            digitValue = digitC - 'A' + 10;
        }
        else
        {
            return false;
        }
        value = (value << 4) | digitValue;
    }
    out = value;
    return true;
}

SlangResult JSONStringEscapeHandler::appendEscaped(
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    const char* start = slice.begin();
    const char* cur = start;
    const char* const end = slice.end();

    for (; cur < end; ++cur)
    {
        const char c = *cur;

        const char escapedChar = _getJSONEscapedChar(c);

        if (escapedChar)
        {
            // Flush
            if (start < cur)
            {
                out.append(start, cur);
            }
            out.appendChar('\\');
            out.appendChar(escapedChar);

            start = cur + 1;
        }
        else if (uint8_t(c) & 0x80)
        {
            // Flush
            if (start < cur)
            {
                out.append(start, cur);
            }

            // String data can carry bytes that are not well-formed UTF-8 (a Slang
            // "\xNN" escape appends a raw byte), so a byte that does not decode to a
            // code point is escaped as its own value instead of asserting or decoding
            // garbage. Rejection consumes exactly one byte per iteration of this loop,
            // so a rejected multi-byte sequence is emitted as one \u00XX escape per
            // byte — deterministic, and every input byte keeps a distinct spelling.
            UnownedStringSlice remainingSlice(cur, end);
            uint32_t const codePoint = _decodeWellFormedUTF8(remainingSlice);
            if (codePoint == kInvalidCodePoint)
            {
                // The offending byte is consumed by the loop's own increment.
                _appendHex16(uint32_t(uint8_t(c)), out);
            }
            else
            {
                // JSON only has 16-bit \u escapes, so a code point >= 0x10000 must be
                // written as a UTF-16 surrogate pair (two \u escapes). Encode the code
                // point to one or two UTF-16 code units and emit each as \uXXXX. For
                // example U+10FFFD becomes "􏿽". Truncating to 16 bits here
                // (as a single \uXXXX) silently corrupts every astral character.
                Char16 utf16[2];
                const int utf16Count = encodeUnicodePointToUTF16(Char32(codePoint), utf16);
                for (int i = 0; i < utf16Count; ++i)
                {
                    _appendHex16(utf16[i], out);
                }

                cur = remainingSlice.begin() - 1;
            }
            start = cur + 1;
        }
        else if (uint8_t(c) < ' ' || (c >= 0x7e))
        {
            if (start < cur)
            {
                out.append(start, cur);
            }

            _appendHex16(uint32_t(c), out);

            start = cur + 1;
        }
        else
        {
            // Can go out as it is
        }
    }

    // Flush at the end
    if (start < end)
    {
        out.append(start, end);
    }
    return SLANG_OK;
}

SlangResult JSONStringEscapeHandler::appendUnescaped(
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    const char* start = slice.begin();
    const char* cur = start;
    const char* const end = slice.end();

    for (; cur < end; ++cur)
    {
        const char c = *cur;

        if (c == '\\')
        {
            // Flush
            if (start < cur)
            {
                out.append(start, cur);
            }

            /// Next
            cur++;

            if (cur >= end)
            {
                return SLANG_FAIL;
            }

            // Need to handle various escape sequence cases
            switch (*cur)
            {
            case '\"':
            case '\\':
            case '/':
            case 'b':
            case 'f':
            case 'n':
            case 'r':
            case 't':
                {
                    const char unescapedChar = _getJSONUnescapedChar(*cur);
                    if (unescapedChar == 0)
                    {
                        // Don't know how to unescape that char
                        return SLANG_FAIL;
                    }
                    out.appendChar(unescapedChar);

                    start = cur + 1;
                    break;
                }
            case 'u':
                {
                    uint32_t value = 0;
                    cur++;

                    // Test the remaining length with pointer subtraction rather than
                    // forming `cur + 4`: if fewer than four hex digits remain, `cur + 4`
                    // would point past one-past-the-end, which is undefined behavior per
                    // [expr.add]. Subtraction of two pointers into the same buffer is
                    // always well-defined (same idiom as `end - cur < digitCount` in
                    // CppStringEscapeHandler::appendUnescaped above).
                    if (end - cur < 4)
                    {
                        return SLANG_FAIL;
                    }

                    if (!_parseHex4(cur, value))
                    {
                        return SLANG_FAIL;
                    }
                    cur += 4;

                    // A code point >= 0x10000 is encoded in JSON as a UTF-16
                    // surrogate pair (two consecutive \u escapes). When we read a
                    // high surrogate (0xD800-0xDBFF) followed by a low surrogate
                    // (0xDC00-0xDFFF), combine them back into the single code point
                    // before encoding to UTF-8. Without this each surrogate half
                    // would be encoded on its own, corrupting the character.
                    // As above, the look-ahead room for a second `\uXXXX` escape is
                    // tested with `end - cur >= 6` rather than `cur + 6 <= end`, so we
                    // never form a pointer past one-past-the-end (undefined per [expr.add])
                    // when the high surrogate is the last thing in the buffer.
                    if (value >= 0xD800 && value <= 0xDBFF && end - cur >= 6 && cur[0] == '\\' &&
                        cur[1] == 'u')
                    {
                        uint32_t low = 0;
                        if (_parseHex4(cur + 2, low) && low >= 0xDC00 && low <= 0xDFFF)
                        {
                            value = 0x10000 + ((value - 0xD800) << 10) + (low - 0xDC00);
                            cur += 6;
                        }
                    }

                    // Need to encode in UTF8 to concat

                    char buf[8];
                    int len = encodeUnicodePointToUTF8(Char32(value), buf);

                    out.append(buf, buf + len);

                    start = cur;
                    cur--;
                    break;
                }
            default:
                {
                    // Can't decode
                    return SLANG_FAIL;
                }
            }
        }
    }

    // Flush
    if (start < end)
    {
        out.append(start, end);
    }

    return SLANG_OK;
}

// !!!!!!!!!!!!!!!!!!!!!!!!!! StringEscapeUtil !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

static CppStringEscapeHandler g_cppHandler;
static SpaceStringEscapeHandler g_spaceHandler;
static JSONStringEscapeHandler g_jsonHandler;

StringEscapeUtil::Handler* StringEscapeUtil::getHandler(Style style)
{
    switch (style)
    {
    case Style::Cpp:
        return &g_cppHandler;
    case Style::Space:
        return &g_spaceHandler;
    case Style::JSON:
        return &g_jsonHandler;
    // TODO(JS): For now we make Slang language string encoding/decoding the same as C++
    // That may not be desirable because C++ has a variety of surprising edge cases (for example
    // around \x)
    case Style::Slang:
        return &g_cppHandler;
    default:
        return nullptr;
    }
}

/* static */ SlangResult StringEscapeUtil::appendQuoted(
    Handler* handler,
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    const char quoteChar = handler->getQuoteChar();
    out.appendChar(quoteChar);
    SlangResult res = handler->appendEscaped(slice, out);
    out.appendChar(quoteChar);
    return res;
}

/* static */ SlangResult StringEscapeUtil::appendUnquoted(
    Handler* handler,
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    const Index len = slice.getLength();

    const char quoteChar = handler->getQuoteChar();
    SLANG_UNUSED(quoteChar);

    // Must have quote characters around if
    SLANG_ASSERT(len >= 2 && slice[0] == quoteChar && slice[len - 1] == quoteChar);

    return handler->appendUnescaped(slice.subString(1, len - 2), out);
}

/* static */ SlangResult StringEscapeUtil::appendMaybeQuoted(
    Handler* handler,
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    if (handler->isQuotingNeeded(slice))
    {
        return appendQuoted(handler, slice, out);
    }
    else
    {
        out.append(slice);
        return SLANG_OK;
    }
}

/* static */ UnownedStringSlice StringEscapeUtil::maybeUnquoteCommandLineArg(
    UnownedStringSlice slice)
{
    // If the slice is quoted, unquote it, else return as is
    if (slice.startsWith("\'") || slice.startsWith("\""))
    {
        const Index len = slice.getLength();
        if (len >= 2 && slice[len - 1] == slice[0])
        {
            // Unquote it
            return UnownedStringSlice(slice.begin() + 1, len - 2);
        }
    }
    return slice;
}

/* static */ bool StringEscapeUtil::isQuoted(char quoteChar, UnownedStringSlice& slice)
{
    const Index len = slice.getLength();
    return len >= 2 && slice[0] == quoteChar && slice[len - 1] == quoteChar;
}

/* static */ UnownedStringSlice StringEscapeUtil::unquote(
    char quoteChar,
    const UnownedStringSlice& slice)
{
    const Index len = slice.getLength();
    if (len >= 2 && slice[0] == quoteChar && slice[len - 1] == quoteChar)
    {
        return UnownedStringSlice(slice.begin() + 1, len - 2);
    }
    SLANG_ASSERT(!"Not quoted!");
    return UnownedStringSlice();
}

/* static */ SlangResult StringEscapeUtil::appendMaybeUnquoted(
    Handler* handler,
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    const char quoteChar = handler->getQuoteChar();

    const Index len = slice.getLength();

    if (len >= 2 && slice[0] == quoteChar && slice[len - 1] == quoteChar)
    {
        return appendUnquoted(handler, slice, out);
    }
    else
    {
        out.append(slice);
        return SLANG_OK;
    }
}

/* static */ SlangResult StringEscapeUtil::isUnescapeShellLikeNeeded(
    Handler* handler,
    const UnownedStringSlice& slice)
{
    return slice.indexOf(handler->getQuoteChar()) >= 0;
}

/* static */ SlangResult StringEscapeUtil::unescapeShellLike(
    Handler* handler,
    const UnownedStringSlice& slice,
    StringBuilder& out)
{
    StringBuilder buf;
    const char quoteChar = handler->getQuoteChar();

    UnownedStringSlice remaining(slice);

    while (remaining.getLength())
    {
        const Index index = remaining.indexOf(quoteChar);

        if (index < 0)
        {
            out.append(remaining);
            return SLANG_OK;
        }

        // Append the bit before
        out.append(remaining.head(index));

        // Okay we need to lex to the end

        const char* quotedEnd = nullptr;
        SLANG_RETURN_ON_FAIL(handler->lexQuoted(remaining.begin() + index, &quotedEnd));

        // Unescape it
        SLANG_RETURN_ON_FAIL(
            appendUnquoted(handler, UnownedStringSlice(remaining.begin() + index, quotedEnd), out));

        // Fix up remaining
        remaining = UnownedStringSlice(quotedEnd, remaining.end());
    }

    return SLANG_OK;
}

String StringEscapeUtil::escapeString(UnownedStringSlice input, StringEscapeUtil::Style style)
{
    StringBuilder sb;
    auto handler = StringEscapeUtil::getHandler(style);
    StringEscapeUtil::appendQuoted(handler, input, sb);
    return sb.produceString();
}

String StringEscapeUtil::unescapeString(UnownedStringSlice input, StringEscapeUtil::Style style)
{
    StringBuilder sb;
    auto handler = StringEscapeUtil::getHandler(style);
    StringEscapeUtil::appendUnquoted(handler, input, sb);
    return sb.produceString();
}
} // namespace Slang
