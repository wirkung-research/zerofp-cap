; YM25-Z3-1: Freudenthal-Tits exceptional subgroup branching h^vee and Casimirs
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(assert
 (let ((?x804 (+ 1.0 2.0)))
(let ((?x809 (+ (+ (+ (+ 7.0 2.0) ?x804) ?x804) ?x804)))
(let ((?x811 (+ ?x809 (* 2.0 (+ ?x804 ?x804)))))
(or (and (distinct (+ (+ 3.0 (/ 1.0 2.0)) (/ 1.0 2.0)) 4.0) true) (and (distinct (+ 7.0 2.0) 9.0) true) (and (distinct (+ (+ 7.0 2.0) ?x804) 12.0) true) (and (distinct ?x809 18.0) true) (and (distinct ?x811 30.0) true) (and (distinct (* (* 2.0 2.0) (+ (/ 1.0 2.0) (/ 1.0 2.0))) 4.0) true) (and (distinct (* (* 2.0 2.0) ?x804) 12.0) true) (and (distinct (/ 52.0 3.0) (* (* 2.0 (/ 26.0 9.0)) ?x804)) true) (and (distinct (/ 57.0 2.0) (* (* 2.0 (/ 19.0 8.0)) (+ ?x804 ?x804))) true) (and (distinct (* (* 2.0 1.0) ?x811) 60.0) true))))))
(check-sat)
