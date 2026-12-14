; ABI-Z3-3: 64-bit two's-complement shr_floor_with_rem QF_BV identity
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun sh () (_ BitVec 64))
(declare-fun a () (_ BitVec 64))
(assert
 (bvule sh (_ bv63 64)))
(assert
 (let ((?x175 ((_ zero_extend 64) sh)))
(let ((?x179 (bvshl (_ bv1 128) ?x175)))
(let ((?x180 (bvsub ?x179 (_ bv1 128))))
(let ((?x182 (bvand ((_ zero_extend 64) a) ?x180)))
(let ((?x174 ((_ sign_extend 64) a)))
(let ((?x184 (bvadd (bvshl ((_ sign_extend 64) (bvashr a sh)) ?x175) ?x182)))
(or (and (distinct ?x184 ?x174) true) (bvuge ?x182 ?x179)))))))))
(check-sat)
