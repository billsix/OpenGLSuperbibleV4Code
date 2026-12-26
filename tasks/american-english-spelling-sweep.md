# Replace British English spellings with American English ones

**Completed:** 2026-12-26

**Source:** conversation, 2026-12-26

## What was done

The British spellings in this project's own prose were replaced with the American ones
of github.com/billsix/runClaudeInContainer
`tasks/reference/american-english-spelling.md`. The maintainer asked for the task in
every project and then for it to be done (William Emerison Six <billsix@gmail.com>,
2026-12-26).

- **Changed:** 10 files, 89 words. By top-level folder: tasks 83, tools 4, examples 2.
- **Most frequent:** colours 78, colour 2, uninitialised 1, towards 1, centre 1,
  watercolour 1, behaviour 1, analogue 1, relabelled 1, analyse 1, licence 1.
- **Searched:** `.`; left out: `contrib/imgui`, `examples/glut_shim/freeglut`,
  `examples/src/shared/glad`, `examples/src/shared/openexr-1.4.0-vsnet2003`,
  `examples/src/shared/openexr-mac`. The folders with a `.clang-format` that turns
  formatting off are third-party: `contrib/imgui`, `examples/glut_shim/freeglut`,
  `examples/src/shared/glad`, `examples/src/shared/openexr-1.4.0-vsnet2003`,
  `examples/src/shared/openexr-mac`. Never searched: `tasks/archive/`, `tasks/review/`,
  vendored Emacs packages, patches and license texts.

## What counts as prose

Markdown, reStructuredText and Org text outside code spans and code blocks, and the
comment lines of source files. A word was left alone when it touched a character that
joins the parts of a name, a path, a flag or a call, when it was in mixed case
(`wxColour`), or when it sat in a link or a slug.

## Left as it was

- **Identifiers and code** (open question 1, decided as recommended: prose only). Still
  spelled the British way in names and strings, most frequent first: `colours` (4),
  `tcolours` (2), `freeglut_exit_if_not_initialised` (1), `colour` (1), `behavioural`
  (1), `behaviour` (1). Renaming them is a change to the code, and for a published name
  a breaking one.
- **Docstrings and trailing comments.** Only whole comment lines were read.
- **Anchors.** A heading that changed has a new anchor; links to the old one were not
  looked for.

## Method and checks

- `tasks/adhoc/american-english-spelling-sweep/fix.py`, removed with this record's
  archive commit. Second run: no file changed.
- Changed Markdown: rewrapped with `mdformat`.
- Changed Python: all 1 compile. Other source files: every one has as many lines added
  as removed, comment lines only.
- **Not run:** this project's own format gate and tests. The change is words inside
  comments and documents, none longer than the word it replaced.
