---
license: other
license_name: polyform-noncommercial-1.0.0-no-claude
license_link: LICENSE
---

# `zerofp-cap` — Zero-Float Dyadic Ball Arithmetic, 15-Prime SWAR Modular Rational Reconstruction, and Certified SMT-LIB2 Proof Corpora

[![License: PolyForm-NC-1.0.0 + No Claude](https://img.shields.io/badge/License-PolyForm--NC--1.0.0--NoClaude-red.svg)](LICENSE)

**Author:** David Tom Foss (`DT-Foss`)  
**Affiliation:** Wirkung Inc. (`wirku.ng`)  
**Contact / Commercial Licensing:** `david@wirku.ng`  
**License:** `PolyForm-Noncommercial-1.0.0` + **No Claude / Anthropic Exclusion** (`LicenseRef-PolyForm-NC-1.0.0-NoClaude`, see [`LICENSE`](LICENSE); EU DSM Directive 2019/790 Art. 4(3) TDM opt-out)  
**Monograph:** [`paper/ZeroFP-CAP.pdf`](paper/ZeroFP-CAP.pdf)  
**Zenodo Preprint DOI (CERN):** [`10.5281/zenodo.25182500`](https://doi.org/10.5281/zenodo.25182500)  
**Zenodo Archive DOI (CERN):** [`10.5281/zenodo.25182506`](https://doi.org/10.5281/zenodo.25182506)

`zerofp-cap` provides a standalone C++17 Zero-FP (`HW_FP === 0`, `BLAS === 0`) verification library, a sanitized `32`-item zero-float JSON certificate corpus (`15` files), and an `18`-file standalone SMT-LIB 2.6 `UNSAT` corpus indexed in [`CATALOG.json`](CATALOG.json) (`merkle_root = 67c7c4a6d52e7703ca567ba4bb1b512bc22c511b99e2793e273c55d8fc20546c`).

---

## 1. Three-Fold Structural Obstruction

1. **IEEE-754 Non-Outward Rounding & Overflow Blindness vs `DyadicBall<8, 384>`**: Fixed-width binary64 rounding modes omit multi-limb overflow trapping and lose rigorous enclosure under mixed sign cancellation or deep contraction steps. `UIntL<8>`, `IntL<8>`, and `DyadicBall<8, 384>` (`136 B`) track explicit `overflow` flags, floor/ceil right-shifts, and outward-rounded multiplication radii (`mid_hex`, `rad_hex`, `frac_bits`, `overflow: false`) while rejecting IEEE-754 float literals at the parser boundary.
2. **Single-Modulus Wrapping vs `OP31` 15-Prime SWAR CRT (`SWAR_CRT15`)**: Computing exact rational linear algebra modulo a single prime or word modulus wraps whenever intermediate numerators or denominators exceed half the modulus. `SWAR_CRT15` packs 15 prime lanes (`{2, 3, ..., 47}`, product `M = 614889782588491410`) into a 64-bit integer with exact Wang rational reconstruction up to bound `554477133`, complemented by arbitrary-precision rational `M == L diag(D) L^T` verification.
3. **Uncertified Heuristic Bounds vs Finite-Cluster Rational SOS & SMT-LIB2 `UNSAT`**: Numerical eigensolvers yield uncertified floating-point estimates. Exact rational `LDL^T` factorizations, Knabe local-to-global bounds, 4-Color 2-Core / multiscale gauge contraction checks across all 13 compact simple Lie groups (`SU(2)..E_8`), and standalone SMT-LIB2 `UNSAT` obligations provide machine-checked proof artifacts while explicitly separating proved lattice/finite-volume results from open continuum conjectures.

---

## 2. Constructive Species & Verified Transformation Morphisms

| Component | Header / Source | Verified Artifacts & Measured Receipts |
|---|---|---|
| **Species S1** (`DyadicBall<8,384>` & `KrawczykCapCertV1`) | [`include/zerofp_cap.hpp`](include/zerofp_cap.hpp), [`src/dyadic_krawczyk.cpp`](src/dyadic_krawczyk.cpp) | `ZfcDyadicBall384 = 136 B`; `q384_mul_neg = 1`, `radii_poly = 1`, `krawczyk_1d = 1`, `float_reject = 3/3`; 3 `krawczyk_cap_cert_v1` JSON certs. |
| **Species S2** (`SWAR_CRT15` & `RationalSosCertV1`) | [`include/zerofp_cap.hpp`](include/zerofp_cap.hpp), [`src/swar_crt15_sos.cpp`](src/swar_crt15_sos.cpp) | `crt_cases = 32768`, `lane_comparisons = 1474560`, `rational_factors = 84`, `tensor_coords = 64`, `exact_diff = 0`; `SOS blocks = 3, dim = 5`, `knabe_1d = 1/4`, `knabe_2d = 1/4`; `Q19–Q22` exported certs. |
| **Species S3** (`LatticeGaugeCert` & SMT-LIB2 `UNSAT`) | [`include/zerofp_cap.hpp`](include/zerofp_cap.hpp), [`src/lattice_gauge_smt.cpp`](src/lattice_gauge_smt.cpp), [`smt2/`](smt2/) | `13/13` Lie groups (`SU(2)..E_8`) `ir_verified = 13/13`, `vortex_verified = 10/10`, `uv_axial_verified = 13/13`, `uv_smeared_verified = 13/13`, `q_A = 1/160` (`kappa_Lip < 1/2`), `continuum_millennium_open = 1`; `18/18` `.smt2` `unsat` via Z3 `4.15.4`. |
| **Morphisms** ($\Phi_{1\leftrightarrow 2}$, $\Phi_{2\to 3}$, $\Phi_{1\to 3}$) | [`src/morphisms.cpp`](src/morphisms.cpp) | $\Phi_{1\leftrightarrow 2}$ (`16` CRT15/rational items, `max_rad_ulps = 1`, `mismatches = 0`); $\Phi_{2\to 3}$ (`831 B` self-contained `QF_NRA` `.smt2`); $\Phi_{1\to 3}$ (`1028 B` zero-float JSON + SHA-256 `f7fc09912f80c7b0...`). |

---

## 3. Quickstart: Zero-FP Build, Certificate Audit & Z3 Replay

Compiles cleanly with `g++` under general-register integer flags (`-std=c++17 -O3 -fno-exceptions -fno-rtti -mno-sse -mno-avx -Wall -Wextra -Werror`, suppressing x87/SSE/AVX) in [`Makefile`](Makefile):

```sh
make clean && make test && make verify
python3 scripts/verify_zero_float_certs.py
```

Verified receipts (`x86_64` Linux):

```text
[PASS S1] DyadicBall<8,384>(136 B) | q384_mul_neg=1 radii_poly=1 krawczyk_1d=1 float_reject=3/3
[PASS S2] OP31_CRT15 cases=32768 lane_cmp=1474560 factors=84 coords=64 diff=0 | SOS blocks=3 dim=5 knabe_1d=1/4 knabe_2d=1/4
[PASS S3] YM23-27 groups=13 ir=13/13 vortex=10/10 uv_ax=13/13 uv_sm=13/13 | q_A=1/160_kappa_lt_half=1 continuum_open=1
[PASS MORPH] phi_1<->2 items=16 max_rad_ulps=1 mismatches=0 | phi_2->3 smt2_bytes=831 | phi_1->3 json_bytes=1028 sha256=f7fc09912f80c7b0...
=== ALL ZEROFP-CAP TESTS PASSED ===
[ZERO-FP GATE] libzerofp_cap.so: HW_FP=0 BLAS=0
[ZERO-FP GATE] tests/verify_zerofp_cap: HW_FP=0 BLAS=0
```

External certificate + Z3 `4.15.4` replay (`15` cert files, `32` verified items, `18/18` `unsat`):

```text
{
  "cert_files": 15,
  "cert_items_verified": 32,
  "smt2_files": 18,
  "smt2_z3_unsat": 18,
  "z3_replayed": true,
  "all_passed": true
}
MERKLE_ROOT=67c7c4a6d52e7703ca567ba4bb1b512bc22c511b99e2793e273c55d8fc20546c
```

---

## 4. Citation & License

```bibtex
@misc{foss2026zerofpcap,
  author       = {Foss, David Tom},
  title        = {ZeroFP-CAP: Zero-Float Dyadic Ball Arithmetic, 15-Prime SWAR Modular Rational Reconstruction, and Certified SMT-LIB2 Proof Corpora},
  year         = {2026},
  organization = {Wirkung Inc.},
  url          = {https://github.com/wirkung-research/zerofp-cap}
}
```

Licensed under **`PolyForm-Noncommercial-1.0.0`** + **No Claude / Anthropic Exclusion** (`LicenseRef-PolyForm-NC-1.0.0-NoClaude`, adapted from [`MITNC-1.0`](https://github.com/the-shop/mitnc); all rights reserved against Anthropic, PBC and its Affiliates, including EU DSM Directive 2019/790 Art. 4(3) TDM opt-out) — see [`LICENSE`](LICENSE). Commercial licensing and enterprise inquiries: **Wirkung Inc.** (`david@wirku.ng`).
