# Switch Memory Probe

A small, read-only Nintendo Switch homebrew diagnostic for comparing HBMenu R-button takeover with an NRO forwarder launch.

## What it records

- libnx applet type, operation mode, and performance mode
- `svcGetInfo` total/used physical memory and system resource-size values
- process resource-limit handle's current and maximum memory-resource values
- process arguments (`argc` / `argv`)
- a second on-demand snapshot when A is pressed

It does not change resource limits, allocate large test buffers, or modify MiSide files.

## Output

`sdmc:/switch/memory_probe/memory_probe.log`

## Build

Requires devkitPro with the Switch development packages (`switch-dev`). Run `make` in this directory. The GitHub Actions workflow also builds the NRO and publishes it as an artifact.

## Test procedure

1. Put `memory_probe.nro` in a normal SD-card homebrew location.
2. Launch it through HBMenu while holding R on a game. Exit with `+`.
3. Save a copy of the log before the next test.
4. Launch the same NRO through the forwarder and retrieve the new log.
5. Compare `applet_type`, `is_application`, memory totals, system resource-size values, and `memory_resource_limit`.

A single number such as free physical memory is not by itself proof of application-vs-applet mode. Compare the launch-context and resource-limit values together.
