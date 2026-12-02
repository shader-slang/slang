// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

#include "hgvm-test-helpers.h"
#include "slang-hgvm/slang-hgvm-image-io.h"
#include "tinyexr/tinyexr.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

using namespace Slang;
using namespace Slang::HGVM;

namespace
{
// Models a forward-only transport that splits even header fields across reads.
struct ShortEXRReader : SequentialByteReader
{
    ConstArrayView<uint8_t> bytes;
    size_t offset = 0;

    SlangResult read(void* destination, size_t capacity, size_t& count) override
    {
        count = std::min({capacity, size_t(bytes.getCount()) - offset, size_t(7)});
        memcpy(destination, bytes.getBuffer() + offset, count);
        offset += count;
        return SLANG_OK;
    }
};
} // namespace

SLANG_UNIT_TEST(hgvmEXRCompressedScanlines, NoRenderApi)
{
    // A partial final block, nonconstant HDR/negative values, optional alpha, and HALF storage
    // exercise the framing adapter and channel conversion independently of any downloaded asset.
    for (int compression :
         {TINYEXR_COMPRESSIONTYPE_NONE,
          TINYEXR_COMPRESSIONTYPE_RLE,
          TINYEXR_COMPRESSIONTYPE_ZIPS,
          TINYEXR_COMPRESSIONTYPE_ZIP,
          TINYEXR_COMPRESSIONTYPE_PIZ})
    {
        for (int channelCount : {3, 4})
        {
            for (int storageType : {TINYEXR_PIXELTYPE_HALF, TINYEXR_PIXELTYPE_FLOAT})
            {
                constexpr int width = 19, height = 35;
                List<float> planes[4];
                unsigned char* planePointers[4];
                EXRChannelInfo channels[4] = {};
                int types[4], requestedTypes[4];
                const char* names[] = {"B", "G", "R", "A"};
                for (int c = 0; c < channelCount; ++c)
                {
                    planes[c].setCount(width * height);
                    for (int i = 0; i < width * height; ++i)
                        planes[c][i] = float((i % 31) - 4 + c * 32) / 16.0f;
                    planePointers[c] = reinterpret_cast<unsigned char*>(planes[c].getBuffer());
                    strcpy(channels[c].name, names[c]);
                    channels[c].x_sampling = channels[c].y_sampling = 1;
                    types[c] = TINYEXR_PIXELTYPE_FLOAT;
                    requestedTypes[c] = storageType;
                }
                EXRImage source;
                InitEXRImage(&source);
                source.width = width;
                source.height = height;
                source.num_channels = channelCount;
                source.images = planePointers;
                EXRHeader header;
                InitEXRHeader(&header);
                header.num_channels = channelCount;
                header.channels = channels;
                header.pixel_types = types;
                header.requested_pixel_types = requestedTypes;
                header.compression_type = compression;
                unsigned char* encoded = nullptr;
                const char* codecError = nullptr;
                size_t size = SaveEXRImageToMemory(&source, &header, &encoded, &codecError);
                if (codecError)
                    FreeEXRErrorMessage(codecError);
                SLANG_CHECK_ABORT(size > 0);
                List<uint8_t> bytes;
                bytes.addRange(encoded, Index(size));
                free(encoded);
                // The decoder must leave the following stream record untouched.
                const uint8_t nextRecord[] = {0x12, 0x34, 0x56, 0x78};
                bytes.addRange(nextRecord, SLANG_COUNT_OF(nextRecord));
                ShortEXRReader reader;
                reader.bytes = bytes.getArrayView();
                DecodedTextureImage image;
                std::string error;
                uint64_t consumed = 0;
                SLANG_CHECK_ABORT(decodeTextureEXR(reader, image, consumed, error));
                SLANG_CHECK(consumed == size && reader.offset == size);
                SLANG_CHECK(image.width == width && image.height == height);
                for (int i = 0; i < width * height; ++i)
                {
                    for (int c = 0; c < 3; ++c)
                        SLANG_CHECK(image.rgba[i * 4 + c] == planes[2 - c][i]);
                    SLANG_CHECK(image.rgba[i * 4 + 3] == (channelCount == 4 ? planes[3][i] : 1.0f));
                }
                SLANG_CHECK(
                    !decodeTextureEXR(bytes.getArrayView(0, Index(size - 1)), image, error));
                SLANG_CHECK(!error.empty());
            }
        }
    }
}

namespace
{
struct ImageTestWriter : SequentialByteWriter
{
    List<uint8_t> bytes;
    bool failWrites = false;

    SlangResult write(ConstArrayView<uint8_t> data) override
    {
        if (failWrites)
            return SLANG_FAIL;
        bytes.addRange(data.getBuffer(), Index(size_t(data.getCount())));
        return SLANG_OK;
    }
};
} // namespace

SLANG_UNIT_TEST(hgvmLDRImageCodecs, NoRenderApi)
{
    // Odd dimensions and padded rows catch both codec orientation and RHI layout mistakes.
    constexpr uint32_t width = 19, height = 9;
    for (auto format : {rhi::Format::RGBA32Float, rhi::Format::RGBA8Unorm})
    {
        size_t pixelSize = format == rhi::Format::RGBA32Float ? 16 : 4;
        rhi::SubresourceLayout layout = {};
        layout.size = {width, height, 1};
        layout.rowPitch = width * pixelSize + 16;
        List<uint8_t> pixels;
        pixels.setCount(Index(layout.rowPitch * height));
        memset(pixels.getBuffer(), 0xcc, size_t(pixels.getCount()));
        List<float> expected;
        expected.setCount(width * height * 4);
        for (uint32_t y = 0; y < height; ++y)
        {
            for (uint32_t x = 0; x < width; ++x)
            {
                // Negative and HDR values must clamp for LDR output; alpha must not get gamma.
                float rgba[] =
                    {float(x) / (width - 1) * 1.5f - 0.25f, float(y) / (height - 1), 0.25f, 0.5f};
                for (size_t c = 0; c < 4; ++c)
                {
                    uint8_t value = uint8_t(std::lround(std::clamp(rgba[c], 0.0f, 1.0f) * 255));
                    expected[(y * width + x) * 4 + c] = float(value) / 255.0f;
                    if (format == rhi::Format::RGBA32Float)
                        memcpy(
                            pixels.getBuffer() + y * layout.rowPitch + x * pixelSize + c * 4,
                            &rgba[c],
                            4);
                    else
                        pixels[y * layout.rowPitch + x * pixelSize + c] = value;
                }
            }
        }
        TextureInfo info;
        info.type = rhi::TextureType::Texture2D;
        info.format = format;
        info.width = width;
        info.height = height;
        for (auto codec : {HGBCImageCodec::PNG, HGBCImageCodec::JPEG, HGBCImageCodec::BMP})
        {
            ImageTestWriter writer;
            uint64_t produced = 0;
            std::string error;
            SLANG_CHECK_ABORT(encodeTextureImage(
                codec,
                info,
                layout,
                pixels.getArrayView(),
                writer,
                produced,
                error));
            SLANG_CHECK(produced == uint64_t(writer.bytes.getCount()) && produced > 0);
            if (codec == HGBCImageCodec::JPEG)
            {
                // EOI-looking bytes in metadata must not terminate the sequential image frame.
                const uint8_t app[] = {0xff, 0xe1, 0, 6, 0xff, 0xd9, 0xff, 0xd8};
                writer.bytes.insertRange(2, app, SLANG_COUNT_OF(app));
            }
            List<uint8_t> encoded = writer.bytes;
            writer.bytes.addRange(encoded);
            writer.bytes.add(0x42);
            ShortEXRReader reader;
            reader.bytes = writer.bytes.getArrayView();
            for (int imageIndex = 0; imageIndex < 2; ++imageIndex)
            {
                DecodedTextureImage decoded;
                uint64_t consumed = 0;
                SLANG_CHECK_ABORT(decodeTextureImage(codec, reader, decoded, consumed, error));
                SLANG_CHECK(consumed == uint64_t(encoded.getCount()));
                SLANG_CHECK(reader.offset == size_t(encoded.getCount()) * (imageIndex + 1));
                SLANG_CHECK(decoded.width == width && decoded.height == height);
                for (Index i = 0; i < expected.getCount(); ++i)
                {
                    if (codec == HGBCImageCodec::JPEG)
                    {
                        if (i % 4 == 3)
                        {
                            SLANG_CHECK(decoded.rgba[i] == 1.0f);
                        }
                        else
                        {
                            SLANG_CHECK(std::abs(decoded.rgba[i] - expected[i]) < 0.09f);
                        }
                    }
                    else
                    {
                        SLANG_CHECK(decoded.rgba[i] == expected[i]);
                    }
                }
            }
            // Reject truncated data and a mismatched explicit format instead of accepting a
            // partial image or silently switching codecs based on its signature.
            size_t encodedSize = size_t(encoded.getCount());
            for (size_t length : {size_t(0), size_t(1), encodedSize / 2, encodedSize - 1})
            {
                ShortEXRReader truncated;
                truncated.bytes = encoded.getArrayView(0, Index(length));
                DecodedTextureImage decoded;
                uint64_t consumed = 0;
                SLANG_CHECK(!decodeTextureImage(codec, truncated, decoded, consumed, error));
                SLANG_CHECK(!error.empty());
            }
            ShortEXRReader mismatched;
            mismatched.bytes = encoded.getArrayView();
            DecodedTextureImage decoded;
            uint64_t consumed = 0;
            SLANG_CHECK(!decodeTextureImage(
                codec == HGBCImageCodec::PNG ? HGBCImageCodec::JPEG : HGBCImageCodec::PNG,
                mismatched,
                decoded,
                consumed,
                error));
            ImageTestWriter failingWriter;
            failingWriter.failWrites = true;
            SLANG_CHECK(!encodeTextureImage(
                codec,
                info,
                layout,
                pixels.getArrayView(),
                failingWriter,
                produced,
                error));
        }
    }
}
