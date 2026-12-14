/* Copyright (c) 2026 David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 *
 * Species S1: Multi-limb DyadicBall<8, 384> outward-rounded arithmetic,
 * Krawczyk / Radii-Polynomial CAP verifier, and strict IEEE-754 float rejection.
 */
#include "zerofp_cap.hpp"

#include <cstring>

namespace zerofp_cap {

ZfcStatus validate_json_no_ieee754(const char* json_str, size_t len) {
    if (!json_str) return ZFC_ERR_INVALID_INPUT;
    bool in_string = false;
    bool escaped = false;
    for (size_t i = 0; i < len; ++i) {
        char c = json_str[i];
        if (in_string) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                in_string = false;
            }
            continue;
        }
        if (c == '"') {
            in_string = true;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r' ||
            c == '{' || c == '}' || c == '[' || c == ']' ||
            c == ':' || c == ',') {
            continue;
        }
        // Check bare token
        if (c == 't' && i + 4 <= len && std::memcmp(json_str + i, "true", 4) == 0) {
            i += 3;
            continue;
        }
        if (c == 'f' && i + 5 <= len && std::memcmp(json_str + i, "false", 5) == 0) {
            i += 4;
            continue;
        }
        if (c == 'n' && i + 4 <= len && std::memcmp(json_str + i, "null", 4) == 0) {
            i += 3;
            continue;
        }
        if (c == 'N' || c == 'I' || c == 'i') {
            return ZFC_ERR_FLOAT_REJECTED;
        }
        if (c == '-' || (c >= '0' && c <= '9')) {
            size_t j = i;
            if (json_str[j] == '-') ++j;
            if (j >= len || json_str[j] < '0' || json_str[j] > '9') {
                return ZFC_ERR_INVALID_INPUT;
            }
            while (j < len) {
                char d = json_str[j];
                if (d >= '0' && d <= '9') {
                    ++j;
                    continue;
                }
                if (d == '.' || d == 'e' || d == 'E') {
                    return ZFC_ERR_FLOAT_REJECTED;
                }
                break;
            }
            i = j - 1;
            continue;
        }
        return ZFC_ERR_INVALID_INPUT;
    }
    return in_string ? ZFC_ERR_INVALID_INPUT : ZFC_OK;
}

ZfcStatus verify_krawczyk_radii_poly(
    const DyadicBall384& Y0,
    const DyadicBall384& Z0,
    const DyadicBall384& Z1,
    const DyadicBall384& Ztail,
    const DyadicBall384& Z2,
    const DyadicBall384& r_star,
    ZfcKrawczykReport* out)
{
    if (!out) return ZFC_ERR_INVALID_INPUT;
    std::memset(out, 0, sizeof(*out));

    if (Y0.overflow || Z0.overflow || Z1.overflow || Ztail.overflow ||
        Z2.overflow || r_star.overflow) {
        out->overflow = 1u;
        return ZFC_ERR_OVERFLOW;
    }

    if (!Y0.non_negative() || !Z0.non_negative() || !Z1.non_negative() ||
        !Ztail.non_negative() || !Z2.non_negative() || !r_star.strictly_positive()) {
        return ZFC_ERR_INVALID_INPUT;
    }

    DyadicBall384 one = DyadicBall384::from_i64(1);
    DyadicBall384 half = DyadicBall384::from_pow2(1, 1);

    DyadicBall384 lin_sum = DyadicBall384::add(DyadicBall384::add(Z0, Z1), Ztail);
    DyadicBall384 lin_margin = DyadicBall384::sub(one, lin_sum);
    DyadicBall384 lin = DyadicBall384::sub(lin_sum, one);

    DyadicBall384 r2 = DyadicBall384::mul(r_star, r_star);
    DyadicBall384 quad = DyadicBall384::mul(DyadicBall384::mul(half, Z2), r2);
    DyadicBall384 p_val = DyadicBall384::add(DyadicBall384::add(Y0, DyadicBall384::mul(lin, r_star)), quad);
    DyadicBall384 kappa = DyadicBall384::add(lin_sum, DyadicBall384::mul(Z2, r_star));
    DyadicBall384 kappa_margin = DyadicBall384::sub(one, kappa);

    bool ov = lin_sum.overflow || lin_margin.overflow || lin.overflow ||
              r2.overflow || quad.overflow || p_val.overflow ||
              kappa.overflow || kappa_margin.overflow;

    out->overflow = ov ? 1u : 0u;
    out->linear_lt_1 = (!ov && lin_margin.strictly_positive()) ? 1u : 0u;
    out->radii_neg = (!ov && p_val.strictly_negative()) ? 1u : 0u;
    out->kappa_lt_1 = (!ov && kappa_margin.strictly_positive()) ? 1u : 0u;
    out->p_val = p_val.to_c_abi();
    out->kappa = kappa.to_c_abi();

    if (ov) return ZFC_ERR_OVERFLOW;
    if (!out->linear_lt_1 || !out->kappa_lt_1) return ZFC_ERR_CONTRACT_FAIL;
    if (!out->radii_neg) return ZFC_ERR_NOT_NEGATIVE;

    out->passed = 1u;
    return ZFC_OK;
}

ZfcStatus verify_krawczyk_1d_contraction(
    const DyadicBall384& x0,
    const DyadicBall384& radius,
    const DyadicBall384& Y_precond,
    const DyadicBall384& f_x0,
    const DyadicBall384& fprime_enclosure,
    DyadicBall384* k_enclosure_out)
{
    if (x0.overflow || radius.overflow || Y_precond.overflow ||
        f_x0.overflow || fprime_enclosure.overflow) {
        return ZFC_ERR_OVERFLOW;
    }
    if (!radius.strictly_positive()) {
        return ZFC_ERR_NOT_POSITIVE;
    }

    DyadicBall384 one = DyadicBall384::from_i64(1);
    DyadicBall384 yf0 = DyadicBall384::mul(Y_precond, f_x0);
    DyadicBall384 newton_pt = DyadicBall384::sub(x0, yf0);

    DyadicBall384 contract_op = DyadicBall384::sub(one, DyadicBall384::mul(Y_precond, fprime_enclosure));
    bool r_ov = false;
    UIntL<8> r_ub = radius.abs_ub(r_ov);
    if (r_ov) return ZFC_ERR_OVERFLOW;

    DyadicBall384 delta_B(IntL<8>(), r_ub, false);
    DyadicBall384 k_enc = DyadicBall384::add(newton_pt, DyadicBall384::mul(contract_op, delta_B));
    if (k_enclosure_out) *k_enclosure_out = k_enc;
    if (k_enc.overflow) return ZFC_ERR_OVERFLOW;

    DyadicBall384 shift = DyadicBall384::sub(k_enc, x0);
    bool s_ov = false;
    UIntL<8> shift_ub = shift.abs_ub(s_ov);
    if (s_ov) return ZFC_ERR_OVERFLOW;

    // Strict interior inclusion: |K - x0|_ub < radius_lb = radius.mid - radius.rad
    bool br = false;
    UIntL<8> r_lb = UIntL<8>::sub_borrow(radius.mid.u, radius.rad, br);
    if (br) return ZFC_ERR_CONTRACT_FAIL;

    return (shift_ub < r_lb) ? ZFC_OK : ZFC_ERR_CONTRACT_FAIL;
}

} // namespace zerofp_cap
