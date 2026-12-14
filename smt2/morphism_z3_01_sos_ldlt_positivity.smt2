; Morphism Phi_{2->3}: Canonical 3x3 SPD LDL^T positivity
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun x_2 () Real)
(declare-fun x_1 () Real)
(declare-fun x_0 () Real)
(assert
 (or (and (distinct x_0 0.0) true) (and (distinct x_1 0.0) true) (and (distinct x_2 0.0) true)))
(assert
 (let ((?x1032 (* (/ 83.0 16.0) (^ x_2 2.0))))
 (let ((?x1023 (* 4.0 (^ (+ (+ x_0 (* (/ 1.0 2.0) x_1)) (* (/ 1.0 4.0) x_2)) 2.0))))
 (let ((?x1033 (+ (+ ?x1023 (* 4.0 (^ (+ x_1 (* (/ 3.0 8.0) x_2)) 2.0))) ?x1032)))
 (let ((?x1008 (+ (+ (* (* 4.0 x_0) x_0) (* (* 5.0 x_1) x_1)) (* (* 6.0 x_2) x_2))))
 (let ((?x1016 (+ (+ (+ ?x1008 (* (* 4.0 x_0) x_1)) (* (* 2.0 x_0) x_2)) (* (* 4.0 x_1) x_2))))
 (= ?x1016 ?x1033)))))))
(assert
 (let ((?x1008 (+ (+ (* (* 4.0 x_0) x_0) (* (* 5.0 x_1) x_1)) (* (* 6.0 x_2) x_2))))
(let ((?x1016 (+ (+ (+ ?x1008 (* (* 4.0 x_0) x_1)) (* (* 2.0 x_0) x_2)) (* (* 4.0 x_1) x_2))))
(<= ?x1016 0.0))))
(check-sat)
