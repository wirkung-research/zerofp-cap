; ABI-Z3-2: DyadicBall strictly_negative() soundness
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun r () Real)
(declare-fun m () Real)
(declare-fun x () Real)
(assert
 (>= r 0.0))
(assert
 (< m 0.0))
(assert
 (< r (- m)))
(assert
 (>= x (- m r)))
(assert
 (let ((?x143 (+ m r)))
 (<= x ?x143)))
(assert
 (>= x 0.0))
(check-sat)
