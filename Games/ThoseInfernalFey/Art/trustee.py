"""Original faceted Trustee. Source coordinates in cm, +X forward and +Z up."""
from math import cos, sin, pi, sqrt
from pathlib import Path
import sys

TEAM = "TEAM00"
HIDE, BOOT, SEAM = "91522f", "462b26", "c98948"
BRASS, IRON, WOOD = "edb860", "83939c", "8e5133"
SKIN, BEARD, MOSS = "d68b62", "493c40", "6d783a"
GEM, LIGHT = "32e1cd", "b6fff4"


def add(a, b):
    return tuple(x+y for x, y in zip(a, b))


def mul(a, s):
    return tuple(x*s for x in a)


def cross(a, b):
    x, y, z = a
    i, j, k = b
    return y*k-z*j, z*i-x*k, x*j-y*i


def unit(a):
    return mul(a, 1/sqrt(sum(x*x for x in a)))


def face(out, color, a, b, c):
    # Bake broad overhead lighting so the model reads on the unlit Entry map.
    n = unit(cross(add(b, mul(a, -1)), add(c, mul(a, -1))))
    if color not in (TEAM, GEM, LIGHT, "ffb234"):
        light = .65 + .35*max(0, .48*n[0] + .32*n[1] + .82*n[2]) + .11*n[2]
        color = bytes(min(255, round(v*light*.58)) for v in bytes.fromhex(color)).hex()
    out.append((color, a, c, b))  # UE clockwise winding


def model():
    out = []

    def loft(color, rings, count=9, u=(1, 0, 0), v=(0, 1, 0)):
        rows = []
        for x, y, z, rx, ry in rings:
            rows.append([add((x, y, z), add(mul(u, rx*cos(i*2*pi/count)), mul(v, ry*sin(i*2*pi/count))))
                         for i in range(count)])
        for low, high in zip(rows, rows[1:]):
            for i in range(count):
                face(out, color, low[i-1], low[i], high[i])
                face(out, color, low[i-1], high[i], high[i-1])
        for i in range(2, count):
            face(out, color, rows[0][0], rows[0][i], rows[0][i-1])
            face(out, color, rows[-1][0], rows[-1][i-1], rows[-1][i])

    def oval(color, x, y, z, w, d, h, count=8):
        loft(color, [(x, y, z+h*t, w*r, d*r) for t, r in
                     ((-1, .32), (-.48, .88), (.18, 1), (.74, .72), (1, .28))], count)

    def bar(color, a, b, width, end=None, count=7):
        axis = unit(add(b, mul(a, -1)))
        u = unit(cross(axis, (0, 0, 1) if abs(axis[2]) < .95 else (1, 0, 0)))
        end = width if end is None else end
        loft(color, [(*a, width, width), (*b, end, end)], count, u, cross(axis, u))

    # Splayed boots, gaiters, apron and riveted belt.
    for s in (-1, 1):
        y = 22*s
        bar("61554a", (1, y, 14), (0, 16*s, 57), 10, 15)
        loft(BOOT, [(6,y,0,19,13), (6,y,6,20,14), (4,y,14,17,12), (0,y,21,11,11)])
        bar(SEAM, (0,y,16), (0,y,20), 13)
        for z in (25, 32):
            bar("bc956d", (0,y,z), (0,y,z+3), 12.5)
    loft(HIDE, [(2,0,41,27,38), (0,0,68,23,31), (3,0,93,24,38), (7,0,106,19,30)], 12)
    loft(BOOT, [(0,0,62,25,34), (0,0,72,25,34)], 12)
    oval(BRASS, 25,0,67,4,8,6)
    for s in (-1, 1):
        bar(SEAM, (22,18*s,69), (15,25*s,106), 4)
        oval(BRASS, 23,19*s,78,3,4,4)
        oval("a87649", 13,31*s,96,19,15,16)
        bar(HIDE, (9,35*s,94), (16,49*s,77), 14, 11)
        bar(TEAM, (11,39*s,90), (15,47*s,80), 15, 14)
        grip = (40, 54*s, 93 if s == 1 else 90)
        bar(BOOT, (16,49*s,77), grip, 11, 9)
        bar(SEAM, (26,51*s,83), (30,52*s,85), 12)
        oval("70452f", *grip, 12,11,11)
        oval(HIDE, 45,48*s,grip[2]+5,7,5,5)

    # A high wicker pack with an uneven crown of gem points.
    loft("653922", [(-30,0,69,13,23), (-36,0,124,20,34)])
    for z in range(77, 125, 8):
        loft(SEAM, [(-31-(z-70)/10,0,h,16+(z-70)/8,26+(z-70)/5) for h in (z,z+3)], 10)
    for i in range(10):
        a = i*pi/5
        bar(WOOD, (-30+14*cos(a),24*sin(a),69), (-36+22*cos(a),36*sin(a),126), 2)
    for i, y in enumerate((-22,-9,5,19)):
        x = -39+5*(i%2)
        loft(("519b9a",GEM,"407782",BRASS)[i], [(x,y,119,8,8), (x,y,128+4*i,9,8),
                                               (x-4,y*1.2,137+4*i,.8,.8)], 5)

    # Heavy brow, pointed ears and split beard with bronze bindings.
    oval(SKIN, 15,0,117,23,25,24,10)
    oval(BEARD, 23,0,101,21,25,21,10)
    for s in (-1,1):
        bar(SKIN, (16,19*s,116), (8,39*s,128), 9, 1, 5)
        oval("422d2a", 35,10*s,118,6,8,6)
        oval("ffb234", 40,10*s,118,2,4,2.6)
        bar(BEARD, (41,3*s,122), (32,21*s,127), 4, 3)
        bar("847371", (44,1*s,108), (37,21*s,99), 6, 3)
        bar(BEARD, (38,10*s,100), (33,10*s,75), 10, 3)
        bar(BRASS, (34,10*s,80), (35,10*s,85), 7)
    oval(SKIN, 42,0,112,10,8,7)
    loft(MOSS, [(14,0,128,28,31), (12,0,144,24,26), (8,6,161,17,19),
                (6,19,172,11,13), (3,34,176,5,6)], 12)
    bar(MOSS, (4,32,174), (1,49,157), 7, 1)
    loft(TEAM, [(14,0,127,29,34), (13,0,139,28,32)], 12)
    loft(SEAM, [(14,0,125,32,37), (14,0,129,32,37)], 12)
    oval(BRASS, 41,0,134,4,7,7)
    oval(GEM, 44,0,134,3,4,4,5)

    # Steel pick arcs over the right fist. Lantern hangs clear of the left boot.
    bar(WOOD, (43,54,54), (36,54,159), 4.5)
    bar(BRASS, (36,54,139), (36,54,153), 7)
    bar(IRON, (37,25,146), (36,54,152), 3, 9)
    bar(IRON, (36,54,152), (35,80,146), 9, 5)
    bar(IRON, (35,80,146), (34,94,131), 5, .6)
    for s in (-1,1):
        bar(BRASS, (41,-55,88), (41,-55+11*s,69), 1.8)
    bar(GEM, (41,-55,39), (41,-55,68), 10)
    bar(LIGHT, (41,-55,47), (41,-55,59), 10.5)
    for z in (35, 66):
        bar(BRASS, (41,-55,z), (41,-55,z+5), 15, 13)
    for i in range(5):
        a = i*2*pi/5
        x, y = 41+12*cos(a), -55+12*sin(a)
        bar(BOOT, (x,y,39), (x,y,67), 1.8)
    return out


def export(path):
    lines = [color + " " + " ".join(f"{v:.4f}" for point in points for v in point)
             for color, *points in model()]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(("\n".join(lines)+"\n").encode("ascii"))
    print(f"{len(lines)} triangles written to {path}")


if __name__ == "__main__":
    export(Path(sys.argv[1]))
