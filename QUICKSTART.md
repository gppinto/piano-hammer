# QUICK START - Piano Hammer Standalone

## What You're Getting

A **completely independent** Piano Hammer application. Test it first, integrate later if you want!

## 3 Steps to Run

### 1. Extract & Navigate
```bash
cd ~/Desktop/project
# Download and extract piano_hammer_standalone
cd piano_hammer_standalone
```

### 2. Build
```bash
chmod +x build.sh
./build.sh
```

### 3. Run
```bash
./build/PianoHammer
```

## Dependencies Already Installed?

If you have myWavSynth working, you already have everything:
- ✓ Qt5
- ✓ libsndfile
- ✓ PortAudio
- ✓ aubio

Just build and run!

## First Test

1. Click "Load Audio File" → Select any WAV/MP3
2. Move "Velocity" slider to 90% (ff)
3. Move "Hardness" slider to 80% (Hard)
4. Click "Apply Piano Hammer Effect"
5. Click "Play" → Hear the transformation!

Then try:
- Velocity 20% (pp) for gentle, mellow sound
- Velocity 50% (mf) for balanced tone

## What You'll See

```
┌────────────────────────────────────┐
│ File                               │
│  [Load Audio File] [filename.wav]  │
├────────────────────────────────────┤
│ Playback                           │
│  [Play] [Loop] [Export WAV]        │
├────────────────────────────────────┤
│ Piano Hammer Dynamics              │
│  Velocity (pp → ff):               │
│  [===========>    ] ff             │
│  Hardness:                         │
│  [=========>      ] Hard           │
│  [Apply Piano Hammer Effect]       │
│  [Reset to Original]               │
├────────────────────────────────────┤
│ ～～～～～ Waveform ～～～～～        │
├────────────────────────────────────┤
│ Frequency: 440.0 Hz | Note: A4     │
├────────────────────────────────────┤
│ ████████ Spectrum ████████         │
└────────────────────────────────────┘
```

## Advantages of Standalone Version

✅ **Independent** - Won't affect myWavSynth
✅ **Fast Testing** - Quick to compile and test
✅ **Simple** - Focused on piano hammer only
✅ **Portable** - Single application, easy to share

## Later Integration

When ready to integrate into myWavSynth:
1. Test thoroughly with standalone version
2. Follow integration guide (separate package)
3. Add to your existing effects chain

## Need Help?

Check **README.md** for:
- Full documentation
- Troubleshooting
- Technical details
- Usage examples

## Key Takeaways

- **This is standalone** - completely separate from myWavSynth
- **Uses Qt5** - not Qt6, works on your system
- **Test now** - integrate later if desired
- **rm -rf safe** - won't affect existing projects

Build it and start morphing! 🎹
