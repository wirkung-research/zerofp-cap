/* Copyright (c) 2026 David Tom Foss / Wirkung Inc. (david@wirku.ng)
 * License: PolyForm-Noncommercial-1.0.0
 *
 * Explicit C++17 Transformation Morphisms across S1, S2, and S3 + SHA-256.
 */
#include "zerofp_cap.hpp"

#include <cstring>

namespace zerofp_cap {

// Dependency-free SHA-256 (zero floats, zero external libs)
static inline uint32_t rotr32(uint32_t x, uint32_t n) {
    return (x >> n) | (x << (32u - n));
}

void sha256_bytes(const uint8_t* data, size_t len, uint8_t digest[32]) {
    static const uint32_t K[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
    };
    uint32_t H[8] = {
        0x6a09e667u,0xbb67ae85u,0x3c6ef372u,0xa54ff53au,
        0x510e527fu,0x9b05688cu,0x1f83d9abu,0x5be0cd19u
    };

    uint64_t bitlen = static_cast<uint64_t>(len) * 8ULL;
    size_t total_blocks = ((len + 9u) + 63u) / 64u;
    for (size_t blk = 0; blk < total_blocks; ++blk) {
        uint8_t block[64];
        std::memset(block, 0, sizeof(block));
        size_t off = blk * 64u;
        for (size_t i = 0; i < 64u; ++i) {
            size_t pos = off + i;
            if (pos < len) {
                block[i] = data[pos];
            } else if (pos == len) {
                block[i] = 0x80u;
            }
        }
        if (blk + 1u == total_blocks) {
            for (int b = 0; b < 8; ++b) {
                block[56 + b] = static_cast<uint8_t>((bitlen >> (56 - 8 * b)) & 0xffu);
            }
        }

        uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(block[4 * i]) << 24) |
                   (static_cast<uint32_t>(block[4 * i + 1]) << 16) |
                   (static_cast<uint32_t>(block[4 * i + 2]) << 8) |
                   static_cast<uint32_t>(block[4 * i + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
            uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        uint32_t a = H[0], b = H[1], c = H[2], d = H[3];
        uint32_t e = H[4], f = H[5], g = H[6], h = H[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t t1 = h + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            h = g; g = f; f = e; e = d + t1;
            d = c; c = b; b = a; a = t1 + t2;
        }
        H[0] += a; H[1] += b; H[2] += c; H[3] += d;
        H[4] += e; H[5] += f; H[6] += g; H[7] += h;
    }

    for (int i = 0; i < 8; ++i) {
        digest[4 * i]     = static_cast<uint8_t>((H[i] >> 24) & 0xffu);
        digest[4 * i + 1] = static_cast<uint8_t>((H[i] >> 16) & 0xffu);
        digest[4 * i + 2] = static_cast<uint8_t>((H[i] >> 8) & 0xffu);
        digest[4 * i + 3] = static_cast<uint8_t>(H[i] & 0xffu);
    }
}

void sha256_hex(const uint8_t* data, size_t len, char hex_out[65]) {
    static const char hx[] = "0123456789abcdef";
    uint8_t dig[32];
    sha256_bytes(data, len, dig);
    for (int i = 0; i < 32; ++i) {
        hex_out[2 * i] = hx[(dig[i] >> 4) & 0xfu];
        hex_out[2 * i + 1] = hx[dig[i] & 0xfu];
    }
    hex_out[64] = '\0';
}

ZfcStatus phi_1_2_rational_to_dyadic(
    int64_t num,
    uint64_t den,
    DyadicBall384* ball_out)
{
    if (!ball_out || den == 0) return ZFC_ERR_INVALID_INPUT;
    DyadicBall384 b = DyadicBall384::from_rational_outward(num, den);
    if (b.overflow) return ZFC_ERR_OVERFLOW;
    if (!b.contains_rational(num, den)) return ZFC_ERR_CONTRACT_FAIL;
    *ball_out = b;
    return ZFC_OK;
}

ZfcStatus phi_2_1_crt15_to_dyadic(
    uint64_t crt_val,
    DyadicBall384* ball_out,
    int64_t* num_out,
    uint64_t* den_out)
{
    if (!ball_out) return ZFC_ERR_INVALID_INPUT;
    int64_t num = 0;
    uint64_t den = 0;
    ZfcStatus st = crt15_wang_rational(crt_val, &num, &den);
    if (st != ZFC_OK) return st;
    if (num_out) *num_out = num;
    if (den_out) *den_out = den;
    return phi_1_2_rational_to_dyadic(num, den, ball_out);
}

static std::string i128_to_str(__int128 v) {
    if (v == 0) return "0";
    bool neg = (v < 0);
    unsigned __int128 av = neg ? (static_cast<unsigned __int128>(-(v + 1)) + 1u)
                               : static_cast<unsigned __int128>(v);
    std::string rev;
    while (av > 0) {
        rev.push_back(static_cast<char>('0' + (av % 10u)));
        av /= 10u;
    }
    if (neg) rev.push_back('-');
    std::string out;
    for (size_t i = rev.size(); i-- > 0;) out.push_back(rev[i]);
    return out;
}

static std::string rational_to_smt2(const Rational128& q) {
    if (q.den == 1) {
        if (q.num < 0) return "(- " + i128_to_str(-q.num) + ")";
        return i128_to_str(q.num);
    }
    if (q.num < 0) {
        return "(/ (- " + i128_to_str(-q.num) + ") " + i128_to_str(q.den) + ")";
    }
    return "(/ " + i128_to_str(q.num) + " " + i128_to_str(q.den) + ")";
}

ZfcStatus phi_2_3_sos_block_to_smt2(
    const char* theorem_name,
    const RationalSosBlock& block,
    std::string* smt2_out)
{
    if (!theorem_name || !smt2_out) return ZFC_ERR_INVALID_INPUT;
    ZfcSosReport rep{};
    std::vector<RationalSosBlock> single(1, block);
    ZfcStatus st = verify_rational_sos_blocks(single, &rep);
    if (st != ZFC_OK) return st;

    size_t n = block.dim;
    size_t r = block.rank;
    std::string s;
    s += "; Morphism Phi_{2->3}: ";
    s += theorem_name;
    s += "\n(set-logic QF_NRA)\n(set-info :status unsat)\n";
    for (size_t i = 0; i < n; ++i) {
        s += "(declare-fun x_" + std::to_string(i) + " () Real)\n";
    }
    // Enforce non-zero vector when strict SPD, or arbitrary real vector for PSD
    if (block.strict_spd) {
        s += "(assert (or";
        for (size_t i = 0; i < n; ++i) {
            s += " (not (= x_" + std::to_string(i) + " 0))";
        }
        s += "))\n";
    }
    // Negated positivity: assert x^T M x <= 0 (for SPD) or x^T M x < 0 (for PSD)
    // Expand x^T M x = sum_{i,j} M_{ij} x_i x_j
    s += "(assert (";
    s += block.strict_spd ? "<=" : "<";
    s += " (+";
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            const Rational128& mij = block.M[i * n + j];
            if (mij.num == 0) continue;
            s += " (* " + rational_to_smt2(mij) + " (* x_" + std::to_string(i) +
                 " x_" + std::to_string(j) + "))";
        }
    }
    s += ") 0))\n";
    // Include explicit SOS identity witness constraint:
    // x^T M x == sum_{k=0}^{r-1} D_k * (sum_i L_{ik} x_i)^2
    s += "(assert (= (+";
    for (size_t i = 0; i < n; ++i) {
        for (size_t j = 0; j < n; ++j) {
            const Rational128& mij = block.M[i * n + j];
            if (mij.num == 0) continue;
            s += " (* " + rational_to_smt2(mij) + " (* x_" + std::to_string(i) +
                 " x_" + std::to_string(j) + "))";
        }
    }
    s += ") (+";
    for (size_t k = 0; k < r; ++k) {
        std::string lin = "(+";
        for (size_t i = 0; i < n; ++i) {
            const Rational128& lik = block.L[i * r + k];
            if (lik.num == 0) continue;
            lin += " (* " + rational_to_smt2(lik) + " x_" + std::to_string(i) + ")";
        }
        lin += ")";
        s += " (* " + rational_to_smt2(block.D[k]) + " (* " + lin + " " + lin + "))";
    }
    s += ")))\n(check-sat)\n(exit)\n";
    *smt2_out = s;
    return ZFC_OK;
}

static std::string escape_json_str(const char* src) {
    std::string out;
    if (!src) return out;
    for (size_t i = 0; src[i] != '\0'; ++i) {
        char c = src[i];
        if (c == '"' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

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
    char sha256_hex_out[65])
{
    if (!claim || !json_out || r_den == 0 || r_num <= 0) return ZFC_ERR_INVALID_INPUT;
    DyadicBall384 r_ball = DyadicBall384::from_rational_outward(r_num, r_den);
    ZfcKrawczykReport krep{};
    ZfcStatus st = verify_krawczyk_radii_poly(Y0, Z0, Z1, Ztail, Z2, r_ball, &krep);
    if (st != ZFC_OK) return st;

    std::string j = "{\n";
    j += "  \"schema\": \"krawczyk_cap_cert_v1\",\n";
    j += "  \"claim\": \"" + escape_json_str(claim) + "\",\n";
    j += "  \"Y_0\": " + Y0.to_json() + ",\n";
    j += "  \"Z_0\": " + Z0.to_json() + ",\n";
    j += "  \"Z_1\": " + Z1.to_json() + ",\n";
    j += "  \"Z_tail\": " + Ztail.to_json() + ",\n";
    j += "  \"Z_2\": " + Z2.to_json() + ",\n";
    j += "  \"r_star\": \"" + std::to_string(r_num) + "/" + std::to_string(r_den) + "\"\n";
    j += "}\n";

    ZfcStatus jst = validate_json_no_ieee754(j.data(), j.size());
    if (jst != ZFC_OK) return jst;

    if (sha256_hex_out) {
        sha256_hex(reinterpret_cast<const uint8_t*>(j.data()), j.size(), sha256_hex_out);
    }
    *json_out = j;
    return ZFC_OK;
}

} // namespace zerofp_cap
