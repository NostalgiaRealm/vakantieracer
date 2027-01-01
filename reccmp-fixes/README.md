# A fix for reccmp (not for main)

On top of `53fe222a` of NL-Retro-Decomps/reccmp, with a test.

Two global objects of the same class give a file two start-up functions with the same code. `reccmp` wanted exactly one, so it paired neither, even if both had an annotation. Now it pairs them in order, if the file has as many annotations as start-up functions with that code.

Measured on main (2e096f6):

- Source unchanged: 4,060 of 4,079 functions, no regressions.
- With eight annotations in `gfx_dome.cpp` and `math3d.cpp`: `0x0042a910`, `0x0042a920`, `0x0042a930`, `0x0042a940`, `0x00485b80`, `0x00485b90`, `0x00485ba0` and `0x00485bb0` match (24 bytes), no regressions. Our build already made these functions.
- reccmp's own tests: 2070 passed, 226 skipped.

Not measured on another project, such as Knight Rider. Written with an AI assistant (Claude Code).
