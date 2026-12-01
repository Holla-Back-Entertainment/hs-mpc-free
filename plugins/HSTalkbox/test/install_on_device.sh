#!/bin/zsh
# Puts HS Talkbox on the MPC One: host_sim it from /tmp first, then install into /storage/VST2 Plugins and
# md5-check. Run after `python3 tools/build.py ../hs-mpc-plugins/HSTalkbox` from the SDK folder.
# Usage: zsh HSTalkbox/test/install_on_device.sh   (then reboot the MPC: skins load at startup)
set -e
P=$HOME/Projects/mpc-sample; M=$P/tools/mpc-dig; IP=192.168.20.37
N="Henry Skillz - VST - HS Talkbox"; F="$P/hs-mpc-plugins/HSTalkbox/build/$N"; V="/storage/VST2 Plugins"
o=(-o UserKnownHostsFile=$M/known_hosts_3101 -o IdentitiesOnly=yes -i $M/mpc_key -o BatchMode=yes -o ConnectTimeout=8)
mpc() { ssh $o root@$IP "$@"; }

mpc "rm -rf /tmp/hs-talkbox/pkg; mkdir -p /tmp/hs-talkbox"
scp $o "$F/VST/hs-talkbox-arm32.so" $P/scratch-port/host_sim-arm root@$IP:/tmp/hs-talkbox/
mpc "cd /tmp/hs-talkbox && chmod +x host_sim-arm && ./host_sim-arm ./hs-talkbox-arm32.so test --seconds 2 > sim.log; tail -n 4 sim.log; grep -q \"Result: PASS\" sim.log"

# keep any older copy, then install the whole folder (name must keep ' - VST - ' or skins aren't found)
mpc "[ -d \"$V/$N\" ] && mkdir -p /storage/hs-hold && rm -rf \"/storage/hs-hold/$N\" && mv \"$V/$N\" /storage/hs-hold/ || true; mkdir -p \"$V\""
scp -r $o "$F" root@$IP:/tmp/hs-talkbox/pkg   # sftp-mode scp: no spaces in the remote path
mpc "mv /tmp/hs-talkbox/pkg \"$V/$N\""
want=$(md5 -q "$F/VST/hs-talkbox-arm32.so")
got=$(mpc "md5sum \"$V/$N/VST/hs-talkbox-arm32.so\"" | cut -d' ' -f1)
[[ $want == $got ]] && echo "installed, md5 ok ($got). Reboot the MPC." || { echo "md5 MISMATCH: $want vs $got"; exit 1; }
