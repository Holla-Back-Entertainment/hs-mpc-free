#!/bin/zsh
# Builds scrub_check for armv7 and runs it + host_sim on the MPC One from /tmp/hs-scratch (never touches
# /storage/VST2 Plugins). Usage: zsh HSScratch/test/run_on_device.sh   (after build.py on HSScratch)
set -e
P=$HOME/Projects/mpc-sample; M=$P/tools/mpc-dig; D=/tmp/hs-scratch; S=$P/scratch-port/hs-scratch; mkdir -p $S
mpc() { ssh -o UserKnownHostsFile=$M/known_hosts_3101 -o IdentitiesOnly=yes -i $M/mpc_key -o BatchMode=yes root@192.168.20.37 "$@"; }
mpcp() { scp -o UserKnownHostsFile=$M/known_hosts_3101 -o IdentitiesOnly=yes -i $M/mpc_key -o BatchMode=yes "$@"; }
$P/mpc-plugin-builder-sdk/.sdk-tools/zigenv/bin/python -m ziglang cc -target arm-linux-gnueabihf.2.31 \
    -mcpu=cortex_a17 -O2 -Wall -I $P/mpc-plugin-builder-sdk/framework -o $S/scrub_check ${0:A:h}/scrub_check.c -ldl -lm
cp "$P/hs-mpc-plugins/HSScratch/build/Henry Skillz - VST - HS Scratch/VST/hs-scratch-arm32.so" $S/x.so
cp $P/scratch-port/host_sim-arm $S/host_sim
mpc "mkdir -p $D"
mpcp $S/scrub_check $S/host_sim $S/x.so root@192.168.20.37:$D/
mpc "cd $D && chmod +x scrub_check host_sim && ./scrub_check ./x.so &&
     ./host_sim ./x.so test --seconds 1 > host_sim.log; r=\$?; tail -n 3 host_sim.log; echo \"host_sim exit \$r\"; exit \$r"
