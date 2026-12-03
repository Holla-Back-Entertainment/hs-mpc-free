# Henry Skillz free MPC plugins

Eight free effects for the **Akai MPC Sample on firmware 1.4**, built with the official plugin SDK. MIT licensed. Plugins are a firmware 1.4 feature: stock 1.3 cannot load them, and on 1.3 they would need a host that adds plugin support. What a plugin shows on screen depends on what the unit is running. Not claimed for other MPCs.

| Plugin | What it does |
|---|---|
| HS Saturator | Soft-clip saturation with Tone and Mix |
| HS HF Exciter | Adds high-frequency harmonics |
| HS Squash | Stepped feedback compressor with Opto release, AtMod and output saturation |
| HS Heat | Eight drive circuits into a multimode filter, with EQ, envelope follower and LFO |
| HS Tube Strip | Tube drive, high-pass, opto compressor and 4-band EQ |
| HS Bass Focus | Mono the lows below a crossover, highs untouched |
| HS Scratch | Scrub the audio with the Scrub knob, with backwards playback |
| HS Talkbox | Sing in; your pitch picks an in-key synth note and your mouth shapes it |

**Install:** download a release zip, put the plugin folder in the Sample's plugin folder, turn on
Enhancements and External Plugin Support. Or use the [Open MPC](https://open-mpc.github.io) Plugin Manager.

**Build:** each `HS*` folder is an SDK project. Get the SDK from inMusic, apply `sdk-patches/`, then follow its build steps.
No in-app hardware test is recorded yet (`tested.json` is empty). On 3 Dec 2026 all eight aarch64 builds passed the SDK's host simulator on a Sample running firmware 1.3.0.12 (20 checks each, 0 warnings, 0 failures; see `docs/device-check-2026-12-03.txt`). That runs the plugin's own code on the unit, not inside the MPC app. Back up before installing.

**What they follow.** Independent DSP, not affiliated with any maker. HS Heat follows the Elektron Analog Heat, HS Squash follows the Empirical Labs PUMP and HS Tube Strip follows the control ranges of the Avalon VT-737sp. Those names belong to their owners.

Licence: [MIT](LICENSE). Third-party: [NOTICE.md](NOTICE.md).
