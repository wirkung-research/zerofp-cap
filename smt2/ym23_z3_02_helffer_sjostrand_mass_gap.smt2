; YM23-Z3-2: All-N Helffer-Sjostrand Combes-Thomas mass gap
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun N2 () Real)
(declare-fun b2 () Real)
(declare-fun ch () Real)
(assert
 (>= N2 2.0))
(assert
 (> b2 0.0))
(assert
 (< b2 (/ (* N2 N2) 40.0)))
(assert
 (= ch (/ (- (* N2 N2) (* 36.0 b2)) (* 4.0 b2))))
(assert
 (let (($x780 (and (distinct (* (/ (* 2.0 b2) N2) (- ch 1.0)) (- (/ N2 2.0) (/ (* 20.0 b2) N2))) true)))
(let (($x770 (<= ch 1.0)))
(or $x770 $x780))))
(check-sat)
