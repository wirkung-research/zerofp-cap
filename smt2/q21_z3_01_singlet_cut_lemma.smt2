; Q21-Z3-1: Universal commuting-projector singlet-cut lemma
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun alpha () Real)
(declare-fun nu1 () Real)
(declare-fun nv1 () Real)
(declare-fun tu () Real)
(declare-fun tv () Real)
(declare-fun nu () Real)
(declare-fun nv () Real)
(declare-fun ip () Real)
(assert
 (>= alpha 0.0))
(assert
 (> (/ 1.0 2.0) alpha))
(assert
 (> nu1 0.0))
(assert
 (> nv1 0.0))
(assert
 (>= tu 0.0))
(assert
 (>= tv 0.0))
(assert
 (let ((?x492 (* alpha nu1)))
 (<= tu ?x492)))
(assert
 (let ((?x494 (* alpha nv1)))
 (<= tv ?x494)))
(assert
 (= nu (- nu1 tu)))
(assert
 (= nv (- nv1 tv)))
(assert
 (let ((?x515 (* tu tv)))
 (let ((?x514 (* ip ip)))
 (<= ?x514 ?x515))))
(assert
 (> (* (* (* ip ip) (- 1.0 alpha)) (- 1.0 alpha)) (* (* (* alpha alpha) nu) nv)))
(check-sat)
