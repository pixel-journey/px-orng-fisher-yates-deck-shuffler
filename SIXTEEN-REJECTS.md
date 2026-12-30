# Modulus 2 keeps the last uint32. Sixteen rejects stop the shuffle.

The last Fisher-Yates swap draws from `0..1`. Two divides `2^32`, so the all-`ff` word is a real index, not a reject. The first swap draws from `0..51`. Fifty-two does not divide `2^32`, so that same word is rejected.

| Modulus | `4294967295` |
| --- | --- |
| `2` | index `1` |
| `52` | rejected |
| `1` and `53` | refused |

A sub-seed that always rejects is tried `16` times. The seventeenth hash is not requested. The shuffle throws `reject cap`.

This file does not call `orng.wax`.
