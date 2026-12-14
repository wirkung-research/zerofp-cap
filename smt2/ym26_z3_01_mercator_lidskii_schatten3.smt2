; YM26-Z3-1: Mercator-Lidskii Schatten-3 determinant remainder
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun r () Real)
(declare-fun u () Real)
(assert
 (>= r 0.0))
(assert
 (>= (/ 4.0 5.0) r))
(assert
 (>= u 0.0))
(assert
 (<= u r))
(assert
 (let ((?x854 (* (* u u) u)))
(let ((?x857 (/ ?x854 (* 6.0 (- 1.0 r)))))
(or (> (+ (/ ?x854 6.0) (* u ?x857)) ?x857) (< ?x857 0.0)))))
(check-sat)
