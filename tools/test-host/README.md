# Test host (Windows)

Opens a VST3, plays one note, shows its window next to a red drop target, then quits after 25 seconds.
It writes what happened to `C:\t\host.txt`, so create `C:\t` first.

    cmake -S . -B build -DJUCE_DIR_LOCAL=path/to/JUCE
    cmake --build build --config Release
    MiniHost.exe "C:\path\to\ChordShaper.vst3"
