# Atari 2600 Harmony Mandelbrot

This is a separate 32 KB CDFJ+ cartridge for Harmony, Harmony Encore, and Stella. The 6507 draws a fixed NTSC frame from five cartridge RAM streams. The ARM coprocessor computes a 32 × 96 image with 32-bit Q16 fixed-point coordinates and 32 Mandelbrot iterations per pixel. Every row is computed independently; vertical symmetry is not used. Each sampled row appears on two scanlines.

Build with `make -C atari2600harmony`. The ROM is `atari2600harmony/build/mandelbrot-cdfj.bin`. The build needs `dasm`, `arm-none-eabi-gcc`, and `arm-none-eabi-objcopy`. The original `atari2600brot` target has its own Makefile and needs only `ca65`, `ld65`, and Python.

Move joystick 0 left or right to position the centerline tick. Press fire to zoom around its column. The console Reset switch restores the initial view. Rendering progresses over multiple frames, with bounded ARM work during blanking and overscan.

The four `driver/cdfjplus48_p*.bin` pieces are CDFJ+ driver version 48 from [Aganarr's CDFJ+ template](https://github.com/Aganarr/CDFJplus-template), credited there to Chris Walton, Fred Quimby, Darrell Spice Jr., and John Champeau. They form the 2 KB cartridge driver after the three configurable fast-fetch bytes are inserted. The ARM boot entry is adapted from that template. The 6507 kernel, ARM renderer, linker script, and Makefile here are specific to this project.
