# Henry Skillz free MPC plugins

Sixteen free effects for the **Akai MPC Sample on firmware 1.4**, built with the official plugin SDK. The first eight below are MIT licensed with source here; the other eight are free binary releases (free to use, including for commercial music; source not published). Plugins are a firmware 1.4 feature: stock 1.3 cannot load them, and on 1.3 they would need a host that adds plugin support. What a plugin shows on screen depends on what the unit is running. Not claimed for other MPCs.

**MPC Sample firmware 1.3:** For effects that run from the SD card under SampQOL, see the [card-host effects repository](https://github.com/Holla-Back-Entertainment/henryskillz-mpc-sample-mod-kit) or open the [web installer](https://holla-back-entertainment.github.io/henryskillz-mpc-sample-mod-kit/install/).

| Plugin | What it does |
|---|---|
| HS Saturator | Soft-clip saturation with Tone and Mix |
| HS HF Exciter | Adds high-frequency harmonics |
| HS Pump | Stepped feedback compressor with Opto release, AtMod and output saturation |
| HS Heat | Eight drive circuits into a multimode filter, with EQ, envelope follower and LFO |
| HS Tube Strip | Tube drive, high-pass, opto compressor and 4-band EQ |
| HS Bass Focus | Mono the lows below a crossover, highs untouched |
| HS Scratch | Scrub the audio with the Scrub knob, with backwards playback |
| HS Talkbox | Sing in; your pitch picks an in-key synth note and your mouth shapes it |
| HS 25 Mod | Phaser, tremolo, flying pan, bit grunger, chorus and flanger in one insert (binary) |
| HS 30 Delay | Three delays of up to 1486 ms, each with feedback, volume and pan (binary) |
| HS 40 Effect | 52 effect types: chorus, flanger, phaser, delay, reverb, dynamics, EQ, pitch, wah, rotary (binary) |
| HS Bus Compressor | Bus compressor with a sidechain high-pass (binary) |
| HS Channel Strip | Console-style channel: filters, 4-band EQ, compressor, gate (binary) |
| HS Crush | Character compressor: eight curves, Opto mode, detector filters, harmonic distortion (binary) |
| HS Drive Sat | Saturation with drive and shape controls (binary) |
| HS Para EQ | Parametric EQ (binary) |

**Install with SampQOL OS (firmware 1.4.0.8):** download
[`HS-Effects-1.0.0-SampQOL.zip`](https://github.com/Holla-Back-Entertainment/hs-mpc-free/releases/tag/hs-effects-sampqol-v1.0.0):
all sixteen effects in the layout the SampQOL manual asks for. Get [SampQOL OS 0.5.2 or newer](https://github.com/snarebes/SampQOL-OS/releases)
from Snare Bes (not included here). Then:

1. One time only, on the MPC: SHIFT + PAD 8 (MIDI Config). Set Dev Enhancements (Beta) to On, then Custom Plug-In Support to On. Push B3 (OK) at each message.
2. On the SD card, make a folder `VST2 Plugins` at the top level.
3. Copy the folders from the zip's `VST2 Plugins` folder into it. Do not rename them. Each `plugin.json` sits one folder below `VST2 Plugins`.
4. The effects show at the end of SHIFT + KNOB FX, and under PAD FX, insert slot, group Plugins.

SampQOL lists the HS Effects as supported. In the MPC Sample emulator on firmware 1.4.0.8 with SampQOL 0.5.2, four effects loaded as inserts, drew their controls and changed the sound (`docs/in-app-test-2026-12-12.txt`). No physical Sample has been tested yet.

**Install one effect, or without SampQOL:** download that effect's release zip, put its `portable/Henry Skillz - VST - <name>` folder in the Sample's
plugin folder, turn on Enhancements and External Plugin Support. Or use the [Open MPC](https://open-mpc.github.io) Plugin Manager.

**Build:** each `HS*` folder is an SDK project. Get the SDK from inMusic, apply `sdk-patches/`, then follow its build steps.
No in-app hardware test is recorded yet. The emulator in-app test with SampQOL 0.5.2 is recorded in `docs/in-app-test-2026-12-12.txt`; it says nothing about a real unit. On 3 Dec 2026 all eight aarch64 builds passed the SDK's host simulator on a Sample running firmware 1.3.0.12 (20 checks each, 0 warnings, 0 failures; see `docs/device-check-2026-12-03.txt`). That runs the plugin's own code on the unit, not inside the MPC app. The 1.4 trial card also loads each effect in the same simulator host, not in the MPC app (`research/dsb-1.4.0.7-trial/lab/vst-results/`). Back up before installing.

**What they follow.** Independent DSP, not affiliated with any maker. HS Heat follows the Elektron Analog Heat, HS Pump follows the Empirical Labs PUMP and HS Tube Strip follows the control ranges of the Avalon VT-737sp. Those names belong to their owners.

Licence: [MIT](LICENSE). Third-party: [NOTICE.md](NOTICE.md).
