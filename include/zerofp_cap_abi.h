/* Copyright (c) 2026 David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 *
 * ZeroFP-CAP Shared ABI — Zero-Float Computer-Assisted Proof Primitives
 */
#ifndef ZEROFP_CAP_ABI_H
#define ZEROFP_CAP_ABI_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define ZFC_ABI_VERSION        0x00010000u
#define ZFC_DYADIC_LIMBS       8u
#define ZFC_DYADIC_FRAC        384u
#define ZFC_Q256_LIMBS         4u
#define ZFC_Q256_FRAC          224u
#define ZFC_Q512_LIMBS         8u
#define ZFC_Q512_FRAC          448u

#define ZFC_CRT15_MOD          UINT64_C(614889782588491410)
#define ZFC_CRT15_BOUND        UINT64_C(554477133)
#define ZFC_CRT15_NUM_PRIMES   15u

#define ZFC_LIE_GROUP_COUNT    13u
#define ZFC_CENTER_NONTRIVIAL  10u

typedef enum ZfcStatus {
    ZFC_OK = 0,
    ZFC_ERR_OVERFLOW = 1,
    ZFC_ERR_INVALID_INPUT = 2,
    ZFC_ERR_FLOAT_REJECTED = 3,
    ZFC_ERR_NOT_NEGATIVE = 4,
    ZFC_ERR_NOT_POSITIVE = 5,
    ZFC_ERR_CONTRACT_FAIL = 6,
    ZFC_ERR_CRT_DOMAIN = 7,
    ZFC_ERR_RATIONAL_RECON = 8,
    ZFC_ERR_SOS_MISMATCH = 9,
    ZFC_ERR_SOS_NOT_SPD = 10,
    ZFC_ERR_BUFFER_SMALL = 11
} ZfcStatus;

typedef struct ZfcDyadicBall384 {
    uint64_t mid[8];
    uint8_t  mid_neg;
    uint8_t  overflow;
    uint8_t  pad[6];
    uint64_t rad[8];
} ZfcDyadicBall384;

typedef struct ZfcKrawczykReport {
    uint32_t linear_lt_1;
    uint32_t radii_neg;
    uint32_t kappa_lt_1;
    uint32_t overflow;
    uint32_t passed;
    uint32_t reserved;
    ZfcDyadicBall384 p_val;
    ZfcDyadicBall384 kappa;
} ZfcKrawczykReport;

typedef struct ZfcCrt15BenchReport {
    uint32_t crt_cases;
    uint32_t lane_comparisons;
    uint32_t rational_factors;
    uint32_t tensor_coords;
    uint32_t exact_diff;
    uint32_t passed;
} ZfcCrt15BenchReport;

typedef struct ZfcSosReport {
    uint32_t blocks_checked;
    uint32_t total_dim;
    uint32_t total_rank;
    uint32_t sym_ok;
    uint32_t diag_ok;
    uint32_t ldlt_exact_ok;
    uint32_t knabe_ok;
    uint32_t passed;
    int64_t  delta_inf_num;
    uint64_t delta_inf_den;
} ZfcSosReport;

typedef struct ZfcLieGroupSpec {
    const char* name;
    const char* family;
    uint16_t dim_g;
    uint16_t h_vee;
    uint16_t center_order;
    uint16_t d1;
    uint16_t d2;
    uint16_t pad;
    uint64_t beta_ir_num;
    uint64_t beta_ir_den;
    uint64_t g2_l6_ub_num;
    uint64_t g2_l6_ub_den;
    uint64_t m0pp_lb_num;
    uint64_t m0pp_lb_den;
    uint64_t cgeo_pi2_num;
    uint64_t cgeo_pi2_den;
    uint32_t axial_g_uv_exp;
    uint32_t axial_eps_exp;
    uint64_t axial_kappa_num;
    uint64_t axial_kappa_den;
    uint32_t smeared_g_uv_exp;
    uint32_t smeared_eps_exp;
    uint64_t smeared_kappa_num;
    uint64_t smeared_kappa_den;
} ZfcLieGroupSpec;

typedef struct ZfcGaugeAuditReport {
    uint32_t groups_checked;
    uint32_t ir_verified;
    uint32_t vortex_verified;
    uint32_t uv_axial_verified;
    uint32_t uv_smeared_verified;
    uint32_t passed;
    uint32_t continuum_millennium_open;
    uint32_t reserved;
} ZfcGaugeAuditReport;

typedef struct ZfcMorphismReport {
    uint32_t items_checked;
    uint32_t max_rad_ulps;
    uint32_t exact_mismatches;
    uint32_t passed;
    char     sha256_hex[65];
    char     pad[7];
} ZfcMorphismReport;

#ifdef __cplusplus
}
#endif

#endif /* ZEROFP_CAP_ABI_H */
