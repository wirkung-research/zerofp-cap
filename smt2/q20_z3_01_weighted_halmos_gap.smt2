; Q20-Z3-1: Weighted Halmos two-projector gap bound
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun a () Real)
(declare-fun b () Real)
(declare-fun c () Real)
(declare-fun delta () Real)
(declare-fun gw () Real)
(declare-fun lam () Real)
(assert
 (> a 0.0))
(assert
 (> b 0.0))
(assert
 (>= c 0.0))
(assert
 (<= c delta))
(assert
 (< delta 1.0))
(assert
 (> gw 0.0))
(assert
 (<= gw a))
(assert
 (<= gw b))
(assert
 (let ((?x423 (+ (- (* gw gw) (* (+ a b) gw)) (* (* a b) (- 1.0 (* delta delta))))))
 (>= ?x423 0.0)))
(assert
 (let ((?x449 (+ (- (* lam lam) (* (+ a b) lam)) (* (* a b) (- 1.0 (* c c))))))
 (= ?x449 0.0)))
(assert
 (< lam gw))
(check-sat)
