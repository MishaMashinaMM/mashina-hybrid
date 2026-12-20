# Building MASHINA DRUM SAMPLER
The authoritative build is [.github/workflows/sampler.yml](.github/workflows/sampler.yml), which runs the firmware, native storage/DSP and WASM tests before packaging and deploying the matching website.

## Prerequisites
- Linux x86-64 (or the existing Docker toolchain integration on macOS), Python 3, Node.js, a C compiler.
- `python3 -m pip install Pillow==12.3.0 numpy==2.3.5 fonttools==4.61.1 Markdown==3.9`
- JieLi AC79 toolchain: `sh tools/get_toolchain.sh "$HOME/.jieli"`.
- Fetch the pinned BLE support with `sh tools/fetch_ble_experiment.sh`.
- AC79 SDK files at the exact revision pinned in the workflow (`uboot.boot`, `cfg_tool.bin`, `cfg/eq_cfg_hw.bin`); `JIELI_TOOLCHAIN` and `AC79_SDK` can override defaults. These SDK files are not included in the repository.
- Emscripten for the web emulator.

## Firmware
Use the sampler-specific target; generic inherited build targets are not the shipped sampler firmware.
```sh
python3 tools/build.py --drum-sampler-device-test
```
Produces `build/mashina-drum-sampler-0.1.fwsc` (FM-1_920). This package always performs a destructive installation. Do not substitute an older loader or generic target.

## Emulator
```sh
python3 -c "import sys;sys.path.insert(0,'tools');import build;build.generate()"
MASHINA_EMU_REFS=1 MASHINA_EMU_LIB96=1 MASHINA_EMU_BLE=1 \
 FELUCCA_UNIFIED_DRUMS=1 UD_CLASSIC=1 EMU_VERSION=v0.1 \
 EMU_PREVIEW=1 EMU_STORE_SUFFIX=-mashina-drum-sampler-v1 sh web/emu/build.sh
cp web/emu/drums-library-protocol.mjs web/drums-library-protocol.mjs
node tests/drum_sampler_starter_test.mjs
node tests/drum_sampler_wasm_test.mjs
python3 -m http.server 8000 -d build/emu
```
Use localhost for browser audio and Web MIDI. The emulator uses simulated flash and BLE; it does not establish real Bluetooth connections.

## Web distribution
The main workflow builds the Library with the same WASM and starter bank as the emulator, packages the validated firmware, creates six localized manuals, then verifies the public navigation and manifest. Download the resulting standalone installer ZIP or use the GitHub Pages site. Never publish an installer with mismatched firmware, WASM, manifests or sample formats.
