; YM27-Z3-1: Exact nonlinear Frechet-Lipschitz contraction kappa_Lip < 1/2
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun q_A () Real)
(declare-fun kappa_Lip () Real)
(assert
 (>= q_A 0.0))
(assert
 (>= (/ 3.0 400.0) q_A))
(assert
 (let ((?x901 (/ (* (* (/ 27.0 4.0) q_A) (- 2.0 q_A)) (* (- 1.0 q_A) (- 1.0 q_A)))))
 (= kappa_Lip (+ (/ 19.0 48.0) ?x901))))
(assert
 (<= (/ 1.0 2.0) kappa_Lip))
(check-sat)
