#!/usr/bin/env python3
"""
ZeroFP-CAP External Certificate & SMT-LIB2 Verifier + Merkle Catalog Generator
Owner & Author: David Tom Foss / Wirkung Inc. (david@wirku.ng)
License: PolyForm-Noncommercial-1.0.0

Uses arbitrary-precision Python `int` and `fractions.Fraction` without
floating-point arithmetic. Rejects any IEEE-754 float scalar in any certificate.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import shutil
import subprocess
import sys
from fractions import Fraction
from typing import Any


def assert_no_floats(obj: Any, path: str = "$") -> None:
    if isinstance(obj, float):
        raise ValueError(f"IEEE-754 float scalar rejected at {path}: {obj!r}")
    if isinstance(obj, dict):
        for k, v in obj.items():
            assert_no_floats(v, f"{path}.{k}")
    elif isinstance(obj, list):
        for idx, item in enumerate(obj):
            assert_no_floats(item, f"{path}[{idx}]")


def parse_exact(val: Any) -> Fraction:
    if isinstance(val, bool):
        raise ValueError(f"Boolean is invalid rational scalar: {val!r}")
    if isinstance(val, int):
        return Fraction(val, 1)
    if isinstance(val, str):
        s = val.strip()
        if "/" in s:
            p, q = s.split("/", 1)
            return Fraction(int(p, 0), int(q, 0))
        return Fraction(int(s, 0), 1)
    if isinstance(val, list) and len(val) == 2:
        return Fraction(int(val[0]), int(val[1]))
    raise ValueError(f"Unsupported exact rational encoding: {val!r}")


def parse_dyadic_ball(obj: dict[str, Any]) -> tuple[Fraction, Fraction]:
    if obj.get("overflow", False):
        raise ValueError("DyadicBall has overflow=True")
    frac_bits = int(obj["frac_bits"])
    mid = int(obj["mid_hex"], 16)
    rad = int(obj["rad_hex"], 16)
    if rad < 0:
        raise ValueError("Negative DyadicBall radius")
    denom = 1 << frac_bits
    return Fraction(mid - rad, denom), Fraction(mid + rad, denom)


def verify_krawczyk_cap(cert: dict[str, Any]) -> dict[str, Any]:
    def get_ub(key: str) -> Fraction:
        v = cert[key]
        if isinstance(v, dict) and "mid_hex" in v:
            _, hi = parse_dyadic_ball(v)
            return hi
        return parse_exact(v)

    y0 = get_ub("Y_0")
    z0 = get_ub("Z_0")
    z1 = get_ub("Z_1")
    ztail = get_ub("Z_tail") if "Z_tail" in cert else Fraction(0)
    z2 = get_ub("Z_2")
    r_star = parse_exact(cert["r_star"])

    lin_sum = z0 + z1 + ztail
    p_val = y0 + (lin_sum - 1) * r_star + Fraction(1, 2) * z2 * r_star * r_star
    kappa = lin_sum + z2 * r_star
    checks = {
        "Y_0_nonneg": y0 >= 0,
        "Z_0_nonneg": z0 >= 0,
        "Z_1_nonneg": z1 >= 0,
        "Z_tail_nonneg": ztail >= 0,
        "Z_2_nonneg": z2 >= 0,
        "r_star_positive": r_star > 0,
        "contraction_linear_lt_1": lin_sum < 1,
        "radii_poly_strictly_negative": p_val < 0,
        "contraction_kappa_lt_1": kappa < 1,
    }
    return {
        "schema": "krawczyk_cap_cert_v1",
        "claim": cert.get("claim", ""),
        "passed": all(checks.values()),
        "checks": checks,
        "p_r_star_exact": f"{p_val.numerator}/{p_val.denominator}",
        "kappa_exact": f"{kappa.numerator}/{kappa.denominator}",
    }


def _verify_single_ldlt(
    m_raw: list[list[Any]], l_raw: list[list[Any]], d_raw: list[Any], mode: str
) -> tuple[bool, bool, bool, int, int]:
    n = len(m_raw)
    r = len(d_raw)
    if any(len(row) != n for row in m_raw):
        raise ValueError("Matrix M is not square")
    if len(l_raw) != n or any(len(row) != r for row in l_raw):
        raise ValueError(f"Matrix L shape mismatch: expected {n}x{r}")

    m_mat = [[parse_exact(x) for x in row] for row in m_raw]
    l_mat = [[parse_exact(x) for x in row] for row in l_raw]
    d_vec = [parse_exact(x) for x in d_raw]

    sym_ok = all(m_mat[i][j] == m_mat[j][i] for i in range(n) for j in range(i + 1, n))
    if mode == "SPD":
        d_ok = (r == n) and all(d > 0 for d in d_vec)
    else:
        d_ok = all(d >= 0 for d in d_vec)

    exact_ok = True
    for i in range(n):
        li = l_mat[i]
        for j in range(i, n):
            lj = l_mat[j]
            s = Fraction(0)
            for k in range(r):
                if li[k] != 0 and lj[k] != 0 and d_vec[k] != 0:
                    s += li[k] * d_vec[k] * lj[k]
            if s != m_mat[i][j]:
                exact_ok = False
                break
        if not exact_ok:
            break
    return sym_ok, d_ok, exact_ok, n, r


def verify_rational_sos(cert: dict[str, Any]) -> dict[str, Any]:
    mode = cert.get("positivity_mode", "PSD")
    if "blocks" in cert:
        total_dim = 0
        total_rank = 0
        sym_ok = True
        d_ok = True
        exact_ok = True
        for blk in cert["blocks"]:
            bmode = blk.get("positivity_mode", mode)
            s_ok, dk, ex_ok, n_i, r_i = _verify_single_ldlt(blk["M"], blk["L"], blk["D"], bmode)
            sym_ok = sym_ok and s_ok
            d_ok = d_ok and dk
            exact_ok = exact_ok and ex_ok
            total_dim += n_i
            total_rank += r_i
        n, r = total_dim, total_rank
    else:
        sym_ok, d_ok, exact_ok, n, r = _verify_single_ldlt(cert["M"], cert["L"], cert["D"], mode)

    checks = {
        "M_symmetric": sym_ok,
        "D_positive_or_nonneg": d_ok,
        "M_equals_L_D_LT_exact": exact_ok,
    }
    return {
        "schema": "rational_sos_cert_v1",
        "claim": cert.get("claim", ""),
        "dim": n,
        "rank": r,
        "mode": mode,
        "passed": all(checks.values()),
        "checks": checks,
    }


def verify_obstruction_flip(cert: dict[str, Any]) -> dict[str, Any]:
    checks = {
        "has_initial_failure": cert.get("initial_status") == "FAIL",
        "has_obstruction_type": bool(cert.get("obstruction_type")),
        "has_compiled_escape": bool(cert.get("compiled_escape")),
        "has_final_cert": "final_certificate" in cert,
    }
    sub_res = None
    if "final_certificate" in cert:
        sub_res = verify_certificate(cert["final_certificate"])
        checks["final_certificate_passed"] = sub_res["passed"]
    return {
        "schema": "obstruction_vector_v1",
        "claim": cert.get("claim", ""),
        "passed": all(checks.values()),
        "checks": checks,
        "final_verification": sub_res,
    }


def verify_ym27_all13(cert: dict[str, Any]) -> dict[str, Any]:
    groups = cert.get("groups", [])
    scope = cert.get("epistemic_scope", {})
    ir_ok = 0
    vortex_ok = 0
    ax_ok = 0
    sm_ok = 0
    ball_ok = 0
    for g in groups:
        bir = parse_exact(g["beta_ir_exact"])
        lo_b, hi_b = parse_dyadic_ball(g["beta_ir_ball384"])
        g2_ub = parse_exact(g["g2_l6_ub_exact"])
        m0pp = parse_exact(g["m0pp_lb_exact"])
        if bir > 0 and g2_ub < Fraction(1, 100) and m0pp > 0 and lo_b <= bir <= hi_b:
            ir_ok += 1
        cgeo = parse_exact(g["cgeo_over_pi2_exact"])
        if g["center_order"] > 1 and 0 < cgeo <= Fraction(1, 2):
            vortex_ok += 1

        ax_k = parse_exact(g["uv_axial"]["kappa_lip_exact"])
        lo_ax, hi_ax = parse_dyadic_ball(g["uv_axial"]["kappa_lip_ball384"])
        if 0 < ax_k < Fraction(1, 2) and lo_ax <= ax_k <= hi_ax:
            ax_ok += 1

        sm_k = parse_exact(g["uv_smeared"]["kappa_lip_exact"])
        lo_sm, hi_sm = parse_dyadic_ball(g["uv_smeared"]["kappa_lip_ball384"])
        if 0 < sm_k < Fraction(1, 2) and lo_sm <= sm_k <= hi_sm:
            sm_ok += 1

        if lo_b <= bir <= hi_b and lo_ax <= ax_k <= hi_ax and lo_sm <= sm_k <= hi_sm:
            ball_ok += 1

    checks = {
        "count_13": len(groups) == 13,
        "ir_all13_ok": ir_ok == 13,
        "vortex_10_ok": vortex_ok == 10,
        "uv_axial_13_ok": ax_ok == 13,
        "uv_smeared_13_ok": sm_ok == 13,
        "dyadic_containment_13_ok": ball_ok == 13,
        "continuum_open_honest": scope.get("continuum_millennium_open") is True,
    }
    return {
        "schema": "ym27_all13_gauge_cert_v1",
        "claim": cert.get("claim", ""),
        "passed": all(checks.values()),
        "checks": checks,
    }


def verify_certificate(cert: dict[str, Any]) -> dict[str, Any]:
    schema = cert.get("schema", "")
    if schema == "krawczyk_cap_cert_v1":
        return verify_krawczyk_cap(cert)
    if schema == "rational_sos_cert_v1":
        return verify_rational_sos(cert)
    if schema == "obstruction_vector_v1":
        return verify_obstruction_flip(cert)
    if schema == "ym27_all13_gauge_cert_v1":
        return verify_ym27_all13(cert)
    raise ValueError(f"Unknown certificate schema: {schema!r}")


def merkle_root_sha256(items: list[tuple[str, bytes]]) -> str:
    if not items:
        return hashlib.sha256(b"").hexdigest()
    nodes = [
        hashlib.sha256(b"\x00" + rel.encode("utf-8") + b"\x00" + digest).digest()
        for rel, digest in sorted(items, key=lambda x: x[0])
    ]
    while len(nodes) > 1:
        nxt: list[bytes] = []
        for i in range(0, len(nodes), 2):
            left = nodes[i]
            right = nodes[i + 1] if i + 1 < len(nodes) else nodes[i]
            nxt.append(hashlib.sha256(b"\x01" + left + right).digest())
        nodes = nxt
    return nodes[0].hex()


def main() -> int:
    ap = argparse.ArgumentParser(description="Verify ZeroFP-CAP certs and SMT-LIB2 corpus")
    ap.add_argument("--root", default=str(pathlib.Path(__file__).resolve().parents[1]))
    ap.add_argument("--z3", default=None, help="Path to z3 binary for SMT-LIB2 replay")
    ap.add_argument("--skip-z3", action="store_true")
    ap.add_argument("--write-catalog", action="store_true")
    args = ap.parse_args()

    root = pathlib.Path(args.root).resolve()
    cert_files = sorted((root / "certs").glob("*.json"))
    smt2_files = sorted((root / "smt2").glob("*.smt2"))

    all_ok = True
    cert_entries = []
    merkle_leaves: list[tuple[str, bytes]] = []
    total_cert_items = 0

    for cf in cert_files:
        raw = cf.read_bytes()
        data = json.loads(raw.decode("utf-8"))
        assert_no_floats(data, cf.name)
        items = data if isinstance(data, list) else [data]
        item_results = []
        for item in items:
            res = verify_certificate(item)
            item_results.append(res)
            total_cert_items += 1
            if not res["passed"]:
                all_ok = False
        digest_bytes = hashlib.sha256(raw).digest()
        rel = str(cf.relative_to(root))
        merkle_leaves.append((rel, digest_bytes))
        cert_entries.append({
            "path": rel,
            "bytes": len(raw),
            "sha256": digest_bytes.hex(),
            "schema": items[0].get("schema", "") if items else "",
            "item_count": len(items),
            "all_passed": all(r["passed"] for r in item_results),
        })

    z3_bin = args.z3 or shutil.which("z3")
    smt2_entries = []
    z3_unsat_count = 0
    for sf in smt2_files:
        raw = sf.read_bytes()
        digest_bytes = hashlib.sha256(raw).digest()
        rel = str(sf.relative_to(root))
        merkle_leaves.append((rel, digest_bytes))
        status_str = "skipped"
        if not args.skip_z3 and z3_bin:
            proc = subprocess.run([z3_bin, "-smt2", str(sf)], capture_output=True, text=True)
            lines = [ln.strip() for ln in proc.stdout.splitlines() if ln.strip()]
            status_str = lines[-1] if (proc.returncode == 0 and lines) else f"error:{proc.returncode}"
            if status_str == "unsat":
                z3_unsat_count += 1
            else:
                all_ok = False
        smt2_entries.append({
            "path": rel,
            "bytes": len(raw),
            "sha256": digest_bytes.hex(),
            "z3_status": status_str,
        })

    merkle = merkle_root_sha256(merkle_leaves)
    summary = {
        "schema": "wirkung.zerofp_cap.catalog.v1",
        "author": "David Tom Foss",
        "organization": "Wirkung Inc.",
        "contact": "david@wirku.ng",
        "license": "PolyForm-Noncommercial-1.0.0",
        "merkle_algorithm": "sha256_binary_tree(leaf=0x00||rel_path||0x00||sha256_bytes, node=0x01||left||right)",
        "merkle_root": merkle,
        "totals": {
            "cert_files": len(cert_files),
            "cert_items_verified": total_cert_items,
            "smt2_files": len(smt2_files),
            "smt2_z3_unsat": z3_unsat_count,
            "z3_replayed": bool(not args.skip_z3 and z3_bin),
            "all_passed": all_ok,
        },
        "certificates": cert_entries,
        "smt2_obligations": smt2_entries,
    }

    if args.write_catalog:
        (root / "CATALOG.json").write_text(json.dumps(summary, indent=2) + "\n", encoding="utf-8")

    print(json.dumps(summary["totals"], indent=2))
    print(f"MERKLE_ROOT={merkle}")
    return 0 if all_ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
