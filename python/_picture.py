"""Reads a picture file into what ``glTexImage2D`` and ``glDrawPixels`` take."""

import dataclasses

import imageio.v3 as iio
import numpy as np
import OpenGL.GL as GL
from OpenGL.constant import Constant


@dataclasses.dataclass(frozen=True)
class Picture:
    """The pixels of a picture, the bottom row first, as OpenGL reads them.

    Attributes:
        width: Pixels in a row.
        height: Number of rows.
        format: ``GL_RGB`` or ``GL_RGBA``.
        pixels: The bytes, an array of shape (height, width, 3 or 4).
    """

    width: int
    height: int
    format: Constant
    pixels: np.ndarray


def load_picture(path: str) -> Picture:
    """Read a picture file.

    Args:
        path: A file with 8 bits a channel, in color, with or without alpha.

    Returns:
        The picture, with its rows in OpenGL's order.

    Raises:
        FileNotFoundError: There is no such file.
        ValueError: The picture is not in color with 8 bits a channel.
    """
    top_down: np.ndarray = iio.imread(path)
    if top_down.dtype != np.uint8 or top_down.shape[2:] not in ((3,), (4,)):
        raise ValueError(f"{path} is not an 8-bit RGB or RGBA picture")
    return Picture(
        width=top_down.shape[1],
        height=top_down.shape[0],
        format=GL.GL_RGBA if top_down.shape[2] == 4 else GL.GL_RGB,
        pixels=np.ascontiguousarray(np.flipud(top_down)),
    )
