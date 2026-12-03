# SDK patches

`build-py-c-objects.patch` teaches the SDK's `tools/build.py` to compile `src/*.c` as C
(the HS DSP is LADSPA C, not valid C++). Made against SDK commit febd2ca.

Re-apply after a fresh clone or a `git pull` that drops it:

    cd ~/Projects/mpc-sample/mpc-plugin-builder-sdk
    git apply --check ../hs-mpc-plugins/sdk-patches/build-py-c-objects.patch && git apply ../hs-mpc-plugins/sdk-patches/build-py-c-objects.patch

Symptom when it's missing: C++ compile errors on the `.c` files.

`plugin-bypass-hook.patch` adds optional soft bypass to `mpc::Plugin` (`canBypass()` / `setBypass()`;
the SDK answered canDo "bypass" with -1). Probed on a standalone MPC, 19 Nov 2026: with -1 the MPC stops calling
process() when an insert is switched off (and sends no effMainsChanged), so a GR meter freezes; with 1 it
sends effSetBypass and keeps calling process(). The HS wrapper opts in for metered plugins only, passes
audio dry and lets the meter fall to 0. Made against SDK commit febd2ca.

    cd ~/Projects/mpc-sample/mpc-plugin-builder-sdk
    git apply --check ../hs-mpc-plugins/sdk-patches/plugin-bypass-hook.patch && git apply ../hs-mpc-plugins/sdk-patches/plugin-bypass-hook.patch

Symptom when it's missing: `'canBypass' marked 'override' but does not override` in shared/hs_ladspa_plugin.h.

## Reconstruct the SDK used for the R&D baseline

Start with a clean staging copy of SDK commit `febd2ca5bd9eb16c4a412837196e145566bc981b`. Run the commands with absolute paths to that staging copy and to this repository's patch directory.

```sh
for change in build-py-c-objects plugin-bypass-hook restore-missing-parameter \
              consume-state-on-resume host-sim-meter-recall; do
    patch --batch --forward -d "$staged_sdk" -p1 -i "$patch_dir/$change.patch" || exit 1
done
```

The missing-parameter and resume patches preserve legacy chunk defaults and consume the pending reset when state arrives before resume. The meter recall patch checks all restored values before processing, then checks editable controls again after processing. These existing patches were brought over from the suite-upgrade worktree. This sequence reproduced the three modified SDK source files used for the builds byte-for-byte.

The R&D runner applies `host-sim-float-capture.patch` in its own staging copy when passed `--float-capture`. In a manually staged SDK apply it after the five patches above. It adds `--float-out FILE` to the host simulator without changing default PCM16 output.
