// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

import slang.runtime.window.simple_input;
import slang.runtime.window.simple_window;

export public class Mixer
{
    public float gain;
    public int frames;
    public float2 origin;
    public float3 tint;
    public float4 weights;
    public float2 samples[2];
    public int offsets[2];
    public uint indices[2];
    public float gains[2];

    [host]
    export public float3 scaled(float3 input) { return input * gain; }

    [host]
    export public __init()
    {
        gain = 1.0;
        frames = 0;
        origin = float2(0.0);
        tint = float3(1.0);
        weights = float4(0.0);
    }
}

[host]
float main(Window window, Mixer mixer)
{
    float sum = 0;
    while (processWindowEvents(window))
    {
        print("tick");
        sum += mixer.gain;
        InputEvent event = pollInputEvent(window);
        if (event.type == InputEventType.windowResize)
            event = pollInputEvent(window);
        if (event.type == InputEventType.mouseMove)
            sum += event.pos.x;
        if (mixer.frames < 2)
        {
            mixer.samples[mixer.frames] = mixer.tint.xy + mixer.origin;
            mixer.offsets[mixer.frames] = -mixer.frames;
            mixer.indices[mixer.frames] = uint(mixer.frames + 1);
            mixer.gains[mixer.frames] = mixer.gain;
        }
        mixer.frames++;
    }
    return sum;
}
