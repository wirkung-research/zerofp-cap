; YM25-Z3-2: All-Simple-G Bianchi-Halo CMI Proof
; YM25 Standalone CMI All-Simple-G & Bianchi-Halo SMT-LIB 2.6 Proof
; benchmark generated from python API
(set-info :status unknown)
(declare-fun t0_s () Real)
(declare-fun t5_s () Real)
(declare-fun t4_s () Real)
(declare-fun t3_s () Real)
(declare-fun t2_s () Real)
(declare-fun t1_s () Real)
(assert
 (>= t0_s 0.0))
(assert
 (>= (+ (+ (+ (+ t1_s t2_s) t3_s) t4_s) t5_s) t0_s))
(assert
 (let ((?x667 (* t5_s t5_s)))
(let ((?x665 (* t4_s t4_s)))
(let ((?x666 (+ (+ (+ (* t1_s t1_s) (* t2_s t2_s)) (* t3_s t3_s)) ?x665)))
(< (+ ?x666 ?x667) (* (* (/ 1.0 5.0) t0_s) t0_s))))))
(check-sat)

