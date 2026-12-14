/* Copyright (c) 2026 David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 *
 * Species S2: OP31 15-Prime SWAR CRT Modular Ring + Wang Rational Reconstruction
 * + Exact Rational SOS (M == L * diag(D) * L^T) & Knabe Spectral-Gap Evaluator.
 */
#include "zerofp_cap.hpp"

#include <cstring>

namespace zerofp_cap {

static constexpr uint8_t kPrimes15[15] = {
    2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47
};

static constexpr uint64_t kIdempotents15[15] = {
    UINT64_C(307444891294245705), UINT64_C(204963260862830470),
    UINT64_C(368933869553094846), UINT64_C(175682795025283260),
    UINT64_C(503091640299674790), UINT64_C(236496070226342850),
    UINT64_C(108509961633263190), UINT64_C(64725240272472780),
    UINT64_C(294077722107539370), UINT64_C(21203095951327290),
    UINT64_C(277692159878673540), UINT64_C(332372855453238600),
    UINT64_C(59989247081804040),  UINT64_C(171597148629346440),
    UINT64_C(562558737261811290)
};

uint64_t crt15_pack(const uint8_t residues[15]) {
    if (!residues) return ZFC_CRT15_MOD;
    uint64_t acc = 0;
    for (unsigned i = 0; i < 15; ++i) {
        if (residues[i] >= kPrimes15[i]) return ZFC_CRT15_MOD;
        unsigned __int128 term =
            (static_cast<unsigned __int128>(residues[i]) *
             static_cast<unsigned __int128>(kIdempotents15[i])) %
            static_cast<unsigned __int128>(ZFC_CRT15_MOD);
        acc += static_cast<uint64_t>(term);
        if (acc >= ZFC_CRT15_MOD) acc -= ZFC_CRT15_MOD;
    }
    return acc;
}

void crt15_unpack(uint64_t x, uint8_t out[15]) {
    if (!out) return;
    for (unsigned i = 0; i < 15; ++i) {
        out[i] = static_cast<uint8_t>(x % kPrimes15[i]);
    }
}

uint64_t crt15_add(uint64_t a, uint64_t b) {
    uint64_t s = a + b;
    return (s >= ZFC_CRT15_MOD) ? (s - ZFC_CRT15_MOD) : s;
}

uint64_t crt15_sub(uint64_t a, uint64_t b) {
    return (a >= b) ? (a - b) : (a + (ZFC_CRT15_MOD - b));
}

uint64_t crt15_mul(uint64_t a, uint64_t b) {
    unsigned __int128 p =
        static_cast<unsigned __int128>(a) * static_cast<unsigned __int128>(b);
    return static_cast<uint64_t>(p % static_cast<unsigned __int128>(ZFC_CRT15_MOD));
}

ZfcStatus crt15_wang_rational(uint64_t x, int64_t* num_out, uint64_t* den_out) {
    if (!num_out || !den_out) return ZFC_ERR_INVALID_INPUT;
    if (x >= ZFC_CRT15_MOD) return ZFC_ERR_CRT_DOMAIN;

    int64_t r0 = static_cast<int64_t>(ZFC_CRT15_MOD);
    int64_t r1 = static_cast<int64_t>(x);
    int64_t t0 = 0;
    int64_t t1 = 1;

    while (r1 > static_cast<int64_t>(ZFC_CRT15_BOUND)) {
        int64_t q = r0 / r1;
        int64_t r2 = r0 % r1;
        int64_t t2 = t0 - q * t1;
        r0 = r1;
        r1 = r2;
        t0 = t1;
        t1 = t2;
    }

    if (t1 == 0) return ZFC_ERR_RATIONAL_RECON;
    if (t1 < 0) {
        t1 = -t1;
        r1 = -r1;
    }
    if (static_cast<uint64_t>(t1) > ZFC_CRT15_BOUND) return ZFC_ERR_RATIONAL_RECON;

    // Verify gcd(|r1|, t1) == 1
    int64_t ga = (r1 < 0) ? -r1 : r1;
    int64_t gb = t1;
    while (gb != 0) {
        int64_t rem = ga % gb;
        ga = gb;
        gb = rem;
    }
    if (ga != 1) return ZFC_ERR_RATIONAL_RECON;

    *num_out = r1;
    *den_out = static_cast<uint64_t>(t1);
    return ZFC_OK;
}

void crt15_strassen_tensor(const uint64_t factors[3][7][4], uint64_t out_tensor[64], int serial_mode) {
    if (!factors || !out_tensor) return;
    if (!serial_mode) {
        for (unsigned i = 0; i < 4; ++i) {
            for (unsigned j = 0; j < 4; ++j) {
                for (unsigned k = 0; k < 4; ++k) {
                    uint64_t acc = 0;
                    for (unsigned t = 0; t < 7; ++t) {
                        uint64_t prod = crt15_mul(
                            crt15_mul(factors[0][t][i], factors[1][t][j]),
                            factors[2][t][k]);
                        acc = crt15_add(acc, prod);
                    }
                    out_tensor[16u * i + 4u * j + k] = acc;
                }
            }
        }
        return;
    }

    uint8_t u_lanes[7][4][15];
    uint8_t v_lanes[7][4][15];
    uint8_t w_lanes[7][4][15];
    for (unsigned t = 0; t < 7; ++t) {
        for (unsigned c = 0; c < 4; ++c) {
            crt15_unpack(factors[0][t][c], u_lanes[t][c]);
            crt15_unpack(factors[1][t][c], v_lanes[t][c]);
            crt15_unpack(factors[2][t][c], w_lanes[t][c]);
        }
    }
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            for (unsigned k = 0; k < 4; ++k) {
                uint8_t res[15];
                for (unsigned l = 0; l < 15; ++l) {
                    uint32_t acc = 0;
                    for (unsigned t = 0; t < 7; ++t) {
                        acc += static_cast<uint32_t>(u_lanes[t][i][l]) *
                               static_cast<uint32_t>(v_lanes[t][j][l]) *
                               static_cast<uint32_t>(w_lanes[t][k][l]);
                    }
                    res[l] = static_cast<uint8_t>(acc % kPrimes15[l]);
                }
                out_tensor[16u * i + 4u * j + k] = crt15_pack(res);
            }
        }
    }
}

static uint8_t field_ratio_mod(int a, unsigned b, unsigned p) {
    for (unsigned x = 0; x < p; ++x) {
        int diff = static_cast<int>(x * b) - a;
        int m = diff % static_cast<int>(p);
        if (m == 0) return static_cast<uint8_t>(x);
    }
    return 255u;
}

ZfcStatus run_crt15_self_test(ZfcCrt15BenchReport* report) {
    if (!report) return ZFC_ERR_INVALID_INPUT;
    std::memset(report, 0, sizeof(*report));

    uint64_t rng = UINT64_C(0xe94ab913ad73418f);
    for (uint32_t t = 0; t < 32768u; ++t) {
        uint8_t a[15], b[15], got[15];
        for (unsigned i = 0; i < 15; ++i) {
            rng = rng * UINT64_C(6364136223846793005) + UINT64_C(1);
            a[i] = static_cast<uint8_t>((rng >> 32) % kPrimes15[i]);
            b[i] = static_cast<uint8_t>((rng >> 16) % kPrimes15[i]);
        }
        uint64_t x = crt15_pack(a);
        uint64_t y = crt15_pack(b);
        if (x >= ZFC_CRT15_MOD || y >= ZFC_CRT15_MOD) {
            ++report->exact_diff;
            continue;
        }
        crt15_unpack(x, got);
        if (std::memcmp(a, got, 15) != 0) ++report->exact_diff;

        uint64_t ans[3] = {crt15_add(x, y), crt15_sub(x, y), crt15_mul(x, y)};
        for (unsigned op = 0; op < 3; ++op) {
            crt15_unpack(ans[op], got);
            for (unsigned l = 0; l < 15; ++l) {
                unsigned p = kPrimes15[l];
                unsigned want = (op == 0) ? (a[l] + b[l])
                              : (op == 1) ? (a[l] + p - b[l])
                                          : (a[l] * b[l]);
                if (got[l] != (want % p)) ++report->exact_diff;
                ++report->lane_comparisons;
            }
        }
        ++report->crt_cases;
    }

    static const int strassen[3][7][4] = {
        {{1,0,0,1},{0,0,1,1},{1,0,0,0},{0,0,0,1},{1,1,0,0},{-1,0,1,0},{0,1,0,-1}},
        {{1,0,0,1},{1,0,0,0},{0,1,0,-1},{-1,0,1,0},{0,0,0,1},{1,1,0,0},{0,0,1,1}},
        {{1,0,0,1},{0,0,1,-1},{0,1,0,1},{1,0,1,0},{-1,1,0,0},{0,0,0,1},{1,0,0,0}}
    };
    uint64_t factors[3][7][4];
    for (unsigned axis = 0; axis < 3; ++axis) {
        for (unsigned t = 0; t < 7; ++t) {
            for (unsigned j = 0; j < 4; ++j) {
                int a = strassen[axis][t][j] * (axis == 1 ? 53 : 1);
                unsigned b = (axis == 0) ? 53u : 1u;
                uint8_t res[15];
                for (unsigned l = 0; l < 15; ++l) {
                    res[l] = field_ratio_mod(a, b, kPrimes15[l]);
                }
                factors[axis][t][j] = crt15_pack(res);
            }
        }
    }

    int64_t nums[84];
    uint64_t dens[84];
    for (unsigned c = 0; c < 84; ++c) {
        unsigned axis = c / 28;
        unsigned t = (c / 4) % 7;
        unsigned j = c % 4;
        if (crt15_wang_rational(factors[axis][t][j], &nums[c], &dens[c]) != ZFC_OK) {
            ++report->exact_diff;
            continue;
        }
        int want_a = strassen[axis][t][j] * (axis == 1 ? 53 : 1);
        uint64_t want_b = (axis == 0 && want_a != 0) ? 53ULL : 1ULL;
        if (nums[c] != want_a || dens[c] != want_b) ++report->exact_diff;
        ++report->rational_factors;
    }

    uint64_t t_crt[64], t_ser[64];
    crt15_strassen_tensor(factors, t_crt, 0);
    crt15_strassen_tensor(factors, t_ser, 1);
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            for (unsigned k = 0; k < 4; ++k) {
                unsigned idx = 16u * i + 4u * j + k;
                unsigned target = ((i % 2 == j / 2) && (k == 2 * (i / 2) + j % 2)) ? 1u : 0u;
                if (t_crt[idx] != target || t_ser[idx] != target) ++report->exact_diff;
                ++report->tensor_coords;
            }
        }
    }

    // Domain rejection checks
    uint8_t bad[15] = {2};
    int64_t rn = 0;
    uint64_t rd = 0;
    if (crt15_pack(bad) != ZFC_CRT15_MOD) ++report->exact_diff;
    if (crt15_wang_rational(ZFC_CRT15_MOD, &rn, &rd) == ZFC_OK) ++report->exact_diff;
    if (crt15_wang_rational(ZFC_CRT15_MOD / 2, &rn, &rd) == ZFC_OK) ++report->exact_diff;

    report->passed = (report->exact_diff == 0) ? 1u : 0u;
    return report->passed ? ZFC_OK : ZFC_ERR_RATIONAL_RECON;
}

ZfcStatus verify_rational_sos_blocks(
    const std::vector<RationalSosBlock>& blocks,
    ZfcSosReport* report)
{
    if (!report || blocks.empty()) return ZFC_ERR_INVALID_INPUT;
    std::memset(report, 0, sizeof(*report));
    report->sym_ok = 1u;
    report->diag_ok = 1u;
    report->ldlt_exact_ok = 1u;

    for (size_t b = 0; b < blocks.size(); ++b) {
        const RationalSosBlock& blk = blocks[b];
        size_t n = blk.dim;
        size_t r = blk.rank;
        if (n == 0 || blk.M.size() != n * n || blk.L.size() != n * r || blk.D.size() != r) {
            return ZFC_ERR_INVALID_INPUT;
        }
        if (blk.strict_spd && r != n) {
            report->diag_ok = 0u;
            return ZFC_ERR_SOS_NOT_SPD;
        }
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                if (blk.M[i * n + j] != blk.M[j * n + i]) {
                    report->sym_ok = 0u;
                    return ZFC_ERR_SOS_MISMATCH;
                }
            }
        }
        for (size_t k = 0; k < r; ++k) {
            if (!blk.D[k].valid()) {
                report->diag_ok = 0u;
                return ZFC_ERR_INVALID_INPUT;
            }
            if (blk.strict_spd ? (blk.D[k].num <= 0) : (blk.D[k].num < 0)) {
                report->diag_ok = 0u;
                return ZFC_ERR_SOS_NOT_SPD;
            }
        }
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i; j < n; ++j) {
                Rational128 sum(0, 1);
                for (size_t k = 0; k < r; ++k) {
                    if (blk.L[i * r + k].num != 0 && blk.L[j * r + k].num != 0 && blk.D[k].num != 0) {
                        sum = sum + (blk.L[i * r + k] * blk.D[k] * blk.L[j * r + k]);
                    }
                }
                if (sum != blk.M[i * n + j]) {
                    report->ldlt_exact_ok = 0u;
                    return ZFC_ERR_SOS_MISMATCH;
                }
            }
        }
        ++report->blocks_checked;
        report->total_dim += static_cast<uint32_t>(n);
        report->total_rank += static_cast<uint32_t>(r);
    }

    report->passed = (report->sym_ok && report->diag_ok && report->ldlt_exact_ok) ? 1u : 0u;
    return ZFC_OK;
}

ZfcStatus evaluate_knabe_1d_open(
    uint32_t n_bonds,
    const Rational128& gamma_local,
    Rational128* delta_inf_out)
{
    if (n_bonds < 2 || !gamma_local.valid() || !delta_inf_out) {
        return ZFC_ERR_INVALID_INPUT;
    }
    Rational128 thresh(1, static_cast<__int128>(n_bonds));
    Rational128 scale(static_cast<__int128>(n_bonds), static_cast<__int128>(n_bonds - 1));
    *delta_inf_out = scale * (gamma_local - thresh);
    return (delta_inf_out->num > 0) ? ZFC_OK : ZFC_ERR_NOT_POSITIVE;
}

ZfcStatus evaluate_knabe_2d_honeycomb(
    uint32_t c_diag,
    uint32_t c_adj,
    uint32_t c_lin,
    const Rational128& gamma_local,
    Rational128* delta_inf_out)
{
    if (c_adj == 0 || c_lin == 0 || c_diag < c_adj || !gamma_local.valid() || !delta_inf_out) {
        return ZFC_ERR_INVALID_INPUT;
    }
    Rational128 num_val =
        gamma_local * Rational128(static_cast<__int128>(c_lin), 1) -
        Rational128(static_cast<__int128>(c_diag - c_adj), 1);
    *delta_inf_out = num_val * Rational128(1, static_cast<__int128>(c_adj));
    return (delta_inf_out->num > 0) ? ZFC_OK : ZFC_ERR_NOT_POSITIVE;
}

} // namespace zerofp_cap
