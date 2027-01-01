# Four fixes for reccmp

They are on top of e1dfa19, the version in `requirements.txt`. Apply them in this order with `git am`. Each has tests, and the test suite passes after every commit.

They only concern functions whose code is equal already. An AI assistant (Claude Code) wrote them.

| Measured on `spel.dat` | Before | After |
| --- | --- | --- |
| main (75e334d), source unchanged | 3,765 functions, 653,620 bytes | 3,778 functions, 657,198 bytes (91.00%) |
| our next work, with #203, #204 and the source that goes with the fixes | 3,815 of 4,078, 660,691 bytes | 3,854 functions, 674,897 bytes (93.45%) |

Both times `tools/regressions.py` says `no regressions`, `tools/check.sh` has no `LOST` and the lint is ok.

1. **The destructor of an initializer with an inlined constructor.** The `push` is not directly before `call _atexit` then. The fix follows the code to the call. The call must go to the `_atexit` that is known already, and two different destructors in one initializer give no match.
2. **The end of a loop over an array.** `cmp reg, <end>` may point at the variable behind the array. The fix names it after the array with the last element, `<end> - <step>`. It needs a register that starts at a constant and has one `add` in the loop, and no jump in between. A count that is one too high or too low does not match.
3. **Static local variables, their guards and their `atexit` functions.** They are matched through the function that uses them. All instructions must be the same apart from the addresses, each address has one partner, no other function of the original uses it, and the name of the guard holds the name of this function. Another static, or two that change places, does not match. Functions with a jump table are skipped.
4. **Initializers with three guards.** They are 92 bytes long and `read_code_shape` stopped at 64. The functions count with the names of two guards in `library.h`. Which of 0x59bdb5 and 0x59bdb6 is that of `num_put` and which that of `numpunct` follows from the order in our own build.

Left out: pairing the start-up functions at the end of a file by the code around them. On balance it gives 15 functions and 227 bytes more, but 8 functions that count now would no longer do so.
