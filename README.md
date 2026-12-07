<div align="center">
    <h1>
    <img src="lm-daw.svg" alt="LM-daw Logo" width="64" height="64"><br>LM-daw
    </h1>
    <p>Cross-platform music production software — an expanded version of LMMS</p>
    <p><sub>An unofficial fork of <a href="https://github.com/LMMS/lmms">LMMS</a>, not affiliated with the LMMS project.</sub></p>
    <p>
        <a href="https://github.com/klingeris/LM-daw/releases">Releases</a>
        ⦁︎
        <a href="https://github.com/klingeris/LM-daw/wiki">Wiki</a>
        ⦁︎
        <a href="https://github.com/klingeris/LM-daw/issues">Issues</a>
        ⦁︎
        <a href="#about-lmms-upstream">About LMMS</a>
    </p>
    <p>
        <a href="https://github.com/klingeris/LM-daw/actions/workflows/build.yml"><img src="https://github.com/klingeris/LM-daw/actions/workflows/build.yml/badge.svg" alt="Build status"></a>
        <a href="https://github.com/klingeris/LM-daw/releases"><img src="https://img.shields.io/github/release/klingeris/LM-daw.svg?maxAge=3600" alt="Latest release"></a>
        <a href="https://github.com/klingeris/LM-daw/releases"><img src="https://img.shields.io/github/downloads/klingeris/LM-daw/total.svg?maxAge=3600" alt="Overall downloads on GitHub"></a>
    </p>
</div>

What is LM-daw?
--------------
**LM-daw** is an open-source, cross-platform DAW (digital audio workstation) forked from [LMMS](https://lmms.io/). It changes how things work, adding things that could be frustrating to deal with and more features to be a good daw.

LM-daw includes everything LMMS offers (see [About LMMS](#about-lmms-upstream) at the bottom of this page) plus the additions below.

What's New in LM-daw (Fork Additions)
-------------------------------------
LM-daw tries to improve the usability of LMMS. This is the list of things that were changed in LM-daw:

- **Better automation tools:** allows editing automations in the Song Editor, and everything that can be automated has a button that automatically creates a new automation track with that control already connected.
- **New shortcuts (Piano Roll & Song Editor):**
  - `Ctrl+B` copies and pastes into the next free spot. The placement method (right after the selection, or the earliest empty space) can be changed in the settings.
  - Holding right click in an empty space deletes things as you drag over them, just like the Piano Roll.
- **Note coloring:** selected notes can be given a custom color from the Piano Roll toolbar (`Ctrl+Shift+C`).
- **Key & scale menus:** pick a key and a scale separately, with Major and Minor listed first.
- **Discord Rich Presence:** works out of the box with LM-daw's built-in application ID; enable and customize it in the settings. Text supports placeholders such as `{{project}}`, `{{timeElapsed}}`, `{{playTime}}`, `{{bpm}}`, `{{tracks}}`, `{{status}}` and `{{version}}`.
- **New look:** new icon and splash screen, and the whole theme is recolored from green to red.

### Planned
- **Custom UI layouts:** custom layouts so you can find specific things more easily.
- **Custom color schemes:** choose between multiple color themes (the red theme is just the first one).
- **Reworked UI**

Building
---------
See [Compiling LMMS](https://github.com/LMMS/lmms/wiki/Compiling) for the base build instructions (update repository paths and build options for LM-daw as needed).

For convenience, `./build-lm-daw.sh` configures, builds and installs into `install/`. It uses ccache and stores the cache in `.cache/ccache` inside the repository (i.e. on the project drive) instead of the home directory; override it with `CCACHE_DIR=/some/path`. The number of parallel compile jobs defaults to `nproc` and can be changed with `JOBS=2 ./build-lm-daw.sh`.

Contributing & License
----------------------
If you want to help shape LM-daw—through coding, UI/UX or artwork, testing, demo tracks, or improving documentation—contributions are welcome. Before starting on a large feature, please [open an issue](https://github.com/klingeris/LM-daw/issues/new) to discuss the idea and proposed implementation so efforts stay coordinated.

LM-daw is licensed under the same GNU General Public License as LMMS. The original LMMS copyright notices, authors, contributors, and license terms are preserved throughout the source tree and in the in-app About dialog.

<br>

About LMMS (upstream)
=====================
LM-daw is built on [LMMS](https://lmms.io/), a free, open-source, cross-platform DAW. Everything in this section describes the original LMMS project, not the changes made in LM-daw.

### LMMS links
- [LMMS website](https://lmms.io/)
- [LMMS source code (GitHub)](https://github.com/LMMS/lmms)
- [LMMS manual](https://lmms.io/documentation)
- [LMMS sharing platform](https://lmms.io/lsp/)
- [LMMS internal (code) documentation](https://lmms.github.io/lmms)
- [Compiling LMMS](https://github.com/LMMS/lmms/wiki/Compiling)

### LMMS features
- Song-Editor for arranging melodies, samples, patterns, and automation
- Pattern-Editor for creating beats and patterns
- Piano-Roll for editing patterns and melodies
- Mixer with unlimited mixer channels and arbitrary numbers of effects
- Full user-defined track-based automation and computer-controlled automation sources
- Compatible with SoundFont2, VST2 (instruments and effects), LADSPA, LV2, GUS Patches, and full MIDI support
- MIDI file importing and exporting
- Built-in synthesizer, instrument, and effect plugins out of the box

### Credits
LM-daw builds upon the work of the [LMMS](https://github.com/LMMS/lmms) project and its contributors. Huge credit goes to the LMMS developers, translators, artists, testers, and community members whose work makes this project possible. Please support the upstream project at [lmms.io](https://lmms.io/) and consider contributing improvements back to [LMMS](https://github.com/LMMS/lmms).
