# Henry Skillz free MPC plugins

Eight free effects for the **Akai MPC Sample on firmware 1.4**, built with the official plugin SDK. MIT licensed. Developer-tested on 1.4. On firmware 1.3 the stock app loads them but has no screen or controls for them, so they are not usable there. Not claimed for other MPCs.

| Plugin | What it does |
|---|---|
| HS Saturator | Soft-clip saturation with Tone and Mix |
| HS HF Exciter | Adds high-frequency harmonics |
| HS Pump | Stepped feedback compressor with Opto release, AtMod and output saturation |
| HS Heat | Eight drive circuits into a multimode filter, with EQ, envelope follower and LFO |
| HS Tube Strip | Tube drive, high-pass, opto compressor and 4-band EQ |
| HS Bass Focus | Mono the lows below a crossover, highs untouched |
| HS Scratch | Scrub the audio with the pad or fader, with backwards playback |
| HS Talkbox | Sing in; your pitch picks an in-key synth note and your mouth shapes it |

**Install:** download a release zip, put the plugin folder in the Sample's plugin folder, turn on
Enhancements and External Plugin Support. Or use the [Open MPC](https://open-mpc.github.io) Plugin Manager.

**Build:** each `HS*` folder is an SDK project. Get the SDK from inMusic, apply `sdk-patches/`, then follow its build steps.
Not tested on hardware: see each release's notes for the device it was checked on. Back up before installing.

Licence: [MIT](LICENSE). Third-party: [NOTICE.md](NOTICE.md).
