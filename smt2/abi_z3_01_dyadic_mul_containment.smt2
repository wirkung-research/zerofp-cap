; ABI-Z3-1: Outward-rounded DyadicBall multiplication containment
; Author: David Tom Foss / Wirkung Inc. | License: PolyForm-Noncommercial-1.0.0
(set-info :status unsat)
; benchmark generated from python API
(set-info :status unknown)
(declare-fun scale () Int)
(declare-fun ra () Int)
(declare-fun rb () Int)
(declare-fun da () Int)
(declare-fun db () Int)
(declare-fun rem () Int)
(declare-fun m_out () Int)
(declare-fun mb () Int)
(declare-fun ma () Int)
(declare-fun r_out () Int)
(assert
 (>= scale 1))
(assert
 (>= ra 0))
(assert
 (>= rb 0))
(assert
 (>= da (- ra)))
(assert
 (<= da ra))
(assert
 (>= db (- rb)))
(assert
 (<= db rb))
(assert
 (let ((?x67 (* ma mb)))
 (= ?x67 (+ (* m_out scale) rem))))
(assert
 (>= rem 0))
(assert
 (< rem scale))
(assert
 (let ((?x25 (* ra rb)))
 (let ((?x24 (+ (* (ite (>= ma 0) ma (- ma)) rb) (* (ite (>= mb 0) mb (- mb)) ra))))
 (let ((?x26 (+ ?x24 ?x25)))
 (let ((?x83 (* r_out scale)))
 (>= ?x83 (+ rem ?x26)))))))
(assert
 (>= r_out 0))
(assert
 (or (< (* (+ ma da) (+ mb db)) (* (- m_out r_out) scale)) (> (* (+ ma da) (+ mb db)) (* (+ m_out r_out) scale))))
(check-sat)
