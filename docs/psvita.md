# PlayStation Vita build

The Vita build uses the VitaSDK toolchain, SDL2, and vitaGL. The SDK and Vita
ports for SDL2, libpng, libjpeg-turbo, OpenAL Soft, libmad, libvorbis, and
minizip must be installed before configuring.

```sh
cmake -S . -B build-vita -DES_VITA=ON \
  -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.cmake" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build-vita
```

The build produces `build-vita/endless-sky.vpk`. On first launch the bundled
resources are copied from the read-only application package to
`ux0:data/endless-sky/`. Configuration and saves are stored in that directory's
`config/` and `saves/` subdirectories; the error log is
`ux0:data/endless-sky/error.txt`.

The display is fixed at 960x544. Vita loads image dimensions at startup, then
decodes/uploads sprites when first drawn and keeps a 48 MiB least-recently-used
texture cache. Individual textures are reduced to at most 16 MiB if needed to
fit Vita limits. JPEG decoding scales large sprite sets before allocating their
pixel buffers, targeting a 16 MiB limit across all frames while retaining the
original sprite dimensions. `@2x` textures are ignored. WAV effects are decoded
when first played and inactive samples are evicted to keep the audio cache near
8 MiB; currently playing sounds are retained until playback ends. AVIF images
and FLAC music are not decoded by this target; the game assets use PNG/JPEG
images and MP3/WAV audio.

vitaGL's GLES 2 path does not provide the desktop texture-array upload used by
the renderer. Vita sprite frames are therefore packed vertically into regular
2D textures, and shaders are lowered to GLSL ES 1.00 at compile time.

The left analog stick controls thrust and turning. The D-pad also controls
thrust and turning; the face buttons fire primary/secondary weapons, activate
afterburners, and land. The shoulder buttons target the next ship or nearest
hostile, Start opens the menu, and Select opens the map. The touchscreen is
handled as a 960x544 mouse for panel and button interaction.

vitaGL shader compilation requires the console's `libshacccg.suprx` runtime
module. It is not included in the VPK. Vita3K requires the official PS Vita
system firmware to be installed in its emulator data directory so the module is
available to vitaGL. If the Vita3K log reports that
`ur0:/data/libshacccg.suprx` and `ur0:data/external/libshacccg.suprx` are
missing, shader translation is unavailable; a reported successful GL link does
not mean the shaders are usable. The game now stops with an explicit error if
vitaGL returns a linked shader program with no active uniforms or attributes.
