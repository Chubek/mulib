(load "qsynth/qsynth.scm")
(load "qsynth/backends.scm")

(define (qs-read-one path)
  (with-input-from-file
   path
   (lambda ()
     (let ((datum (read)))
       (qs-require (and (not (eof-object? datum)) (eof-object? (read)))
                   "expected exactly one datum in ~A" path)
       datum))))

(define (qs-print value)
  (write value)
  (newline))

(define (script-main arguments)
  (let ((argc (length arguments))
        (usage (string-append
                "usage: s7-run qsynth/cli.scm generate LANGUAGE\n"
                "   or: s7-run qsynth/cli.scm {residual|bytecode|c} COMPILER PROGRAM [STATIC]\n"
                "   or: s7-run qsynth/cli.scm run COMPILER PROGRAM STATIC INPUTS\n"
                "Use - for STATIC when there are no static bindings.")))
    (qs-require (pair? arguments) usage)
    (let ((command (string->symbol (car arguments))))
      (case command
        ((generate)
         (qs-require (= argc 2) usage)
         (qs-generate (qs-read-one (cadr arguments)) (current-output-port)))
        ((residual bytecode c run)
         (qs-require (if (eq? command 'run) (= argc 5) (<= 3 argc 4)) usage)
         (load (cadr arguments))
         (let* ((known (if (or (= argc 3) (string=? (cadddr arguments) "-"))
                           '()
                           (qs-read-one (cadddr arguments))))
                (program (qs-generated-compiler (qs-read-one (caddr arguments)) known)))
           (case command
             ((residual) (qs-print program))
             ((bytecode)
              (let ((bytecode (qs-bytecode program)))
                (qs-print (list (car bytecode) (cadr bytecode)
                                (vector->list (caddr bytecode))))))
             ((c) (qs-emit-c program (current-output-port)))
             ((run) (qs-print (qs-run (qs-bytecode program)
                                      (qs-read-one (list-ref arguments 4))))))))
        (else (qs-require #f usage)))))
  0)
