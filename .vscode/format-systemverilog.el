;;; format-systemverilog.el --- Format stdin for VS Code -*- lexical-binding: t; -*-

;; Requires GNU Emacs (macOS: brew install emacs).
;; Custom Local Formatters passes the editor's tab size and insertSpaces setting.
;; Use the standard Verilog mode to keep handwritten expression line breaks.
(require 'verilog-mode)
(require 'align)
(require 'rx)

(defun sv-format-opaque-line-p ()
  "Whether indentation would change a comment or a continued string."
  (save-excursion
    (back-to-indentation)
    (let ((state (syntax-ppss)))
      (or (nth 3 state) (nth 4 state) (looking-at "//\\|/\\*")))))

(defun sv-format-indent-line ()
  "Indent code, preserving comments and using block indentation for braces."
  (unless (sv-format-opaque-line-p)
    (save-excursion
      (back-to-indentation)
      (let ((open (nth 1 (syntax-ppss))))
        (if (and open (eq (char-after open) ?\{)
                 (eq (car (verilog-calculate-indent)) 'cparenexp)
                 (not (verilog-in-coverage-p))
                 (not (verilog-in-struct-nested-p)))
            (indent-line-to
             (+ (save-excursion (goto-char open) (current-indentation))
                (if (eq (char-after) ?\}) 0 verilog-indent-level)))
          (verilog-indent-line))))))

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

(defun sv-format-align-columns (markers)
  "Align the tokens at MARKERS, changing only preceding horizontal space."
  (when markers
    (let ((column 0))
      (dolist (marker markers)
        (goto-char marker)
        (delete-horizontal-space)
        (setq column (max column (current-column))))
      (dolist (marker markers)
        (goto-char marker)
        (indent-to (1+ column))))))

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

(let* ((width (max 1 (string-to-number (or (pop command-line-args-left) "4"))))
       (spaces (not (equal (pop command-line-args-left) "false")))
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
    ;; Blank lines, comments, and parameter/variable changes split the groups.
    (save-excursion
      (goto-char (point-min))
      (while (not (eobp))
        (let ((key (sv-format-declaration-group-key)))
          (if (not key)
              (forward-line 1)
            (let ((start (line-beginning-position)))
              (forward-line 1)
              (while (and (not (eobp))
                          (equal key (sv-format-declaration-group-key)))
                (forward-line 1))
              (let ((end (copy-marker (point)))
                    (transient-mark-mode t))
                (push-mark start t t)
                (verilog-pretty-declarations t)
                (deactivate-mark)
                (when (eq (cadr key) 'parameter)
                  (sv-format-align-parameter-initializers start end))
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
              (while (and (looking-at port)
                          (not (verilog-in-comment-or-string-p))
                          (not (verilog-in-directive-p)))
                (forward-line 1))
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

    ;; Align adjacent named port/parameter connections using Emacs's align API.
    (save-excursion
      (goto-char (point-min))
      (let ((connection "^[[:blank:]]*\\.[A-Za-z_$][A-Za-z0-9_$]*\\([[:blank:]]*\\)("))
        (while (re-search-forward connection nil t)
          (unless (or (verilog-in-comment-or-string-p)
                      (verilog-in-directive-p))
            (beginning-of-line)
            (let ((start (point)))
              (forward-line 1)
              (while (and (looking-at connection)
                          (not (verilog-in-comment-or-string-p))
                          (not (verilog-in-directive-p)))
                (forward-line 1))
              (let ((end (copy-marker (point))))
                (align-regexp start end connection 1 1 nil)
                (goto-char end)
                (set-marker end nil)))))))
    (princ (buffer-string))))
