/* Copyright (c) 2026 David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 *
 * Comprehensive C++17 Zero-FP Self-Verification Suite for ZeroFP-CAP.
 */
#include "zerofp_cap.hpp"

#include <cassert>
#include <cstdio>
#include <cstring>

using namespace zerofp_cap;

static uint64_t read_ts_ns() {
    // Deterministic monotonic counter via standard clock_gettime is avoided if
    // not needed, or use inline rdtsc/steady integer counter; keep pure zero-FP.
    return 0;
}

static bool test_s1_dyadic_and_krawczyk() {
    // 1. Exact ABI struct sizes
    static_assert(sizeof(ZfcDyadicBall384) == 136u, "ZfcDyadicBall384 size");

    // 2. DyadicBall<8, 384> outward-rounded multiplication test
    DyadicBall384 a = DyadicBall384::from_i64(3);
    DyadicBall384 b = DyadicBall384::from_i64(-7);
    a.rad = UIntL<8>::from_u64(1);
    b.rad = UIntL<8>::from_u64(2);
    DyadicBall384 prod = DyadicBall384::mul(a, b);
    if (prod.overflow || !prod.strictly_negative()) return false;
    if (prod.rad < UIntL<8>::from_u64(14)) return false;

    // 3. Radii-polynomial check in DyadicBall<8, 384>
    // Y0 = 1/1024, Z0 = 1/8, Z1 = 1/8, Ztail = 1/16, Z2 = 2, r* = 1/64
    DyadicBall384 Y0 = DyadicBall384::from_pow2(1, 10);
    DyadicBall384 Z0 = DyadicBall384::from_pow2(1, 3);
    DyadicBall384 Z1 = DyadicBall384::from_pow2(1, 3);
    DyadicBall384 Zt = DyadicBall384::from_pow2(1, 4);
    DyadicBall384 Z2 = DyadicBall384::from_i64(2);
    DyadicBall384 rs = DyadicBall384::from_pow2(1, 6);

    ZfcKrawczykReport krep{};
    if (verify_krawczyk_radii_poly(Y0, Z0, Z1, Zt, Z2, rs, &krep) != ZFC_OK) return false;
    if (!krep.passed || !krep.linear_lt_1 || !krep.radii_neg || !krep.kappa_lt_1 || krep.overflow) {
        return false;
    }

    // 4. 1D Krawczyk contraction for f(x) = x^2 - 2 at x0 = 99/70 (approx sqrt(2)), R = 1/100
    // f(99/70) = 9801/4900 - 2 = 1/4900; f'(x) = 2x; on [99/70 - 1/100, 99/70 + 1/100],
    // f'(B) subset [2*(99/70 - 1/100), 2*(99/70 + 1/100)], Y = 35/99.
    DyadicBall384 x0 = DyadicBall384::from_rational_outward(99, 70);
    DyadicBall384 rad = DyadicBall384::from_rational_outward(1, 100);
    DyadicBall384 Yp = DyadicBall384::from_rational_outward(35, 99);
    DyadicBall384 fx0 = DyadicBall384::from_rational_outward(1, 4900);
    DyadicBall384 two = DyadicBall384::from_i64(2);
    DyadicBall384 B_enc(x0.mid, UIntL<8>::from_u64(0), false);
    {
        bool ov = false;
        UIntL<8> r_ub = rad.abs_ub(ov);
        if (ov) return false;
        DyadicBall384 r_ball(IntL<8>(), r_ub, false);
        B_enc = DyadicBall384::add(x0, r_ball);
    }
    DyadicBall384 fp_enc = DyadicBall384::mul(two, B_enc);
    DyadicBall384 k_out;
    if (verify_krawczyk_1d_contraction(x0, rad, Yp, fx0, fp_enc, &k_out) != ZFC_OK) {
        return false;
    }

    // 5. IEEE-754 float literal rejection gate
    const char* bad_float = "{\"Y_0\": 0.001, \"overflow\": false}";
    const char* bad_sci   = "{\"Y_0\": 1e-6, \"overflow\": false}";
    const char* bad_nan   = "{\"Y_0\": NaN, \"overflow\": false}";
    const char* good_hex  = "{\"Y_0\": {\"mid_hex\": \"0x1\", \"rad_hex\": \"0x0\", \"frac_bits\": 384, \"overflow\": false}}";
    if (validate_json_no_ieee754(bad_float, std::strlen(bad_float)) != ZFC_ERR_FLOAT_REJECTED) return false;
    if (validate_json_no_ieee754(bad_sci, std::strlen(bad_sci)) != ZFC_ERR_FLOAT_REJECTED) return false;
    if (validate_json_no_ieee754(bad_nan, std::strlen(bad_nan)) != ZFC_ERR_FLOAT_REJECTED) return false;
    if (validate_json_no_ieee754(good_hex, std::strlen(good_hex)) != ZFC_OK) return false;

    std::printf("[PASS S1] DyadicBall<8,384>(%zu B) | q384_mul_neg=1 radii_poly=1 krawczyk_1d=1 float_reject=3/3\n",
                sizeof(ZfcDyadicBall384));
    return true;
}

static bool test_s2_crt15_and_rational_sos() {
    ZfcCrt15BenchReport crep{};
    if (run_crt15_self_test(&crep) != ZFC_OK || !crep.passed) return false;

    // Q19 3-site Spin-3/2 Triangle AKLT Sector M=0 (dim=1), M=1 (dim=3), plus 3x3 Cartan A3 SPD
    RationalSosBlock b_m0;
    b_m0.dim = 1;
    b_m0.rank = 1;
    b_m0.strict_spd = true;
    b_m0.M = {Rational128(33, 5)};
    b_m0.L = {Rational128(1, 1)};
    b_m0.D = {Rational128(33, 5)};

    RationalSosBlock b_m1;
    b_m1.dim = 3;
    b_m1.rank = 3;
    b_m1.strict_spd = true;
    b_m1.M = {
        Rational128(87, 10),  Rational128(111, 20), Rational128(111, 20),
        Rational128(111, 20), Rational128(87, 10),  Rational128(111, 20),
        Rational128(111, 20), Rational128(111, 20), Rational128(87, 10)
    };
    b_m1.L = {
        Rational128(1, 1),   Rational128(0, 1),   Rational128(0, 1),
        Rational128(37, 58), Rational128(1, 1),   Rational128(0, 1),
        Rational128(37, 58), Rational128(37, 95), Rational128(1, 1)
    };
    b_m1.D = {Rational128(87, 10), Rational128(1197, 232), Rational128(2079, 475)};

    // Q22 Spin-1 singlet frustration block (1x1)
    RationalSosBlock b_q22;
    b_q22.dim = 1;
    b_q22.rank = 1;
    b_q22.strict_spd = true;
    b_q22.M = {Rational128(2, 3)};
    b_q22.L = {Rational128(1, 1)};
    b_q22.D = {Rational128(2, 3)};

    std::vector<RationalSosBlock> blocks = {b_m0, b_m1, b_q22};
    ZfcSosReport srep{};
    if (verify_rational_sos_blocks(blocks, &srep) != ZFC_OK || !srep.passed) return false;

    // Knabe 1D open n=3 with local gap gamma=1/2 -> delta_inf = (3/2)*(1/2 - 1/3) = 1/4
    Rational128 d1d;
    if (evaluate_knabe_1d_open(3u, Rational128(1, 2), &d1d) != ZFC_OK) return false;
    if (d1d != Rational128(1, 4)) return false;

    // Knabe 2D honeycomb: c_diag=6, c_adj=4, c_lin=10, gamma=3/10 -> (3 - 2)/4 = 1/4
    Rational128 d2d;
    if (evaluate_knabe_2d_honeycomb(6u, 4u, 10u, Rational128(3, 10), &d2d) != ZFC_OK) return false;
    if (d2d != Rational128(1, 4)) return false;

    std::printf("[PASS S2] OP31_CRT15 cases=%u lane_cmp=%u factors=%u coords=%u diff=%u | SOS blocks=%u dim=%u knabe_1d=1/4 knabe_2d=1/4\n",
                crep.crt_cases, crep.lane_comparisons, crep.rational_factors,
                crep.tensor_coords, crep.exact_diff,
                srep.blocks_checked, srep.total_dim);
    return true;
}

static bool test_s3_all13_gauge_and_uv_cauchy() {
    ZfcGaugeAuditReport grep{};
    if (audit_all13_gauge_certificates(&grep) != ZFC_OK || !grep.passed) return false;
    if (grep.groups_checked != 13u || grep.ir_verified != 13u ||
        grep.vortex_verified != 10u || grep.uv_axial_verified != 13u ||
        grep.uv_smeared_verified != 13u || grep.continuum_millennium_open != 1u) {
        return false;
    }

    // Verify Frechet-Lipschitz contraction ball for q_A = 1/160 (= 0.00625)
    DyadicBall384 q_A = DyadicBall384::from_rational_outward(1, 160);
    DyadicBall384 kappa_ball;
    if (verify_uv_cauchy_contraction_ball(q_A, &kappa_ball) != ZFC_OK) return false;

    // Exact value for q_A = 1/160: 19/48 + (27/4)*(1/160)*(319/160)/(159/160)^2
    // = 19/48 + (27*319)/(4*159^2) = 19/48 + 8613/101124 = 19/48 + 957/11236 = ... < 1/2
    if (!kappa_ball.contains_rational(19LL * 11236LL + 48LL * 957LL, 48ULL * 11236ULL)) {
        // Reduce numerator/denominator via Rational128
        Rational128 exact_k = Rational128(19, 48) + Rational128(957, 11236);
        if (!kappa_ball.contains_rational(static_cast<int64_t>(exact_k.num),
                                          static_cast<uint64_t>(exact_k.den))) {
            return false;
        }
    }

    // Also verify YM25 Cartan A3 SPD block
    RationalSosBlock a3;
    a3.dim = 3;
    a3.rank = 3;
    a3.strict_spd = true;
    a3.M = {
        Rational128(2, 1), Rational128(-1, 1), Rational128(0, 1),
        Rational128(-1, 1), Rational128(2, 1), Rational128(-1, 1),
        Rational128(0, 1), Rational128(-1, 1), Rational128(2, 1)
    };
    a3.L = {
        Rational128(1, 1), Rational128(0, 1), Rational128(0, 1),
        Rational128(-1, 2), Rational128(1, 1), Rational128(0, 1),
        Rational128(0, 1), Rational128(-2, 3), Rational128(1, 1)
    };
    a3.D = {Rational128(2, 1), Rational128(3, 2), Rational128(4, 3)};
    ZfcSosReport srep{};
    if (verify_rational_sos_blocks(std::vector<RationalSosBlock>{a3}, &srep) != ZFC_OK) return false;

    std::printf("[PASS S3] YM23-27 groups=%u ir=%u/13 vortex=%u/10 uv_ax=%u/13 uv_sm=%u/13 | q_A=1/160_kappa_lt_half=1 continuum_open=%u\n",
                grep.groups_checked, grep.ir_verified, grep.vortex_verified,
                grep.uv_axial_verified, grep.uv_smeared_verified,
                grep.continuum_millennium_open);
    return true;
}

static bool test_morphisms() {
    // 1. Phi_{1 <-> 2}: CRT15 rational (coprime denominators >= 53) <-> DyadicBall<8, 384>
    static const int64_t nums[16] = {1, -1, 3, -7, 19, 27, 534, 1219, -37, 111, 2079, -1, 1, 5, -13, 47};
    static const uint64_t crt_dens[16] = {53, 59, 61, 67, 71, 73, 79, 83, 89, 97, 101, 103, 107, 109, 113, 127};
    static const uint64_t rat_dens[8]  = {2, 3, 8, 25, 48, 1000, 160, 1024};
    static const uint8_t p15[15] = {2,3,5,7,11,13,17,19,23,29,31,37,41,43,47};

    uint32_t mismatches = 0;
    uint32_t max_rad = 0;
    for (int idx = 0; idx < 8; ++idx) {
        DyadicBall384 br;
        if (phi_1_2_rational_to_dyadic(nums[idx], rat_dens[idx], &br) != ZFC_OK) return false;
        if (!br.contains_rational(nums[idx], rat_dens[idx])) ++mismatches;
    }
    for (int idx = 0; idx < 16; ++idx) {
        DyadicBall384 b1;
        if (phi_1_2_rational_to_dyadic(nums[idx], crt_dens[idx], &b1) != ZFC_OK) return false;
        if (!b1.contains_rational(nums[idx], crt_dens[idx])) ++mismatches;
        if (b1.rad.w[0] > max_rad) max_rad = static_cast<uint32_t>(b1.rad.w[0]);

        // Encode into CRT15 (mod M) and round-trip via Phi_{2 -> 1}
        uint8_t lanes[15];
        for (unsigned l = 0; l < 15; ++l) {
            unsigned p = p15[l];
            unsigned inv_found = 0;
            for (unsigned x = 0; x < p; ++x) {
                int64_t lhs = static_cast<int64_t>(x) * static_cast<int64_t>(crt_dens[idx]);
                int64_t diff = (lhs - nums[idx]) % static_cast<int64_t>(p);
                if (diff == 0) {
                    lanes[l] = static_cast<uint8_t>(x);
                    inv_found = 1;
                    break;
                }
            }
            if (!inv_found) return false;
        }
        uint64_t cval = crt15_pack(lanes);
        DyadicBall384 b2;
        int64_t r_num = 0;
        uint64_t r_den = 0;
        if (phi_2_1_crt15_to_dyadic(cval, &b2, &r_num, &r_den) != ZFC_OK) return false;
        if (b2.mid != b1.mid || b2.rad != b1.rad) ++mismatches;
    }
    if (mismatches != 0) return false;

    // 2. Phi_{2 -> 3}: Rational SOS block -> self-contained SMT-LIB2 UNSAT obligation
    RationalSosBlock blk;
    blk.dim = 3;
    blk.rank = 3;
    blk.strict_spd = true;
    blk.M = {
        Rational128(4, 1), Rational128(2, 1), Rational128(1, 1),
        Rational128(2, 1), Rational128(5, 1), Rational128(2, 1),
        Rational128(1, 1), Rational128(2, 1), Rational128(6, 1)
    };
    blk.L = {
        Rational128(1, 1), Rational128(0, 1), Rational128(0, 1),
        Rational128(1, 2), Rational128(1, 1), Rational128(0, 1),
        Rational128(1, 4), Rational128(3, 8), Rational128(1, 1)
    };
    blk.D = {Rational128(4, 1), Rational128(4, 1), Rational128(83, 16)};

    std::string smt2;
    if (phi_2_3_sos_block_to_smt2("Canonical_3x3_SPD_SOS", blk, &smt2) != ZFC_OK) return false;
    if (smt2.find("(set-logic QF_NRA)") == std::string::npos ||
        smt2.find("(check-sat)") == std::string::npos) {
        return false;
    }

    // 3. Phi_{1 -> 3}: Krawczyk DyadicBall<8, 384> -> canonical zero-float JSON + SHA-256
    DyadicBall384 Y0 = DyadicBall384::from_pow2(1, 10);
    DyadicBall384 Z0 = DyadicBall384::from_pow2(1, 3);
    DyadicBall384 Z1 = DyadicBall384::from_pow2(1, 3);
    DyadicBall384 Zt = DyadicBall384::from_pow2(1, 4);
    DyadicBall384 Z2 = DyadicBall384::from_i64(2);
    std::string wire_json;
    char sha_hex[65];
    if (phi_1_3_krawczyk_to_wire_json_sha256(
            "ZeroFP-CAP Q384 Radii-Polynomial Self-Cert",
            Y0, Z0, Z1, Zt, Z2, 1, 64, &wire_json, sha_hex) != ZFC_OK) {
        return false;
    }
    if (validate_json_no_ieee754(wire_json.data(), wire_json.size()) != ZFC_OK) return false;
    if (std::strlen(sha_hex) != 64) return false;

    std::printf("[PASS MORPH] phi_1<->2 items=16 max_rad_ulps=%u mismatches=%u | phi_2->3 smt2_bytes=%zu | phi_1->3 json_bytes=%zu sha256=%.16s...\n",
                max_rad, mismatches, smt2.size(), wire_json.size(), sha_hex);
    (void)read_ts_ns();
    return true;
}

int main() {
    if (!test_s1_dyadic_and_krawczyk()) return 1;
    if (!test_s2_crt15_and_rational_sos()) return 2;
    if (!test_s3_all13_gauge_and_uv_cauchy()) return 3;
    if (!test_morphisms()) return 4;
    std::printf("=== ALL ZEROFP-CAP TESTS PASSED ===\n");
    return 0;
}
