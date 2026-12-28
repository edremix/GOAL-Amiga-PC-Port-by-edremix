# Shared runtime, host devices and IPF import

This directory contains the project-owned host-side CPU state, bounded memory/device adapter, OCS video and Paula audio models, SHA-256 helper, and IPF import wrapper. `full.cpp` is intentionally absent: it is generated locally from the owner's game copy and contains translated game instructions.

`ipf_import.hpp` uses the official CAPSImg API through dynamic loading. It checks both original SPS 1817 images and validates every generated output before installing it. `import_expected.hpp` contains hashes only, not game data. Windows expects the local `capsimg.dll`; Android loads its locally built ARM64 library.

The host video/audio models are documented behavior subsets, not cycle-accurate Amiga hardware emulation. The runtime stops at unsupported instructions or I/O; it has no interpreter fallback.
