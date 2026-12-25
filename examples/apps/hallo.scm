;; JScheme: danach fragt es nach eigenen Ausdruecken, (exit) beendet es
(define (fak n) (if (= n 0) 1 (* n (fak (- n 1)))))
(display "Hallo aus Scheme! 10! = ")
(display (fak 10))
(newline)
