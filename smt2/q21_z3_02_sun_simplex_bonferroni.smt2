; Q21-Z3-2: All-N SU(N) simplex Bonferroni-trace bound
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun N () Real)
(declare-fun m_phi () Real)
(declare-fun alpha_N () Real)
(declare-fun eps_N () Real)
(assert
 (>= N 3.0))
(assert
 (= m_phi (- N (/ (- N 1.0) N))))
(assert
 (let ((?x573 (/ 1.0 N)))
 (let ((?x575 (* ?x573 (/ 1.0 m_phi))))
 (= alpha_N ?x575))))
(assert
 (= eps_N (/ alpha_N (- 1.0 alpha_N))))
(assert
 (or (and (distinct m_phi (/ (+ (- (* N N) N) 1.0) N)) true) (<= (/ 1.0 2.0) alpha_N) (and (distinct eps_N (/ 1.0 (* N (- N 1.0)))) true) (>= eps_N (/ 1.0 N))))
(check-sat)
