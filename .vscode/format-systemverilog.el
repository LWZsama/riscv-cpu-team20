;;; format-systemverilog.el --- Format stdin for VS Code -*- lexical-binding: t; -*-

;; Requires GNU Emacs (macOS: brew install emacs).
;; Custom Local Formatters passes the editor's tab size and insertSpaces setting.
;; Use the standard Verilog mode to keep handwritten expression line breaks.
;; This tool is fully developed by AI (OpenAI GPT-6.1 Sol)

(require 'verilog-mode)
(require 'align)
(require 'rx)

(defun sv-format-opaque-line-p ()
  "Whether indentation would change a comment or a continued string."
  (save-excursion
    (back-to-indentation)
    (let ((state (syntax-ppss)))
      (or (nth 3 state) (nth 4 state) (looking-at "//\\|/\\*")))))

(defconst sv-format-lint-toggle-re
  (rx-let ((block-space (any " \t\r\n"))
           (toggle (or "lint_off" "lint_on"))
           (code (+ (any "A-Za-z0-9_")))
           (warning (or code (seq "\"" code "\""))))
    (rx (or (seq "//" (* blank) "verilator" (+ blank) toggle (+ blank) warning)
            (seq "/*" (* block-space) "verilator" (+ block-space)
                 toggle (+ block-space) warning (* block-space) "*/"))
        (* blank) (optional "\r") line-end)))

(defun sv-format-lint-toggle-end ()
  "Return the next line position after a standalone Verilator lint toggle."
  (save-excursion
    (back-to-indentation)
    (let ((case-fold-search nil))
      (when (and (looking-at sv-format-lint-toggle-re)
                 (not (save-match-data (nth 8 (syntax-ppss)))))
        (goto-char (match-end 0))
        (line-beginning-position 2)))))

(defun sv-format-forward-alignment-group (matches-line)
  "Move past lines accepted by MATCHES-LINE and any lint toggles between them."
  (let ((end (point))
        matched lint-end)
    (while (and (not (eobp))
                (or (setq matched (funcall matches-line))
                    (setq lint-end (sv-format-lint-toggle-end))))
      (if matched
          (progn
            (forward-line 1)
            (setq end (point)))
        (goto-char lint-end)))
    (goto-char end)))

(defun sv-format-logical-continuation-column (open)
  "Find the first operand of a wrapped logical expression in an assign statement."
  (save-excursion
    (let ((line (line-beginning-position))
          (starts-with-paren (eq (char-after) ?\())
          (logical-op (rx (or "&&" "||"))))
      (when (and (not (eolp))
                 (or (null open) (eq (char-after open) ?\())
                 (or (looking-at-p logical-op)
                     (save-excursion
                       (verilog-backward-syntactic-ws)
                       (and (>= (- (point) (point-min)) 2)
                            (progn (backward-char 2) (looking-at-p logical-op))))))
        (verilog-beg-of-statement)
        (when (and (< (point) line) (looking-at-p "assign\\_>"))
          (let ((anchor (and open (1+ open))))
            (when anchor (goto-char anchor))
            ;; A comma starts another net assignment or another argument.
            (while (verilog-re-search-forward "[,=]" line t)
              (when (and (eq open (nth 1 (syntax-ppss)))
                         (not (verilog-in-escaped-name-p)))
                (cond ((eq (char-before) ?,) (setq anchor (and open (point))))
                      ((null anchor) (setq anchor (point))))))
            (when anchor
              (goto-char anchor)
              (verilog-forward-syntactic-ws)
              ;; Sibling groups line up at their opening parentheses.
              (while (and (not starts-with-paren) (eq (char-after) ?\())
                (forward-char)
                (verilog-forward-syntactic-ws))
              (when (< (point) line) (current-column)))))))))

(defun sv-format-indent-line ()
  "Indent code while preserving comments and handwritten expression line breaks."
  (unless (sv-format-opaque-line-p)
    (save-excursion
      (back-to-indentation)
      (let* ((open (nth 1 (syntax-ppss)))
             (column (sv-format-logical-continuation-column open)))
        (cond
         (column (indent-line-to column))
         ((and open (eq (char-after open) ?\{)
               (eq (car (verilog-calculate-indent)) 'cparenexp)
               (not (verilog-in-coverage-p))
               (not (verilog-in-struct-nested-p)))
          (indent-line-to
           (+ (save-excursion (goto-char open) (current-indentation))
              (if (eq (char-after) ?\}) 0 verilog-indent-level))))
         (t (verilog-indent-line)))))))

(defun sv-format-declaration-group-key ()
  "Return the declaration kind and indentation at point, or nil."
  (save-excursion
    (back-to-indentation)
    (when (and (not (eolp))
               (not (sv-format-opaque-line-p))
               (not (verilog-in-directive-p))
               (verilog-looking-at-decl-to-align))
      (list (current-indentation)
            (cond ((looking-at "\\(?:localparam\\|parameter\\)\\_>") 'parameter)
                  ((looking-at "\\(?:input\\|output\\|inout\\|ref\\)\\_>") 'port)
                  (t 'variable))))))

(defun sv-format-align-columns (markers &optional to-tab-stop)
  "Align tokens at MARKERS, using the next tab stop if TO-TAB-STOP is non-nil."
  (when markers
    (let ((column 0))
      (dolist (marker markers)
        (goto-char marker)
        (delete-horizontal-space)
        (setq column (max column (current-column))))
      (setq column (if to-tab-stop (indent-next-tab-stop column) (1+ column)))
      (dolist (marker markers)
        (goto-char marker)
        (indent-to column)))))

(defconst sv-format-connection-re
  (rx line-start (* blank) "." (any "A-Za-z_$") (* (any "A-Za-z0-9_$")) (* blank) "("))

(defun sv-format-next-connection (end parent)
  "Find the next sibling opening parenthesis after a connection ending at END."
  (save-excursion
    (goto-char end)
    (forward-line 1)
    (let (lint-end)
      (while (and (not (eobp)) (setq lint-end (sv-format-lint-toggle-end)))
        (goto-char lint-end)))
    (when (and (not (eobp)) (equal parent (nth 1 (syntax-ppss)))
               (not (verilog-in-comment-or-string-p))
               (not (verilog-in-directive-p))
               (looking-at sv-format-connection-re))
      (1- (match-end 0)))))

(defun sv-format-indent-connection-body (open end)
  "Align direct continuations with OPEN and indent nested expressions normally."
  (goto-char open)
  (let ((column (current-column)))
    (forward-line 1)
    (while (< (point) end)
      (back-to-indentation)
      (unless (or (looking-at-p (rx (optional "\r") line-end))
                  (sv-format-opaque-line-p) (verilog-in-directive-p))
        (if (and (equal (nth 1 (syntax-ppss)) (marker-position open))
                 (not (eq (char-after) ?\))))
            (indent-line-to column)
          (sv-format-indent-line)))
      (forward-line 1))))

(defun sv-format-align-named-connections ()
  "Align sibling connections, then indent wrapped arguments at their final columns."
  (save-excursion
    (goto-char (point-min))
    (let ((pending (make-hash-table :test 'eql))
          (parse-sexp-ignore-comments t)
          groups wrapped)
      (while (re-search-forward sv-format-connection-re nil t)
        (unless (or (verilog-in-comment-or-string-p) (verilog-in-directive-p))
          ;; Key each unfinished group by its next sibling, skipping its argument.
          (let* ((open (1- (point)))
                 (line-end (line-end-position))
                 (parent (nth 1 (save-excursion (syntax-ppss open))))
                 (marker (copy-marker open t))
                 (group (cons marker (gethash open pending)))
                 (end (condition-case nil (scan-sexps open 1) (scan-error nil)))
                 (next (and end (sv-format-next-connection end parent))))
            (if next (puthash next group pending) (push group groups))
            (when (and end (> end line-end)
                       (save-excursion
                         (verilog-forward-syntactic-ws)
                         (< (point) line-end)))
              (push (cons marker (copy-marker end)) wrapped)))))
      (dolist (group groups)
        (sv-format-align-columns group indent-tabs-mode))
      (dolist (bounds (nreverse wrapped))
        (sv-format-indent-connection-body (car bounds) (cdr bounds))))))

(defun sv-format-public-flat-rd-markers (start end)
  "Find the first inline public_flat_rd metacomment on each declaration in a group."
  (save-excursion
    (goto-char start)
    (let ((case-fold-search nil)
          markers)
      (while (re-search-forward (rx "/*" (* blank) "verilator" (+ blank)
                                    "public_flat_rd" (* blank) "*/") end t)
        (let ((position (match-beginning 0)))
          (when (and (equal position (nth 8 (save-excursion (syntax-ppss (+ position 2)))))
                     (not (save-excursion
                            (goto-char (1+ position))
                            (verilog-in-escaped-name-p))))
            (push (copy-marker position t) markers)
            (forward-line 1))))
      markers)))

(defun sv-format-align-parameter-initializers (start end)
  "Align initializer operators in the parameter declaration group from START to END."
  (save-excursion
    (goto-char start)
    (let (initializers)
      (while (< (point) end)
        (let ((limit (line-end-position))
              (depth (car (syntax-ppss)))
              delimiter)
          ;; Skip nested expressions and stop before a separator or escaped name.
          (while (and (not delimiter)
                      (re-search-forward (rx (any "=,;)]}\\")) limit t))
            (let* ((position (match-beginning 0))
                   (state (save-excursion (syntax-ppss position))))
              (when (and (not (nth 8 state))
                         (or (= depth (car state))
                             (eq (char-after position) ?\\)))
                (setq delimiter position))))
          (when (and delimiter (eq (char-after delimiter) ?=))
            (push (copy-marker delimiter t) initializers)))
        (forward-line 1))
      (when (cdr initializers)
        (sv-format-align-columns initializers))
      (mapc (lambda (marker) (set-marker marker nil)) initializers))))

(defconst sv-format-identifier-re
  (rx (any "A-Za-z_") (* (any "A-Za-z0-9_$"))))

(defun sv-format-assignment-position ()
  "Return the position of the = or <= operator in a standalone single-line assignment."
  (save-excursion
    (back-to-indentation)
    (let ((start (point))
          (limit (line-end-position))
          (state (syntax-ppss)))
      (when (and (zerop (car state))
                 (not (nth 8 state))
                 ;; A line after a continuation may be part of a macro body.
                 (not (eq (char-before (1- (line-beginning-position))) ?\\))
                 (or (looking-at sv-format-identifier-re)
                     (eq (char-after) ?\{)))
        (when (looking-at sv-format-identifier-re)
          (goto-char (match-end 0)))
        ;; Skip balanced selections and concatenations before looking for the operator.
        (while (progn
                 (skip-chars-forward " \t" limit)
                 (cond
                  ((memq (char-after) '(?\[ ?\{))
                   (let* ((parse-sexp-ignore-comments t)
                          (end (ignore-errors (scan-sexps (point) 1))))
                     (goto-char (min limit (or end limit)))))
                  ((looking-at (concat (rx (or "." "::") (* blank)) sv-format-identifier-re))
                   (goto-char (match-end 0))))))
        (let ((operator (point))
              (operator-state (syntax-ppss)))
          (when (and (looking-at (rx (optional "<") "=" (not (any "=\n"))))
                     (zerop (car operator-state))
                     (not (nth 8 operator-state))
                     (not (save-excursion (search-backward "\\" start t)))
                     (verilog-re-search-forward ";" limit t))
            (let ((statement-end (point)))
              (goto-char limit)
              (verilog-backward-syntactic-ws)
              (when (and (= (point) statement-end)
                         (zerop (car (syntax-ppss))))
                operator))))))))

(defun sv-format-align-assignments ()
  "Align groups of assignments that share an operator and indentation."
  (save-excursion
    (goto-char (point-min))
    (while (not (eobp))
      (let ((operator (sv-format-assignment-position)))
        (if (not operator)
            (forward-line 1)
          (let ((indentation (current-indentation))
                (operator-character (char-after operator))
                (operators (list (copy-marker operator t))))
            (forward-line 1)
            (sv-format-forward-alignment-group
             (lambda ()
               (when (and (= indentation (current-indentation))
                          (setq operator (sv-format-assignment-position))
                          (eq operator-character (char-after operator)))
                 (push (copy-marker operator t) operators))))
            (when (cdr operators)
              (save-excursion
                (sv-format-align-columns operators)))
            (mapc (lambda (marker) (set-marker marker nil)) operators)))))))

(let* ((width (max 1 (string-to-number (or (pop command-line-args-left) "4"))))
       (spaces (not (equal (pop command-line-args-left) "false")))
       public-flat-rd-groups
       (inhibit-message t)
       (message-log-max nil)
       (coding-system-for-read 'utf-8-unix)
       (coding-system-for-write 'utf-8-unix))
  (with-temp-buffer
    (insert-file-contents "/dev/stdin")
    (verilog-mode)
    (setq-local indent-tabs-mode (not spaces)
                tab-width width
                verilog-indent-level width
                verilog-indent-level-module width
                verilog-indent-level-declaration width
                verilog-indent-level-behavioral width
                verilog-indent-level-directive 0
                verilog-cexp-indent width
                verilog-case-indent width
                verilog-indent-lists nil
                verilog-auto-lineup nil
                verilog-auto-newline nil
                verilog-auto-endcomments nil
                verilog-align-decl-expr-comments nil
                indent-region-function nil
                indent-line-function #'sv-format-indent-line)
    (indent-region (point-min) (point-max))

    ;; Bound native alignment to adjacent declarations of the same kind.
    ;; Blank lines, other comments, and parameter/variable changes split the groups.
    (save-excursion
      (goto-char (point-min))
      (while (not (eobp))
        (let ((key (sv-format-declaration-group-key)))
          (if (not key)
              (forward-line 1)
            (let ((start (line-beginning-position)))
              (forward-line 1)
              (sv-format-forward-alignment-group
               (lambda () (equal key (sv-format-declaration-group-key))))
              (let ((end (copy-marker (point)))
                    (transient-mark-mode t))
                (push-mark start t t)
                (verilog-pretty-declarations t)
                (deactivate-mark)
                (when (eq (cadr key) 'parameter)
                  (sv-format-align-parameter-initializers start end))
                (let ((markers (sv-format-public-flat-rd-markers start end)))
                  (when (cdr markers)
                    (push markers public-flat-rd-groups)))
                (goto-char end)
                (set-marker end nil)))))))

    ;; Keep direction, data type, packed dimensions, and name in separate columns.
    ;; Verilog mode supplies declaration boundaries; no expressions are rewritten.
    (save-excursion
      (goto-char (point-min))
      (let ((port "^[[:blank:]]*\\(?:input\\|output\\|inout\\|ref\\)\\_>\\([[:blank:]]*\\)"))
        (while (re-search-forward port nil t)
          (unless (or (verilog-in-comment-or-string-p)
                      (verilog-in-directive-p))
            (beginning-of-line)
            (let ((start (point)) dimensions names)
              (forward-line 1)
              (sv-format-forward-alignment-group
               (lambda ()
                 (and (looking-at port)
                      (not (verilog-in-comment-or-string-p))
                      (not (verilog-in-directive-p)))))
              (let ((end (copy-marker (point))))
                (align-regexp start end port 1 1 nil)
                (goto-char start)
                (while (< (point) end)
                  (back-to-indentation)
                  (when (and (verilog-looking-at-decl-to-align)
                             (looking-at (verilog-get-declaration-re)))
                    (let ((name (copy-marker (match-end 0) t)))
                      (push name names)
                      (when (verilog-re-search-forward "\\[" name t)
                        (push (copy-marker (match-beginning 0) t) dimensions))))
                  (forward-line 1))
                (sv-format-align-columns dimensions)
                (sv-format-align-columns names)
                (mapc (lambda (marker) (set-marker marker nil))
                      (append dimensions names))
                (goto-char end)
                (set-marker end nil)))))))

    (sv-format-align-named-connections)
    (sv-format-align-assignments)
    ;; Port formatting can move signal names, so align their annotations last.
    (dolist (markers public-flat-rd-groups)
      (sv-format-align-columns markers))
    (princ (buffer-string))))
