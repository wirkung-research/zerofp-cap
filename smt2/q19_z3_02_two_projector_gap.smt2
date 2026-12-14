; Q19-Z3-2: Two-projector spectral lower bound mu >= 1 - eps
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun eps2 () Real)
(declare-fun c2 () Real)
(declare-fun s2v () Real)
(declare-fun mu () Real)
(assert
 (>= eps2 0.0))
(assert
 (< eps2 1.0))
(assert
 (>= c2 (- eps2)))
(assert
 (<= c2 eps2))
(assert
 (= (+ (* s2v s2v) (* c2 c2)) 1.0))
(assert
 (= (+ (- (* mu mu) (* 2.0 mu)) (* s2v s2v)) 0.0))
(assert
 (< mu (- 1.0 eps2)))
(check-sat)
