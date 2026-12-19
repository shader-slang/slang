// unit-test-char-encode.cpp

#include "core/slang-char-encode.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(charEncode, NoRenderApi)
{
    // An ASCII file with a single stray NUL has one pair with exactly one NUL, which is not
    // evidence of a 16-bit encoding: the content must stay UTF-8 so the lexer can diagnose
    // the NUL instead of the whole file being transcoded into garbage. The `sizeof(...) - 1`
    // is load-bearing: it strips the literal's implicit trailing NUL, and keeping it would
    // make the buffer odd-length, so the even-size guard in determineEncoding would return
    // UTF-8 before the majority heuristic runs and this case would pass on unfixed code.
    {
        const Byte asciiWithStrayNul[] = "int before;\0\n#error after-nul\n";
        size_t offset = 123;
        SLANG_CHECK(
            CharEncoding::determineEncoding(
                asciiWithStrayNul,
                sizeof(asciiWithStrayNul) - 1,
                offset) == CharEncodeType::UTF8);
        SLANG_CHECK(offset == 0);
    }

    // Without a BOM, ASCII-dominant 16-bit text is identified by a NUL in the same half of
    // the majority of byte pairs. The encoding names are relative to the host byte order,
    // matching the endianness conditional in CharEncoding::determineEncoding itself.
#if SLANG_LITTLE_ENDIAN
    const CharEncodeType littleEndianFile = CharEncodeType::UTF16;
    const CharEncodeType bigEndianFile = CharEncodeType::UTF16Reversed;
#else
    const CharEncodeType littleEndianFile = CharEncodeType::UTF16Reversed;
    const CharEncodeType bigEndianFile = CharEncodeType::UTF16;
#endif
    {
        const Byte littleEndianContent[] = "i\0n\0t\0 \0x\0;\0\n\0";
        size_t offset = 123;
        SLANG_CHECK(
            CharEncoding::determineEncoding(
                littleEndianContent,
                sizeof(littleEndianContent) - 1,
                offset) == littleEndianFile);
        SLANG_CHECK(offset == 0);
    }
    {
        const Byte bigEndianContent[] = "\0i\0n\0t\0 \0x\0;\0\n";
        size_t offset = 123;
        SLANG_CHECK(
            CharEncoding::determineEncoding(
                bigEndianContent,
                sizeof(bigEndianContent) - 1,
                offset) == bigEndianFile);
        SLANG_CHECK(offset == 0);
    }

    // The boundary cases pin the strict majority: exactly half of the pairs carrying a lone
    // null stays UTF-8, and a majority that is not unanimous (one non-ASCII code unit among
    // the ASCII ones) is still detected as 16-bit.
    {
        const Byte halfLoneNul[] = "\x22\x6F"
                                   "\x57\x5B"
                                   "a\0b\0";
        size_t offset = 123;
        SLANG_CHECK(
            CharEncoding::determineEncoding(halfLoneNul, sizeof(halfLoneNul) - 1, offset) ==
            CharEncodeType::UTF8);
        SLANG_CHECK(offset == 0);
    }
    {
        const Byte interiorMajority[] = "i\0n\0t\0 \0"
                                        "\x2D\x4E"
                                        "\n\0";
        size_t offset = 123;
        SLANG_CHECK(
            CharEncoding::determineEncoding(
                interiorMajority,
                sizeof(interiorMajority) - 1,
                offset) == littleEndianFile);
        SLANG_CHECK(offset == 0);
    }

    // A buffer whose lone-null pairs are a minority is knowingly left to the UTF-8
    // assumption: mostly non-ASCII 16-bit text carries no consistent null-half signal, and
    // detecting it would re-open the stray-NUL bug for near-ASCII files.
    {
        const Byte minorityLoneNul[] = "\x22\x6F"
                                       "\x57\x5B"
                                       "\x22\x6F"
                                       "\x57\x5B"
                                       "a\0b\0";
        size_t offset = 123;
        SLANG_CHECK(
            CharEncoding::determineEncoding(minorityLoneNul, sizeof(minorityLoneNul) - 1, offset) ==
            CharEncodeType::UTF8);
        SLANG_CHECK(offset == 0);
    }

    // A tie means the lone nulls appear in both halves, so no byte order can be inferred;
    // the tie keeps the native order, which CharEncodeType::UTF16 names on every host.
    {
        const Byte tiedNullHalves[] = "\x00\x01"
                                      "a\0"
                                      "\x00\x02"
                                      "b\0";
        size_t offset = 123;
        SLANG_CHECK(
            CharEncoding::determineEncoding(tiedNullHalves, sizeof(tiedNullHalves) - 1, offset) ==
            CharEncodeType::UTF16);
        SLANG_CHECK(offset == 0);
    }
}
