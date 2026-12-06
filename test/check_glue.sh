#!/bin/sh
# Compile the glue code of control_channel and flow_control against stub ESP-IDF headers (no firmware build yet:
# main/ comes with rmx-mower-gateway#138). Run from the repo root.
set -e
A=components/core/autopilot_link
M=components/features/modem_bridge/impl/flow_control
for f in $A/impl/control_channel/src/control_channel.c $M/src/flow_control.c; do
  gcc -std=c99 -Wall -Wextra -Werror -fsyntax-only -Itest/stubs \
    -I$A/autopilot_link_api/include -I$A/impl/framing/include -I$A/impl/control_channel/src \
    -I$M/include -I$M/src "$f"
  echo "ok $f"
done
