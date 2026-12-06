A native 64-bit port of Oblivion for Windows, Linux, macOS and Switch, on Vulkan.

- Big mod lists no longer run out of memory.
- Fewer open-world stutters.
- No frame cap, stable physics at any frame rate.
- Video settings apply live, with resolution scale, adaptive resolution and UI scale.
- HDR and anti-aliasing together.
- Controller support in every menu, with an on-screen keyboard and Xbox, PlayStation, Switch or Steam Deck button prompts.
- OBSE script mods work without OBSE. OBSE plugins (.dll) won't load because they patch the original 32-bit exe. I'll look to port over the most popular plugins' features.
- 45 to 60 fps handheld on Switch.

Needs the original 2006 Oblivion (Game of the Year Deluxe, Steam or GOG), not Oblivion Remastered, and Vulkan 1.2.

### Windows

Extract into your Oblivion folder and run Oblivion64.exe.

### macOS (Apple silicon)

Needs macOS 13.3 or newer. Extract into a folder holding the game's Data, run this once in Terminal, then double-click Oblivion64.

```
xattr -dr com.apple.quarantine /path/to/that/folder
```

### Linux

Extract into your Oblivion folder and run ./Oblivion64. Needs glibc 2.35 or newer: Ubuntu 22.04, Debian 12, Fedora 36 or later.

### Switch (Atmosphere)

Extract to the SD card root and copy your Data folder to /switch/oblivion/Data. Launch from the Homebrew Menu, opened by holding R while starting a game.
