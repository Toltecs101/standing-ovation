"""Render the four-second bell insert for Standing Ovation.

From the project directory, run python shoot.py [start end [width]].
Indices are local to this shot. The end index is exclusive. Width sets the
internal ray tracing resolution before the image resolves to 1600 by 900.
Dependencies are g++ with OpenMP, the Linux Embree 4 shared library,
NumPy and OpenCV. This shot has no external assets.
"""

from pathlib import Path
import os, subprocess, sys
import cv2
import numpy as np

cv2.setNumThreads(1)


def develop(raw):
    """Apply depth-dependent lens blur before the filmic transfer curve."""
    img = raw[:, :, :3].astype("float32") * (8 / 65535)
    coc = raw[:, :, 3].astype("float32") * 0.001
    # Smooth the circle of confusion field at silhouette boundaries.
    coc = cv2.GaussianBlur(coc, (0, 0), 2.04)
    radii = (0.58, 1.16, 2.25, 4.48, 8.75, 15.0, 26.0, 46.0)
    prev = None
    for r in radii:
        if r < 4:
            b = cv2.GaussianBlur(img, (0, 0), r * 0.59)
        else:
            sc = 2 if r < 7 else 4 if r < 15 else 8
            small = cv2.resize(
                img, None, fx=1 / sc, fy=1 / sc, interpolation=cv2.INTER_AREA
            )
            l = int(np.ceil(r / sc))
            v, u = np.mgrid[-l : l + 1, -l : l + 1]
            disk = np.clip(0.50 + r / sc - np.sqrt(u * u + v * v), 0, 1).astype(
                "float32"
            )
            b = cv2.resize(
                cv2.filter2D(small, -1, disk / disk.sum()),
                img.shape[1::-1],
                interpolation=cv2.INTER_LINEAR,
            )
        if prev is None:
            out = b.copy()
        else:
            blend = np.clip((coc - last) / (r - last), 0, 1)
            out += (b - prev) * blend[:, :, None]
        prev = b
        last = r
    out = np.maximum(out * 0.72, 0)
    out = np.clip(
        (out * (2.51 * out + 0.03)) / (out * (2.43 * out + 0.59) + 0.14), 0, 1
    )
    out = out ** (1 / 2.2)
    return (255 * out).astype("uint8")


def run(start=0, end=96, width=2048):
    os.chdir(Path(__file__).resolve().parent)
    if not (0 <= start < end <= 96 and width >= 160 and width % 16 == 0):
        raise ValueError(
            "Expected 0 <= start < end <= 96 and a width divisible by 16, at least 160."
        )
    Path("frames").mkdir(exist_ok=True)
    if (
        not Path("bell").exists()
        or Path("bell.cpp").stat().st_mtime > Path("bell").stat().st_mtime
    ):
        subprocess.check_call(
            [
                "g++",
                "-Ofast",
                "-march=native",
                "-std=gnu++17",
                "-fopenmp",
                "bell.cpp",
                "-l:libembree4.so.4",
                "-o",
                "bell",
            ]
        )
    h = width * 9 // 16
    with subprocess.Popen(
        ["./bell", str(start), str(end), str(width)],
        stdout=subprocess.PIPE,
        env=dict(os.environ, OMP_NUM_THREADS="3"),
    ) as p:
        for i in range(start, end):
            frame = np.frombuffer(p.stdout.read(h * width * 8), "uint16").reshape(
                h, width, 4
            )
            bgr = develop(frame)
            if width != 1600:
                bgr = cv2.resize(
                    bgr,
                    (1600, 900),
                    interpolation=cv2.INTER_AREA if width > 1600 else cv2.INTER_CUBIC,
                )
            if not cv2.imwrite(
                "frames/%03d.jpg" % i, bgr, [cv2.IMWRITE_JPEG_QUALITY, 97]
            ):
                raise OSError("Failed to write frame %d" % i)
        if p.wait():
            raise RuntimeError("ray tracer failed")


if __name__ == "__main__":
    run(*map(int, sys.argv[1:]))
