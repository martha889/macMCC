# macMCC: Halo: The Master Chief Collection on Apple silicon Macs

> **Only the first missions of Halo 3, Halo 3: ODST and Halo: Reach have been tried so far.** Work on the rest is ongoing, and pull requests are welcome.

Scripts that turn **your own Steam copy** of Halo: The Master Chief Collection (Windows) into a native Mac app. The game's
x64 code is translated to ARM64 ahead of time, and its Direct3D 11 graphics run on Metal. There is no Wine, no virtual
machine, and no x86 emulator while you play.

The translation is done by [DAISY](https://github.com/nullmoth/daisy) by NullMoth Systems. This repository adds what MCC
needed on top of it ([`patches/daisy.patch`](patches/daisy.patch)), the build scripts, and tests.

**There are no game files here**, and no converted app. You need to own the game on Steam. Please don't share the app you
build: it contains the game.

## State

Early, and being worked on. It has been played on one Mac (M5 Max, macOS 26), through the menus and into the first missions of Halo 3, Halo 3: ODST and Halo: Reach. What is known to be wrong is in the [issues](https://github.com/martha889/macMCC/issues).

| | |
|---|---|
| Halo 3 campaign | Starts and plays; only the beginning has been tried |
| Halo 3: ODST campaign | Starts and plays, at about 60 fps on that Mac; only the beginning has been tried |
| Halo: Reach campaign | Playable, mostly at 50 to 60 fps on that Mac, with some stutters; only the beginning has been tried |
| Halo 4 campaign | Not playable yet: one run showed the opening cutscene and about 10 seconds of the first mission, others crashed or stayed black; a fix for the cause found is in, but not tried in the game yet |
| Halo 2, Halo 2 Anniversary multiplayer, Halo 1 | Translated, and their engines load; no mission tried yet |
| Keyboard and mouse | Work |
| Xbox sign-in | Works, in a window showing Microsoft's own page |
| Controllers | Tried with a PS4 controller in Halo 3: ODST; others not tried |
| Matchmaking | No. The anti-cheat can't run here, so the game is started with its own `-no-eac` switch |
| Controller rumble, reverb | Missing |

## You need

- A Mac with Apple silicon, macOS 14 or newer
- Halo: The Master Chief Collection on Steam, Steam for Mac running and signed in, and the Steam phone app (to sign in to the download by QR code)
- About 150 GB of free disk space: the game's shared files and Halo 3 are 31 GB, and the build's working files are large. All the games together are about 156 GB more
- Apple's command line tools (`xcode-select --install`), and `brew install python cabextract`

## Build and play

```sh
./setup.sh          # DAISY, DepotDownloader, Python packages, Microsoft's Visual C++ runtime
./fetch-halo3.sh    # downloads the game from your Steam account
./build-mcc.sh      # translates it; the first time took about 25 minutes on an M5 Max
./finish-app.sh     # adds the shader tools and signs the app
./prepare-shaders.sh    # optional: compiles the games' shaders now, so that they don't stop the picture while you play
./play.sh
```

For the other games, run `./fetch-games.sh odst` (or `reach`, `halo4`, `halo2`, `h2a`, `halo1`, `all`), then build, finish and prepare
the shaders again. Translating all of them the first time took 20 to 40 minutes on an M5 Max.

If the Keychain asks for the Xbox sign-in again after every build, sign the app with a certificate of your own: see `finish-app.sh`.

## Your accounts

- **Steam:** the download signs in by QR code. No password is typed and no login is saved.
- **Xbox:** you sign in on Microsoft's page. The sign-in is kept in your Mac's Keychain; `./forget-signin.sh` removes it.
- `build/play.log` leaves out passwords, sign-in keys and web queries. Still read it before you post it anywhere.
- Running the game this way is not supported by Microsoft or Valve. Use it at your own risk.

## Contributing

Pull requests are welcome, and so are issues. Most useful now: the open issues, later missions of Halo 3, ODST and Reach, the other Halo games, controllers, and
other Macs. In an issue, say which Mac and macOS you have, what you did, and the last lines of `build/play.log` (read them
first). Never attach game files or a converted app.


DAISY's source, with the patch applied, is in `third_party/daisy`.

| | |
|---|---|
| `tests/run.sh` | Builds a Windows test program, converts it, and runs its checks (needs the game's `d3dcompiler_47.dll`, and one `build-mcc.sh` first) |
| `tests/present.sh`, `tests/bench.sh` | The display step alone; the processor time of 1700 draws |
| `tests/quit.sh` | Starts the game, closes it, and times the quit |
| `try.sh 40` | Runs the game for 40 seconds and saves pictures in `build/shots` |
| `capture.sh` | Records one frame of the running game, draw by draw |
| `tools/` | Small programs for reading the game's code, shaders and frame recordings |

After changing `third_party/daisy`, run `./make-patch.sh` to update the patch. A change to `pe2mac/*.py` makes the next build
translate everything again.

## Licence

[PolyForm Noncommercial 1.0.0](LICENSE), the licence of DAISY, which this work builds on: you may use, change and share it for any
noncommercial purpose.

Halo and Halo: The Master Chief Collection are trademarks of Microsoft. This project is not connected with or endorsed by
Microsoft, Halo Studios, Valve or NullMoth Systems.
