; YM27-Z3-2: Two-loop asymptotic-freedom integral-comparison telescoping step
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun u_phys () Real)
(declare-fun B_rg () Real)
(declare-fun j_step () Real)
(assert
 (> u_phys 0.0))
(assert
 (> B_rg 0.0))
(assert
 (>= j_step 1.0))
(assert
 (let ((?x947 (- (/ 1.0 (* B_rg (+ u_phys (* (- j_step 1.0) B_rg)))) (/ 1.0 (* B_rg (+ u_phys (* j_step B_rg)))))))
(let ((?x939 (/ 1.0 (* (+ u_phys (* j_step B_rg)) (+ u_phys (* j_step B_rg))))))
(> ?x939 ?x947))))
(check-sat)
