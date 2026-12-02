# Henry Skillz free MPC plugins

Eight free effects for the **Akai MPC Sample on firmware 1.3 and 1.4**, built with the official plugin SDK. MIT licensed. What a plugin shows on screen depends on what the unit is running (stock, SampQOL or another host). Not claimed for other MPCs.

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
No hardware test is recorded yet (`tested.json` is empty). Back up before installing.

**What they follow.** Independent DSP, not affiliated with any maker. HS Heat follows the Elektron Analog Heat, HS Squash follows the Empirical Labs PUMP and HS Tube Strip follows the control ranges of the Avalon VT-737sp. Those names belong to their owners.

Licence: [MIT](LICENSE). Third-party: [NOTICE.md](NOTICE.md).
