/* Copyright (c) 2026 David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 *
 * ZeroFP-CAP C++17 Header — Multi-Limb DyadicBall<L, FRAC>, SWAR_CRT15,
 * Rational SOS, 13-Group Lattice Gauge Audit, and Transformation Morphisms.
 */
#ifndef ZEROFP_CAP_HPP
#define ZEROFP_CAP_HPP

#include "zerofp_cap_abi.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace zerofp_cap {

template <size_t L>
struct UIntL {
    uint64_t w[L];

    constexpr UIntL() : w{} {}

    static constexpr UIntL from_u64(uint64_t v) {
        UIntL r;
        r.w[0] = v;
        return r;
    }

    bool is_zero() const {
        uint64_t acc = 0;
        for (size_t i = 0; i < L; ++i) acc |= w[i];
        return acc == 0;
    }

    int cmp(const UIntL& o) const {
        for (size_t i = L; i-- > 0;) {
            if (w[i] < o.w[i]) return -1;
            if (w[i] > o.w[i]) return 1;
        }
        return 0;
    }

    bool operator==(const UIntL& o) const { return cmp(o) == 0; }
    bool operator!=(const UIntL& o) const { return cmp(o) != 0; }
    bool operator<(const UIntL& o) const { return cmp(o) < 0; }
    bool operator<=(const UIntL& o) const { return cmp(o) <= 0; }
    bool operator>(const UIntL& o) const { return cmp(o) > 0; }
    bool operator>=(const UIntL& o) const { return cmp(o) >= 0; }

    static UIntL add_carry(const UIntL& a, const UIntL& b, bool& carry_out) {
        UIntL r;
        unsigned __int128 c = 0;
        for (size_t i = 0; i < L; ++i) {
            unsigned __int128 s = static_cast<unsigned __int128>(a.w[i]) +
                                  static_cast<unsigned __int128>(b.w[i]) + c;
            r.w[i] = static_cast<uint64_t>(s);
            c = s >> 64;
        }
        carry_out = (c != 0);
        return r;
    }

    static UIntL sub_borrow(const UIntL& a, const UIntL& b, bool& borrow_out) {
        UIntL r;
        unsigned __int128 br = 0;
        for (size_t i = 0; i < L; ++i) {
            unsigned __int128 ai = a.w[i];
            unsigned __int128 bi = static_cast<unsigned __int128>(b.w[i]) + br;
            if (ai >= bi) {
                r.w[i] = static_cast<uint64_t>(ai - bi);
                br = 0;
            } else {
                r.w[i] = static_cast<uint64_t>(
                    (static_cast<unsigned __int128>(1) << 64) + ai - bi);
                br = 1;
            }
        }
        borrow_out = (br != 0);
        return r;
    }

    static UIntL shl(const UIntL& a, size_t bits, bool& overflow) {
        UIntL r;
        overflow = false;
        if (bits == 0) return a;
        if (bits >= 64 * L) {
            overflow = !a.is_zero();
            return r;
        }
        size_t ws = bits / 64;
        size_t bs = bits % 64;
        for (size_t i = L - ws; i < L; ++i) {
            if (a.w[i] != 0) overflow = true;
        }
        if (bs != 0 && ws < L) {
            if ((a.w[L - 1 - ws] >> (64 - bs)) != 0) overflow = true;
        }
        for (size_t i = L; i-- > 0;) {
            if (i < ws) {
                r.w[i] = 0;
            } else {
                uint64_t hi = a.w[i - ws] << bs;
                uint64_t lo = (bs != 0 && i > ws) ? (a.w[i - ws - 1] >> (64 - bs)) : 0;
                r.w[i] = hi | lo;
            }
        }
        return r;
    }

    static UIntL shr_floor(const UIntL& a, size_t bits, bool& lost_nonzero) {
        UIntL r;
        lost_nonzero = false;
        if (bits == 0) return a;
        if (bits >= 64 * L) {
            lost_nonzero = !a.is_zero();
            return r;
        }
        size_t ws = bits / 64;
        size_t bs = bits % 64;
        for (size_t i = 0; i < ws; ++i) {
            if (a.w[i] != 0) lost_nonzero = true;
        }
        if (bs != 0 && (a.w[ws] & ((UINT64_C(1) << bs) - UINT64_C(1))) != 0) {
            lost_nonzero = true;
        }
        for (size_t i = 0; i + ws < L; ++i) {
            uint64_t lo = a.w[i + ws] >> bs;
            uint64_t hi = (bs != 0 && i + ws + 1 < L) ? (a.w[i + ws + 1] << (64 - bs)) : 0;
            r.w[i] = lo | hi;
        }
        return r;
    }

    static UIntL shr_ceil(const UIntL& a, size_t bits, bool& overflow) {
        bool lost = false;
        UIntL q = shr_floor(a, bits, lost);
        overflow = false;
        if (lost) {
            bool c = false;
            q = add_carry(q, from_u64(1), c);
            if (c) overflow = true;
        }
        return q;
    }

    static UIntL low_mask_rem(const UIntL& a, size_t bits) {
        UIntL r;
        if (bits == 0) return r;
        if (bits >= 64 * L) return a;
        size_t ws = bits / 64;
        size_t bs = bits % 64;
        for (size_t i = 0; i < ws; ++i) r.w[i] = a.w[i];
        if (bs != 0) {
            r.w[ws] = a.w[ws] & ((UINT64_C(1) << bs) - UINT64_C(1));
        }
        return r;
    }

    static UIntL<2 * L> mul_wide(const UIntL& a, const UIntL& b) {
        UIntL<2 * L> r;
        for (size_t i = 0; i < L; ++i) {
            unsigned __int128 c = 0;
            for (size_t j = 0; j < L; ++j) {
                unsigned __int128 cur = static_cast<unsigned __int128>(r.w[i + j]) +
                                        static_cast<unsigned __int128>(a.w[i]) *
                                        static_cast<unsigned __int128>(b.w[j]) + c;
                r.w[i + j] = static_cast<uint64_t>(cur);
                c = cur >> 64;
            }
            r.w[i + L] += static_cast<uint64_t>(c);
        }
        return r;
    }

    template <size_t L2>
    static UIntL<L2> resize(const UIntL& a, bool& overflow) {
        UIntL<L2> r;
        overflow = false;
        size_t m = (L < L2) ? L : L2;
        for (size_t i = 0; i < m; ++i) r.w[i] = a.w[i];
        for (size_t i = L2; i < L; ++i) {
            if (a.w[i] != 0) overflow = true;
        }
        return r;
    }

    std::string to_hex() const {
        if (is_zero()) return "0x0";
        static const char hex_chars[] = "0123456789abcdef";
        std::string out = "0x";
        bool started = false;
        for (size_t i = L; i-- > 0;) {
            if (!started) {
                if (w[i] == 0) continue;
                started = true;
                bool nz = false;
                for (int sh = 60; sh >= 0; sh -= 4) {
                    uint8_t nib = static_cast<uint8_t>((w[i] >> sh) & 0xFu);
                    if (nib != 0 || nz || sh == 0) {
                        out.push_back(hex_chars[nib]);
                        nz = true;
                    }
                }
            } else {
                for (int sh = 60; sh >= 0; sh -= 4) {
                    out.push_back(hex_chars[(w[i] >> sh) & 0xFu]);
                }
            }
        }
        return out;
    }

    static bool from_hex(const char* s, UIntL& out) {
        out = UIntL();
        if (!s) return false;
        if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) s += 2;
        size_t len = std::strlen(s);
        if (len == 0) return false;
        size_t nib_idx = 0;
        for (size_t i = len; i-- > 0;) {
            char c = s[i];
            uint64_t v = 0;
            if (c >= '0' && c <= '9') v = static_cast<uint64_t>(c - '0');
            else if (c >= 'a' && c <= 'f') v = static_cast<uint64_t>(10 + (c - 'a'));
            else if (c >= 'A' && c <= 'F') v = static_cast<uint64_t>(10 + (c - 'A'));
            else return false;
            size_t limb = nib_idx / 16;
            size_t shift = (nib_idx % 16) * 4;
            if (limb >= L) {
                if (v != 0) return false;
            } else {
                out.w[limb] |= (v << shift);
            }
            ++nib_idx;
        }
        return true;
    }

    static bool div_mod_u64(const UIntL& a, uint64_t d, UIntL& q_out, uint64_t& rem_out) {
        if (d == 0) return false;
        q_out = UIntL();
        unsigned __int128 rem = 0;
        for (size_t i = L; i-- > 0;) {
            unsigned __int128 cur = (rem << 64) | static_cast<unsigned __int128>(a.w[i]);
            q_out.w[i] = static_cast<uint64_t>(cur / d);
            rem = cur % d;
        }
        rem_out = static_cast<uint64_t>(rem);
        return true;
    }
};

template <size_t L>
struct IntL {
    UIntL<L> u;
    bool neg;

    constexpr IntL() : u(), neg(false) {}
    explicit IntL(const UIntL<L>& mag, bool n = false) : u(mag), neg(n && !mag.is_zero()) {}

    static IntL from_i64(int64_t v) {
        if (v < 0) {
            uint64_t av = static_cast<uint64_t>(-(v + 1)) + UINT64_C(1);
            return IntL(UIntL<L>::from_u64(av), true);
        }
        return IntL(UIntL<L>::from_u64(static_cast<uint64_t>(v)), false);
    }

    bool is_zero() const { return u.is_zero(); }
    bool is_neg() const { return neg && !u.is_zero(); }
    const UIntL<L>& abs_u() const { return u; }

    static IntL neg_op(const IntL& a) {
        return IntL(a.u, !a.neg);
    }

    static IntL add(const IntL& a, const IntL& b, bool& overflow) {
        overflow = false;
        if (a.neg == b.neg) {
            bool c = false;
            UIntL<L> s = UIntL<L>::add_carry(a.u, b.u, c);
            overflow = c;
            return IntL(s, a.neg);
        }
        int cmp = a.u.cmp(b.u);
        if (cmp == 0) return IntL();
        bool br = false;
        if (cmp > 0) {
            return IntL(UIntL<L>::sub_borrow(a.u, b.u, br), a.neg);
        }
        return IntL(UIntL<L>::sub_borrow(b.u, a.u, br), b.neg);
    }

    static IntL sub(const IntL& a, const IntL& b, bool& overflow) {
        return add(a, neg_op(b), overflow);
    }

    static IntL<2 * L> mul_wide(const IntL& a, const IntL& b) {
        UIntL<2 * L> m = UIntL<L>::mul_wide(a.u, b.u);
        return IntL<2 * L>(m, (a.neg != b.neg) && !m.is_zero());
    }

    static IntL shr_floor_with_rem(const IntL& a, size_t bits, UIntL<L>& rem_out) {
        bool lost = false;
        UIntL<L> q = UIntL<L>::shr_floor(a.u, bits, lost);
        UIntL<L> lo = UIntL<L>::low_mask_rem(a.u, bits);
        if (!a.neg || !lost) {
            rem_out = lo;
            return IntL(q, a.neg);
        }
        bool c = false;
        UIntL<L> q1 = UIntL<L>::add_carry(q, UIntL<L>::from_u64(1), c);
        if (bits >= 64 * L) {
            rem_out = UIntL<L>();
        } else {
            bool sh_ov = false;
            UIntL<L> two_f = UIntL<L>::shl(UIntL<L>::from_u64(1), bits, sh_ov);
            bool br = false;
            rem_out = sh_ov ? UIntL<L>() : UIntL<L>::sub_borrow(two_f, lo, br);
        }
        return IntL(q1, true);
    }

    template <size_t L2>
    static IntL<L2> resize_signed(const IntL& a, bool& overflow) {
        UIntL<L2> r = UIntL<L>::template resize<L2>(a.u, overflow);
        return IntL<L2>(r, a.neg);
    }

    int cmp(const IntL& o) const {
        if (is_zero() && o.is_zero()) return 0;
        if (neg != o.neg) return neg ? -1 : 1;
        int c = u.cmp(o.u);
        return neg ? -c : c;
    }

    bool operator==(const IntL& o) const { return cmp(o) == 0; }
    bool operator!=(const IntL& o) const { return cmp(o) != 0; }

    std::string to_signed_hex() const {
        if (is_zero()) return "0x0";
        return (neg ? "-" : "") + u.to_hex();
    }

    static bool from_signed_hex(const char* s, IntL& out) {
        if (!s) return false;
        bool is_n = false;
        if (*s == '-') {
            is_n = true;
            ++s;
        } else if (*s == '+') {
            ++s;
        }
        UIntL<L> mag;
        if (!UIntL<L>::from_hex(s, mag)) return false;
        out = IntL(mag, is_n);
        return true;
    }
};

template <size_t L, size_t FRAC>
struct DyadicBall {
    IntL<L>  mid;
    UIntL<L> rad;
    bool     overflow;

    DyadicBall() : mid(), rad(), overflow(false) {}
    DyadicBall(const IntL<L>& m, const UIntL<L>& r, bool ov = false)
        : mid(m), rad(r), overflow(ov) {}

    static DyadicBall from_i64(int64_t v) {
        IntL<L> base = IntL<L>::from_i64(v);
        bool ov = false;
        UIntL<L> shifted = UIntL<L>::shl(base.u, FRAC, ov);
        return DyadicBall(IntL<L>(shifted, base.neg), UIntL<L>::from_u64(0), ov);
    }

    static DyadicBall from_pow2(int64_t coeff, size_t neg_exp) {
        IntL<L> base = IntL<L>::from_i64(coeff);
        if (neg_exp <= FRAC) {
            bool ov = false;
            UIntL<L> s = UIntL<L>::shl(base.u, FRAC - neg_exp, ov);
            return DyadicBall(IntL<L>(s, base.neg), UIntL<L>::from_u64(0), ov);
        }
        size_t shift = neg_exp - FRAC;
        bool lost = false;
        UIntL<L> q = UIntL<L>::shr_floor(base.u, shift, lost);
        if (!lost) {
            return DyadicBall(IntL<L>(q, base.neg), UIntL<L>::from_u64(0), false);
        }
        return DyadicBall(IntL<L>(q, base.neg), UIntL<L>::from_u64(1), false);
    }

    static DyadicBall from_rational_outward(int64_t num, uint64_t den) {
        if (den == 0) return DyadicBall(IntL<L>(), UIntL<L>(), true);
        if (num == 0) return DyadicBall();
        bool is_n = (num < 0);
        uint64_t anum = is_n ? (static_cast<uint64_t>(-(num + 1)) + UINT64_C(1))
                             : static_cast<uint64_t>(num);
        bool ov = false;
        UIntL<L + 1> wide_num = UIntL<L + 1>::from_u64(anum);
        wide_num = UIntL<L + 1>::shl(wide_num, FRAC, ov);
        UIntL<L + 1> q_wide;
        uint64_t rem = 0;
        if (!UIntL<L + 1>::div_mod_u64(wide_num, den, q_wide, rem)) {
            return DyadicBall(IntL<L>(), UIntL<L>(), true);
        }
        bool ov_r = false;
        UIntL<L> q = UIntL<L + 1>::template resize<L>(q_wide, ov_r);
        UIntL<L> r = UIntL<L>::from_u64(rem == 0 ? 0ULL : 1ULL);
        return DyadicBall(IntL<L>(q, is_n), r, ov || ov_r);
    }

    static DyadicBall add(const DyadicBall& a, const DyadicBall& b) {
        bool ov1 = false, ov2 = false;
        IntL<L> m = IntL<L>::add(a.mid, b.mid, ov1);
        UIntL<L> r = UIntL<L>::add_carry(a.rad, b.rad, ov2);
        return DyadicBall(m, r, a.overflow || b.overflow || ov1 || ov2);
    }

    static DyadicBall sub(const DyadicBall& a, const DyadicBall& b) {
        bool ov1 = false, ov2 = false;
        IntL<L> m = IntL<L>::sub(a.mid, b.mid, ov1);
        UIntL<L> r = UIntL<L>::add_carry(a.rad, b.rad, ov2);
        return DyadicBall(m, r, a.overflow || b.overflow || ov1 || ov2);
    }

    static DyadicBall neg(const DyadicBall& a) {
        return DyadicBall(IntL<L>::neg_op(a.mid), a.rad, a.overflow);
    }

    UIntL<L> abs_ub(bool& ov_out) const {
        bool c = false;
        UIntL<L> res = UIntL<L>::add_carry(mid.abs_u(), rad, c);
        ov_out = overflow || c;
        return res;
    }

    static DyadicBall mul(const DyadicBall& a, const DyadicBall& b) {
        bool ov = a.overflow || b.overflow;
        IntL<2 * L> P = IntL<L>::mul_wide(a.mid, b.mid);
        UIntL<2 * L> t1 = UIntL<L>::mul_wide(a.mid.abs_u(), b.rad);
        UIntL<2 * L> t2 = UIntL<L>::mul_wide(b.mid.abs_u(), a.rad);
        UIntL<2 * L> t3 = UIntL<L>::mul_wide(a.rad, b.rad);

        bool c1 = false, c2 = false, c3 = false;
        UIntL<2 * L> E = UIntL<2 * L>::add_carry(t1, t2, c1);
        E = UIntL<2 * L>::add_carry(E, t3, c2);
        if (c1 || c2) ov = true;

        UIntL<2 * L> rem;
        IntL<2 * L> q_wide = IntL<2 * L>::shr_floor_with_rem(P, FRAC, rem);
        UIntL<2 * L> err_num = UIntL<2 * L>::add_carry(E, rem, c3);
        if (c3) ov = true;

        bool cov = false;
        UIntL<2 * L> r_wide = UIntL<2 * L>::shr_ceil(err_num, FRAC, cov);
        if (cov) ov = true;

        bool ov_m = false, ov_r = false;
        IntL<L> m_out = IntL<2 * L>::template resize_signed<L>(q_wide, ov_m);
        UIntL<L> r_out = UIntL<2 * L>::template resize<L>(r_wide, ov_r);
        return DyadicBall(m_out, r_out, ov || ov_m || ov_r);
    }

    bool non_negative() const {
        if (overflow) return false;
        if (!mid.is_neg()) return true;
        return rad >= mid.abs_u();
    }

    bool strictly_negative() const {
        if (overflow) return false;
        if (!mid.is_neg()) return false;
        return rad < mid.abs_u();
    }

    bool strictly_positive() const {
        if (overflow) return false;
        if (mid.is_neg() || mid.is_zero()) return false;
        return rad < mid.u;
    }

    bool contains_rational(int64_t num, uint64_t den) const {
        if (overflow || den == 0) return false;
        DyadicBall pt = from_rational_outward(num, den);
        if (pt.overflow) return false;
        // Exact containment check: (mid - rad) <= num*2^FRAC/den <= (mid + rad)
        // Compute lo = mid - rad, hi = mid + rad in IntL<L+1>
        bool ov1 = false, ov2 = false;
        IntL<L> r_signed(rad, false);
        IntL<L> lo = IntL<L>::sub(mid, r_signed, ov1);
        IntL<L> hi = IntL<L>::add(mid, r_signed, ov2);
        if (ov1 || ov2) return false;

        // Compare lo * den <= num * 2^FRAC <= hi * den
        IntL<L + 1> lo_w = IntL<L>::template resize_signed<L + 1>(lo, ov1);
        IntL<L + 1> hi_w = IntL<L>::template resize_signed<L + 1>(hi, ov2);
        IntL<L + 1> den_i = IntL<L + 1>::from_i64(0);
        den_i.u = UIntL<L + 1>::from_u64(den);

        IntL<2 * (L + 1)> lhs = IntL<L + 1>::mul_wide(lo_w, den_i);
        IntL<2 * (L + 1)> rhs = IntL<L + 1>::mul_wide(hi_w, den_i);

        IntL<2 * (L + 1)> num_i = IntL<2 * (L + 1)>::from_i64(num);
        bool sh_ov = false;
        UIntL<2 * (L + 1)> num_sh = UIntL<2 * (L + 1)>::shl(num_i.u, FRAC, sh_ov);
        if (sh_ov) return false;
        IntL<2 * (L + 1)> target(num_sh, num_i.neg);
        return (lhs.cmp(target) <= 0) && (target.cmp(rhs) <= 0);
    }

    std::string to_json() const {
        std::string out = "{\"limbs\":";
        out += std::to_string(L);
        out += ",\"frac_bits\":";
        out += std::to_string(FRAC);
        out += ",\"mid_hex\":\"";
        out += mid.to_signed_hex();
        out += "\",\"rad_hex\":\"";
        out += rad.to_hex();
        out += "\",\"overflow\":";
        out += (overflow ? "true" : "false");
        out += "}";
        return out;
    }

    ZfcDyadicBall384 to_c_abi() const {
        ZfcDyadicBall384 c{};
        size_t copy_limbs = (L < 8) ? L : 8;
        for (size_t i = 0; i < copy_limbs; ++i) {
            c.mid[i] = mid.u.w[i];
            c.rad[i] = rad.w[i];
        }
        c.mid_neg = mid.is_neg() ? 1u : 0u;
        c.overflow = overflow ? 1u : 0u;
        return c;
    }
};

using DyadicBallQ256 = DyadicBall<4, 224>;
using DyadicBall384  = DyadicBall<8, 384>;
using DyadicBallQ512 = DyadicBall<8, 448>;

// Exact 128-bit rational arithmetic (zero floats)
struct Rational128 {
    __int128 num;
    __int128 den;

    static __int128 iabs128(__int128 x) { return x < 0 ? -x : x; }
    static __int128 igcd128(__int128 a, __int128 b) {
        a = iabs128(a);
        b = iabs128(b);
        while (b != 0) {
            __int128 r = a % b;
            a = b;
            b = r;
        }
        return a == 0 ? 1 : a;
    }

    Rational128() : num(0), den(1) {}
    Rational128(__int128 n, __int128 d = 1) : num(n), den(d) { normalize(); }

    void normalize() {
        if (den == 0) { num = 0; den = 0; return; }
        if (den < 0) { num = -num; den = -den; }
        if (num == 0) { den = 1; return; }
        __int128 g = igcd128(num, den);
        num /= g;
        den /= g;
    }

    bool valid() const { return den > 0; }
    bool operator==(const Rational128& o) const { return valid() && o.valid() && num == o.num && den == o.den; }
    bool operator!=(const Rational128& o) const { return !(*this == o); }
    bool operator<(const Rational128& o) const { return num * o.den < o.num * den; }
    bool operator<=(const Rational128& o) const { return num * o.den <= o.num * den; }
    bool operator>(const Rational128& o) const { return num * o.den > o.num * den; }
    bool operator>=(const Rational128& o) const { return num * o.den >= o.num * den; }

    Rational128 operator+(const Rational128& o) const {
        if (!valid() || !o.valid()) return Rational128(0, 0);
        __int128 g = igcd128(den, o.den);
        __int128 d1 = den / g;
        __int128 d2 = o.den / g;
        return Rational128(num * d2 + o.num * d1, d1 * o.den);
    }
    Rational128 operator-(const Rational128& o) const {
        if (!valid() || !o.valid()) return Rational128(0, 0);
        __int128 g = igcd128(den, o.den);
        __int128 d1 = den / g;
        __int128 d2 = o.den / g;
        return Rational128(num * d2 - o.num * d1, d1 * o.den);
    }
    Rational128 operator*(const Rational128& o) const {
        if (!valid() || !o.valid()) return Rational128(0, 0);
        __int128 g1 = igcd128(num, o.den);
        __int128 g2 = igcd128(o.num, den);
        return Rational128((num / g1) * (o.num / g2), (den / g2) * (o.den / g1));
    }
};

// Species S1 API
ZfcStatus validate_json_no_ieee754(const char* json_str, size_t len);
ZfcStatus verify_krawczyk_radii_poly(
    const DyadicBall384& Y0,
    const DyadicBall384& Z0,
    const DyadicBall384& Z1,
    const DyadicBall384& Ztail,
    const DyadicBall384& Z2,
    const DyadicBall384& r_star,
    ZfcKrawczykReport* out);
ZfcStatus verify_krawczyk_1d_contraction(
    const DyadicBall384& x0,
    const DyadicBall384& radius,
    const DyadicBall384& Y_precond,
    const DyadicBall384& f_x0,
    const DyadicBall384& fprime_enclosure,
    DyadicBall384* k_enclosure_out);

// Species S2 API (OP31 15-prime SWAR CRT + Rational SOS & Knabe)
uint64_t crt15_pack(const uint8_t residues[15]);
void     crt15_unpack(uint64_t x, uint8_t out[15]);
uint64_t crt15_add(uint64_t a, uint64_t b);
uint64_t crt15_sub(uint64_t a, uint64_t b);
uint64_t crt15_mul(uint64_t a, uint64_t b);
ZfcStatus crt15_wang_rational(uint64_t x, int64_t* num_out, uint64_t* den_out);
void     crt15_strassen_tensor(const uint64_t factors[3][7][4], uint64_t out_tensor[64], int serial_mode);
ZfcStatus run_crt15_self_test(ZfcCrt15BenchReport* report);

struct RationalSosBlock {
    size_t dim;
    size_t rank;
    bool strict_spd;
    std::vector<Rational128> M; // dim * dim
    std::vector<Rational128> L; // dim * rank
    std::vector<Rational128> D; // rank
};

ZfcStatus verify_rational_sos_blocks(
    const std::vector<RationalSosBlock>& blocks,
    ZfcSosReport* report);
ZfcStatus evaluate_knabe_1d_open(
    uint32_t n_bonds,
    const Rational128& gamma_local,
    Rational128* delta_inf_out);
ZfcStatus evaluate_knabe_2d_honeycomb(
    uint32_t c_diag,
    uint32_t c_adj,
    uint32_t c_lin,
    const Rational128& gamma_local,
    Rational128* delta_inf_out);

// Species S3 API (YM23-YM27 All-13 Lie Groups)
const ZfcLieGroupSpec* get_lie_group_specs(size_t* count_out);
ZfcStatus audit_all13_gauge_certificates(ZfcGaugeAuditReport* report);
ZfcStatus verify_uv_cauchy_contraction_ball(
    const DyadicBall384& q_A,
    DyadicBall384* kappa_lip_out);

// Explicit C++17 Transformation Morphisms
ZfcStatus phi_1_2_rational_to_dyadic(
    int64_t num,
    uint64_t den,
    DyadicBall384* ball_out);
ZfcStatus phi_2_1_crt15_to_dyadic(
    uint64_t crt_val,
    DyadicBall384* ball_out,
    int64_t* num_out,
    uint64_t* den_out);
ZfcStatus phi_2_3_sos_block_to_smt2(
    const char* theorem_name,
    const RationalSosBlock& block,
    std::string* smt2_out);
ZfcStatus phi_1_3_krawczyk_to_wire_json_sha256(
    const char* claim,
    const DyadicBall384& Y0,
    const DyadicBall384& Z0,
    const DyadicBall384& Z1,
    const DyadicBall384& Ztail,
    const DyadicBall384& Z2,
    int64_t r_num,
    uint64_t r_den,
    std::string* json_out,
    char sha256_hex_out[65]);

void sha256_bytes(const uint8_t* data, size_t len, uint8_t digest[32]);
void sha256_hex(const uint8_t* data, size_t len, char hex_out[65]);

} // namespace zerofp_cap

#endif // ZEROFP_CAP_HPP
