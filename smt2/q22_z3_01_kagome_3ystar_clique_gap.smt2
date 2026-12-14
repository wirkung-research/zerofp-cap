; Q22-Z3-1: Undecorated 2D Kagome 3-Y-Star clique global gap
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun HY () Real)
(declare-fun nonov () Real)
(declare-fun gY () Real)
(declare-fun g3 () Real)
(declare-fun sumKd2 () Real)
(declare-fun E_kag () Real)
(assert
 (> HY 0.0))
(assert
 (>= nonov 0.0))
(assert
 (> gY 0.0))
(assert
 (< (/ 2.0 3.0) g3))
(assert
 (= (+ (* HY HY) (* 2.0 HY)) (+ sumKd2 nonov)))
(assert
 (>= sumKd2 (* g3 (* 3.0 HY))))
(assert
 (let ((?x659 (* 3.0 E_kag)))
 (>= ?x659 (* gY HY))))
(assert
 (< E_kag (* gY (- g3 (/ 2.0 3.0)))))
(check-sat)
