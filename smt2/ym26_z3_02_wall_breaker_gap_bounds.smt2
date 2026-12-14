; YM26-Z3-2: Wall-Breaker Spectral Gap Bounds
; YM26 Standalone Column-A Wall-Breaker SMT-LIB 2.6 Proof
; benchmark generated from python API
(set-info :status unknown)
(declare-fun d1_s () Real)
(declare-fun db_s () Real)
(declare-fun gam_s () Real)
(assert
 (>= d1_s 2.0))
(assert
 (let ((?x1729 (* 2.0 d1_s)))
 (> db_s ?x1729)))
(assert
 (let ((?x1732 (/ 1.0 db_s)))
 (> gam_s ?x1732)))
(assert
 (let ((?x1729 (* 2.0 d1_s)))
 (let ((?x1733 (/ 1.0 ?x1729)))
 (< gam_s ?x1733))))
(assert
 (or (>= (- 1.0 (^ (* gam_s db_s) 2.0)) 0.0) (<= (- (/ 1.0 4.0) (^ (* gam_s d1_s) 2.0)) 0.0)))
(check-sat)

