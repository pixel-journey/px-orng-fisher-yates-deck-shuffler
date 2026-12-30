# Fisher–Yates deck shuffler (reject-capped)

Educational 52-card shuffle from chained sha256 sub-seeds with MAX_REJECTS. Pure TypeScript.

Modulus `2` keeps the last uint32 as index `1`. Modulus `52` rejects it. Sixteen rejects stop the shuffle before a seventeenth hash. [SIXTEEN-REJECTS.md](SIXTEEN-REJECTS.md).

| Doc | Role |
| --- | --- |
| [EDUCATION.md](EDUCATION.md) | Beginner → masterclass |
| [WORKED-EXAMPLES.md](WORKED-EXAMPLES.md) | SEED / zero-stream |
| [TIPS.md](TIPS.md) | CPU-safe design |
| [SECURITY.md](SECURITY.md) | Gaps |
| [SOURCES.md](SOURCES.md) | Links |

```bash
npm test
```

MIT — Pixel Journey


## C++ Smart Contract (`contracts/src/px_fisher_yates.cpp`)

This repository now includes a compiling Antelope / WAX C++17 contract (`px_fisher_yates`) built deterministically in CI via `waxteam/cdt:v5.0.3wax02-v4.1.0`.

- **Status**: Educational example — not deployed on WAX mainnet and not audited.
- **Root seed from `orng.wax` VRF**: The root seed MUST come from `orng.wax` VRF (`requestrand` -> `receiverand` / `orng.wax::randnotify`). Chained `eosio::sha256(prev_seed || counter)` only expands that VRF seed into enough 32-bit sub-seeds to drive all 51 swap steps of a 52-card Fisher-Yates shuffle.
- **Modulo bias & rejection sampling**: At swap step `i` (`bound = i + 1`), taking `uint32 % bound` directly introduces modulo bias whenever `bound` is not a power of 2. Rejecting values below `(2^32 - bound) % bound` guarantees an exact uniform swap index, while `MAX_REJECTS = 32` bounds worst-case CPU.

### Read More

- [WAX RNG (`orng.wax`) Tutorial](https://docs.wax.io/build/tutorials/create-wax-rng-smart-contract/rng_sample)
- [Antelope Crypto Intrinsics (`eosio::sha256`)](https://docs.antelope.io/)
