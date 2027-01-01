"""Triangle normals, plane equations and the planar shadow matrix.

A frozen copy of ``find_normal`` and ``plane_equation`` from ``mathutils.py``
in ``github.com/billsix/modelviewprojection``; the demos use no other function
from that module. The copy keeps this repository independent of the course
repository. The vectors are ``gacalc.g3.Vector`` from
``github.com/billsix/geometricalgebra``.

``make_planar_shadow_matrix`` is the port's own.

The first two use counter-clockwise winding, matching OpenGL's ``GL_CCW``
front face.
"""

import typing
from collections.abc import Sequence

import gacalc.g3 as g3
import numpy as np


def find_normal(p1: g3.Vector, p2: g3.Vector, p3: g3.Vector) -> g3.Vector:
    """Return the surface normal of the triangle ``(p1, p2, p3)``.

    The result is the cross product of the two edge vectors, so its length is
    twice the triangle's area; normalize it for a unit normal.

    Args:
        p1: First vertex.
        p2: Second vertex.
        p3: Third vertex.

    Returns:
        The unnormalized normal, pointing out of a counter-clockwise face.
    """
    return (p2 - p1).cross(p3 - p1)


def plane_equation(
    p1: g3.Vector,
    p2: g3.Vector,
    p3: g3.Vector,
) -> typing.Tuple[g3.Vector, float]:
    """Return the plane through three points as ``(normal, d)``.

    Every point ``P`` on the plane satisfies ``normal . P + d == 0``. The
    normal is a unit vector and ``d`` is the negated signed distance from the
    origin along it.

    Args:
        p1: First point, wound counter-clockwise with the other two.
        p2: Second point.
        p3: Third point.

    Returns:
        The unit normal and the offset ``d``.
    """
    n: g3.Vector = find_normal(p1, p2, p3)
    inv_len: float = 1.0 / float(abs(n))
    n_unit: g3.Vector = g3.Vector(
        coeff_e_1=float(n.coeff_e_1) * inv_len,
        coeff_e_2=float(n.coeff_e_2) * inv_len,
        coeff_e_3=float(n.coeff_e_3) * inv_len,
    )
    d: float = float(-n_unit.dot(p1).scalar_part())
    return (n_unit, d)


def make_planar_shadow_matrix(
    plane_normal: g3.Vector,
    plane_d: float,
    light_pos: Sequence[float],
) -> np.ndarray:
    """Return the matrix that flattens geometry onto a plane, away from a light.

    It is ``m3dMakePlanarShadowMatrix`` of the C++. The matrix has rank 3, so
    it has no inverse: a transform that is not an edge of a Cayley graph.

    The last entry is the ``w`` of every transformed vertex. OpenGL clips a
    vertex with a negative ``w`` before it divides by it, and the shadow
    disappears, so the whole matrix is negated when that entry is not positive.
    Both signs stand for the same points.
    ``tasks/archive/2026/05/26/notes-planar-shadow-w-clipping.md`` in
    ``github.com/billsix/modelviewprojection`` has the details.

    Args:
        plane_normal: The plane's normal, from ``plane_equation``.
        plane_d: The plane's offset, from ``plane_equation``.
        light_pos: The light's position; only its first three numbers count.

    Returns:
        The 16 entries in column-major order, for ``glMultMatrixf``.
    """
    a: float = plane_normal.coeff_e_1
    b: float = plane_normal.coeff_e_2
    c: float = plane_normal.coeff_e_3
    d: float = plane_d
    dx: float = -light_pos[0]
    dy: float = -light_pos[1]
    dz: float = -light_pos[2]
    sign: float = 1.0 if (a * dx + b * dy + c * dz) > 0.0 else -1.0
    return np.array(
        [
            # column 0
            sign * (b * dy + c * dz),
            sign * -a * dy,
            sign * -a * dz,
            0.0,
            # column 1
            sign * -b * dx,
            sign * (a * dx + c * dz),
            sign * -b * dz,
            0.0,
            # column 2
            sign * -c * dx,
            sign * -c * dy,
            sign * (a * dx + b * dy),
            0.0,
            # column 3
            sign * -d * dx,
            sign * -d * dy,
            sign * -d * dz,
            sign * (a * dx + b * dy + c * dz),
        ],
        dtype=np.float32,
    )
