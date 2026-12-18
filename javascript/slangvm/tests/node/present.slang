// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

import slang.runtime;

// The same frame number always renders the same color, including after fallback.
[host]
void main(Window window, int frames, int resizeAt)
{
    let surface = createSurface<TextureFormat::rgba8Unorm>(window);
    var size = surface.getDimensions();
    var image = allocateTexture2D<float4>(size.x, size.y);
    for (int i = 0; i < frames; ++i)
    {
        if (!processWindowEvents(window))
            break;
        if (i == resizeAt)
        {
            if (!resizeSurface(surface, size.x * 2, size.y))
                break;
            print("resized");
            size = surface.getDimensions();
            image = allocateTexture2D<float4>(size.x, size.y);
        }
        // Repeated waits must reserve the same slot, including after wrapping.
        if (!waitForSurface(surface) || !waitForSurface(surface))
            break;
        let red = float(i) / 8.0;
        Grid(size).dispatch((uint2 pixel) =>
        {
            image[pixel] = float4(red, 0.5, 0.25, 1.0);
        });
        RenderTarget2D<float4, TextureFormat::rgba8Unorm> target;
        if (tryAcquireSurfaceTexture(surface, target))
        {
            blitTexture2D(target, image);
            tryPresentSurface(surface);
        }
    }
}
