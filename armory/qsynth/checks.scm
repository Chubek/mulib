(load "qsynth/qsynth.scm")
(load "qsynth/backends.scm")

(define (script-main arguments)
  (let* ((compile-word
          (qs-make-compiler
           (qs-prepare-language
            '(language
               (primitive add +)
               (primitive sub -)
               (primitive mul *)
               (primitive same =)
               (form (twice x) (add x x))
               (form (offset x) (let ((y 3)) (twice (add x y))))))))
         (source '(program (unit count)
                    (let ((y unit) (unit count))
                      (if (same unit 10)
                          (sub (offset y) unit)
                          (mul y unit)))))
         (generic (qs-bytecode (compile-word source '())))
         (residual (qs-bytecode (compile-word source '((count 10))))))
    (define (expect result expected)
      (qs-require (equal? result expected) "expected ~S, got ~S" expected result))

    (define (reject thunk)
      (qs-require (catch 'qsynth (lambda () (thunk) #f) (lambda args #t))
                  "expected a qsynth error"))

    (for-each
     (lambda (unit)
       (expect (qs-run residual (list unit)) (modulo (- (* 2 (+ unit 3)) 10) 65536))
       (expect (qs-run generic (list unit 10)) (qs-run residual (list unit))))
     '(0 1 5 32768 65535))
    (expect (qs-run generic '(65535 65535)) 1)
    (expect (qs-run (qs-bytecode (compile-word source '((unit 5) (count 10)))) '()) 6)
    (expect (compile-word '(program (x) (if x 2 3)) '((x 0))) '(() 1 (lit 3)))
    (reject (lambda () (compile-word '(program () (if 0 missing 7)) '())))
    (reject (lambda () (compile-word '(program (x) (twice x x)) '())))
    (reject (lambda () (compile-word '(program (x) x) '((x 1) (x 2)))))
    (reject (lambda () (qs-run generic '(7 65536))))
    (reject (lambda ()
              (qs-prepare-language '(language (form (loop x) (loop x))))))
    0))
