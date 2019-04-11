import colorsys
import math

import numpy as np
from PIL import Image

width = 1280
height = 720
steps = width


def main():
    print("start")

    rgb_left = [255, 0, 0]
    rgb_right = [0, 255, 255]

    rgb_gradient = linear_gradient(rgb_left, rgb_right, steps)
    hsv_gradient = linear_gradient(rgb_to_hsv(rgb_left), rgb_to_hsv(rgb_right), steps)

    array = np.zeros([height, width, 3], dtype=np.uint8)
    array[:, :100] = [255, 128, 0]
    array[:, 100:] = [0, 0, 255]

    middle = math.floor(height / 2)
    step = math.floor(width / steps)

    for i in range(steps):
        array[:middle, i * step:i * step + step] = rgb_gradient[i]
        array[middle:, i * step:i * step + step] = hsv_to_rgb(hsv_gradient[i])

    img = Image.fromarray(array)
    img.save('gradient.png')

    pass


def linear_gradient(c1, c2, steps):
    r1, g1, b1 = c1
    r2, g2, b2 = c2
    grad = []
    for i in range(steps):
        factor = i / (steps - 1)
        r = r2 * factor + r1 * (1 - factor)
        g = g2 * factor + g1 * (1 - factor)
        b = b2 * factor + b1 * (1 - factor)
        grad.append([r, g, b])
    return grad


def rgb_to_hsv(rgb1):
    return colorsys.rgb_to_hsv(rgb1[0], rgb1[1], rgb1[2])


def hsv_to_rgb(hsv):
    return colorsys.hsv_to_rgb(hsv[0], hsv[1], hsv[2])


if __name__ == "__main__": main()
