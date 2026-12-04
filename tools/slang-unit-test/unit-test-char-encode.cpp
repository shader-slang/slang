// unit-test-char-encode.cpp

#include "core/slang-char-encode.h"
#include "unit-test/slang-unit-test.h"

using namespace Slang;

SLANG_UNIT_TEST(charEncode, NoRenderApi)
{
    // An ASCII file with a single stray NUL has one pair with exactly one NUL, which is not
    // evidence of a 16-bit encoding: the content must stay UTF-8 so the lexer can diagnose
    // the NUL instead of the whole file being transcoded into garbage.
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
}
