import mss
import numpy as np

BORDER = 200

class ScreenCapturer:

    def __init__(self, top_count, bottom_count, left_count, right_count):
        self.top_count = top_count
        self.bottom_count = bottom_count
        self.left_count = left_count
        self.right_count = right_count

    def capture(self):
        with mss.mss() as sct:
            m = sct.monitors[1]
            W, H, L, T = m["width"], m["height"], m["left"], m["top"]

            regions = {
                "top":    {"left": L, "top": T, "width": W, "height": BORDER},
                "bottom": {"left": L, "top": T + H - BORDER, "width": W, "height": BORDER},
                "left":   {"left": L, "top": T, "width": BORDER, "height": H},
                "right":  {"left": L + W - BORDER, "top": T, "width": BORDER, "height": H},
            }

            frames = {
                k: np.asarray(sct.grab(v))[:, :, :3][..., ::-1]
                for k, v in regions.items()
            }

            colors = []
            colors += self._split_horizontal(frames["bottom"], self.bottom_count, reverse=True)
            colors += self._split_vertical(frames["right"], self.right_count, reverse=True)
            colors += self._split_horizontal(frames["top"], self.top_count, reverse=True)
            colors += self._split_vertical(frames["left"], self.left_count)

            return colors 

    def _split_horizontal(self, img, count, reverse=False):
        h, w, _ = img.shape
        step = w // count
        out = []

        for i in range(count):
            x1 = i * step
            x2 = w if i == count - 1 else (i + 1) * step
            seg = img[:, x1:x2]
            r, g, b = seg.mean(axis=(0, 1))
            out.append((int(r), int(g), int(b)))

        return out[::-1] if reverse else out

    def _split_vertical(self, img, count, reverse=False):
        h, w, _ = img.shape
        step = h // count
        out = []

        for i in range(count):
            y1 = i * step
            y2 = h if i == count - 1 else (i + 1) * step
            seg = img[y1:y2, :]
            r, g, b = seg.mean(axis=(0, 1))
            out.append((int(r), int(g), int(b)))

        return out[::-1] if reverse else out
