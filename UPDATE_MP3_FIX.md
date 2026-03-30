# MP3/WAV Format Support - Update

## What Was Fixed

Added **FFmpeg support** for loading MP3 and other audio formats. The app now:

1. **Tries libsndfile first** (for WAV, FLAC, OGG)
2. **Falls back to FFmpeg** (for MP3, M4A, and problematic WAV files)

This matches how your myWavSynth works!

## Files Updated (3 files)

Download these 3 updated files:
1. **CMakeLists.txt** - Added FFmpeg libraries
2. **AudioEngine.cpp** - Added FFmpeg fallback loading
3. **build.sh** - Added FFmpeg dependency check

## How to Update

```bash
cd ~/Desktop/project/piano_morpher

# Download and replace the 3 files above, then:
rm -rf build
./build.sh
```

## What You Already Have

FFmpeg libraries are **already installed** on your system (from myWavSynth):
- libavformat
- libavcodec
- libswresample
- libavutil

The build script will verify they're present.

## Now Supports

✅ **WAV** (both via libsndfile and FFmpeg)
✅ **MP3** (via FFmpeg)
✅ **FLAC** (via libsndfile)
✅ **OGG** (via libsndfile)
✅ **M4A** (via FFmpeg)
✅ **Other formats** FFmpeg supports

## Test After Rebuilding

1. Load a **WAV file** → Should work via libsndfile
2. Load an **MP3 file** → Should work via FFmpeg
3. Console will show which loader succeeded

You'll see messages like:
```
Loading with libsndfile: /path/to/file.wav
Loaded successfully!
```

Or for MP3:
```
libsndfile failed, trying FFmpeg for: /path/to/file.mp3
FFmpeg load successful!
```

## Why It Failed Before

- libsndfile **doesn't support MP3** natively
- Some WAV files use codecs libsndfile doesn't handle
- FFmpeg handles almost everything

Now you have **both loaders** - best of both worlds! 🎵
