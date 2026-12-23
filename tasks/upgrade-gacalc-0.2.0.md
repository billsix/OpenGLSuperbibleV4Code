# Upgrade gacalc to 0.2.0, and look through the Python for what should change with it

**Completed:** 2026-12-23, on branch `upgrade-gacalc-0.2.0`

**Created:** 2026-12-23 (William Emerison Six <billsix@gmail.com>)

gacalc went from 0.1.1 to 0.2.0 in `python/requirements.txt` and
`python/constraints.txt`; no other package moved. The changes are in
github.com/billsix/geometricalgebra `CHANGELOG.md`, "[0.2.0]".

**No Python had to change.** The port uses gacalc for vectors of numbers only: building
them, `cross`, `dot`, `abs` and the coefficients (`python/_geometry.py` and the demos
that call it). None of that changed. Nothing here has a symbolic coefficient, so
`G.from_real` is not needed, and nothing uses `to_matrix`, `Odd_3` or the comparisons
that now use a tolerance.

**Checks, in a new image:** all 105 modules import, the annotation checker passes, and
`find_normal` and `plane_equation` give the right normal and offset for a floor
triangle. Not checked: a demo on a real display.
