; YM23-Z3-1: All-N 4D SU(N) temporal-axial Bakry-Emery LSI
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun N () Real)
(declare-fun beta () Real)
(declare-fun lam () Real)
(assert
 (>= N 2.0))
(assert
 (> beta 0.0))
(assert
 (< beta (/ (* N N) 40.0)))
(assert
 (= lam (/ (* (* 2.0 N) N) beta)))
(assert
 (let (($x730 (<= lam 80.0)))
(or (<= (+ (/ N 2.0) (/ (* (- 20.0) beta) N)) 0.0) $x730)))
(check-sat)
