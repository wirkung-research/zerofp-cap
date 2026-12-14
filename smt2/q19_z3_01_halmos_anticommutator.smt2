; Q19-Z3-1: Sharp Halmos two-projector anticommutator positivity
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun eps () Real)
(declare-fun c () Real)
(declare-fun s () Real)
(assert
 (>= eps 0.0))
(assert
 (< eps 1.0))
(assert
 (>= c (- eps)))
(assert
 (<= c eps))
(assert
 (= (+ (* s s) (* c c)) 1.0))
(assert
 (let ((?x271 (* (* (- c) s) (+ 1.0 eps))))
(let ((?x277 (+ (* (* 2.0 c) c) (* eps (+ 1.0 (* c c))))))
(let ((?x267 (* (* eps s) s)))
(or (< (+ ?x267 ?x277) 0.0) (< (- (* ?x267 ?x277) (* ?x271 ?x271)) 0.0))))))
(check-sat)
