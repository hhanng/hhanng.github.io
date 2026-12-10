"""Goldfish Mini Desk Aquarium case -> two printable STL halves + a separate lid."""
import os
OUT = os.path.dirname(os.path.abspath(__file__))
import numpy as np, trimesh
from shapely.geometry import box as sbox

ENG = 'manifold'

# ---- dimensions (mm) ----
W, D, H   = 72.0, 58.0, 82.0   # body, excluding feet (roomy: ~15 jumper wires)
WALL      = 2.4
FRONTWALL = 4.0                # thicker: holds the screen pocket
FLOOR     = 2.6
R         = 6.0                # corner radius
FEET_H    = 7.0
FEET_R    = 4.5
RIM_H     = 5.0
RIM_OUT   = 2.0
WIN_W, WIN_HT = 31.0, 18.5     # OLED window
# 1.3in SPI OLED module, measured with a ruler + 2.54 mm header pitch (+/-0.5 mm)
PCB_W0, PCB_H0 = 35.4, 33.5    # module PCB
GLASS_W, GLASS_H = 34.2, 22.5  # glass slab on the front of the PCB
TAIL     = 0.0                 # protective film tail was peeled off, so the pocket is symmetric
CLR      = 1.5                 # clearance per side
PCB_X0   = -(PCB_W0/2 + CLR)           # pocket left edge
PCB_X1   =  (PCB_W0/2 + TAIL + CLR)    # pocket right edge, makes room for the tail
PCB_HT   = 38.5                # pocket height (PCB is 33.5, so ~2.5 spare top and bottom)
PCB_CZ_OFF = -0.7              # PCB centre sits 0.7 mm below the active-area centre
PCB_DEPTH = 3.2                # glass (~1.5) + PCB (1.6)
CONN_W, CONN_X, CONN_LEN = 20.5, 1.0, 17.0   # channel for the 7-pin Dupont housing above the PCB
USB_W, USB_HT = 14.0, 8.0
SPLIT     = 0.0                # y plane that separates the halves

Z0 = FEET_H                    # body bottom
Z1 = FEET_H + H                # body top  (= 73)
WIN_CZ = Z0 + 37.0             # window centre: low, so the screen header clears the top

def rrect(w, d, r):
    r = max(r, 0.01)
    return sbox(-(w/2-r), -(d/2-r), w/2-r, d/2-r).buffer(r, resolution=24)

def prism(poly, z0, z1):
    m = trimesh.creation.extrude_polygon(poly, z1 - z0)
    m.apply_translation([0, 0, z0])
    return m

def cyl(r, y0, y1, x, z):
    """cylinder with its axis along Y"""
    m = trimesh.creation.cylinder(radius=r, height=y1 - y0, sections=48)
    m.apply_transform(trimesh.transformations.rotation_matrix(np.pi/2, [1, 0, 0]))
    m.apply_translation([x, (y0 + y1) / 2, z])
    return m

def brick(x0, x1, y0, y1, z0, z1):
    m = trimesh.creation.box(extents=[x1-x0, y1-y0, z1-z0])
    m.apply_translation([(x0+x1)/2, (y0+y1)/2, (z0+z1)/2])
    return m

U = lambda *p: trimesh.boolean.union(list(p), engine=ENG)
S = lambda a, *p: trimesh.boolean.difference([a, *p], engine=ENG)
I = lambda a, b: trimesh.boolean.intersection([a, b], engine=ENG)

# ---- outer solid ----
body = prism(rrect(W, D, R), Z0, Z1 - RIM_H)
rim  = prism(rrect(W + 2*RIM_OUT, D + 2*RIM_OUT, R + RIM_OUT), Z1 - RIM_H, Z1)
feet = U(*[cyl(FEET_R, -0.0, 0.0, 0, 0) for _ in range(0)]) if False else None
foot_list = []
for sx in (-1, 1):
    for sy in (-1, 1):
        f = trimesh.creation.cylinder(radius=FEET_R, height=FEET_H + 3, sections=40)
        f.apply_translation([sx*(W/2 - FEET_R - 2.0), sy*(D/2 - FEET_R - 2.0), (FEET_H + 3)/2])
        foot_list.append(f)
solid = U(body, rim, *foot_list)

# ---- hollow it out (open top, like a real tank) ----
cavity = prism(rrect(W - 2*WALL, D - 2*WALL, R - WALL), Z0 + FLOOR, Z1 + 2)
shell = S(solid, cavity)

# ---- front window + screen pocket ----
yf = -D/2
win = brick(-WIN_W/2, WIN_W/2, yf - 3, yf + FRONTWALL + 1, WIN_CZ - WIN_HT/2, WIN_CZ + WIN_HT/2)
pcz = WIN_CZ + PCB_CZ_OFF
pocket = brick(PCB_X0, PCB_X1, yf + FRONTWALL - PCB_DEPTH, yf + FRONTWALL + 0.001,
               pcz - PCB_HT/2, pcz + PCB_HT/2)
conn = brick(CONN_X - CONN_W/2, CONN_X + CONN_W/2, yf + 1.2, yf + FRONTWALL + 1,
             pcz + PCB_HT/2 - 1, pcz + PCB_HT/2 + CONN_LEN)
shell = S(shell, win, pocket, conn)

# thicken the front wall inward so the pocket has material to bite into
pad = brick(PCB_X0 - 3, PCB_X1 + 3, yf + WALL, yf + FRONTWALL,
            pcz - PCB_HT/2 - 3, pcz + PCB_HT/2 + 3)
shell = U(shell, S(pad, win, pocket, conn))

# ---- USB slot in the back wall ----
yb = D/2
usb = brick(-USB_W/2, USB_W/2, yb - WALL - 1, yb + 3, Z0 + FLOOR + 1, Z0 + FLOOR + 1 + USB_HT)
shell = S(shell, usb)

# ---- pass-through so the DS18B20 can sit outside and read room air ----
tmp_hole = brick(W/2 - WALL - 20, W/2 - WALL - 8, yb - WALL - 1, yb + 3,
                 Z1 - RIM_H - 24, Z1 - RIM_H - 14)
shell = S(shell, tmp_hole)

# ---- alignment bosses + pins ----
BX, BZ = W/2 - WALL - 5.0, None
boss_pos = [( BX, Z0 + FLOOR + 6.0), (-BX, Z0 + FLOOR + 6.0),
            ( BX, Z1 - RIM_H - 6.0), (-BX, Z1 - RIM_H - 6.0)]

# v4: roomier pin/hole fit (printed holes shrink and printed pins swell, so 0.25 mm per side was too tight)
PIN_R, PIN_LEN = 1.4, 4.0      # pin dia 2.8 mm, with a tapered tip so it finds the hole
HOLE_R, HOLE_DEPTH = 2.0, 5.6  # hole dia 4.0 mm, deeper than the pin is long
def pin_shape(r, L, x, z):
    prof = np.array([[0, 0], [r, 0], [r, L - 1.0], [r - 0.7, L], [0, L]])
    m = trimesh.creation.revolve(prof, sections=48)         # axis along Z
    m.apply_transform(trimesh.transformations.rotation_matrix(-np.pi/2, [1, 0, 0]))  # Z -> +Y
    m.apply_translation([x, SPLIT - 0.001, z])
    return m

front_bosses, back_bosses, pins, pinholes = [], [], [], []
for x, z in boss_pos:
    front_bosses.append(cyl(3.6, yf + FRONTWALL - 0.5, SPLIT, x, z))
    pins.append(pin_shape(PIN_R, PIN_LEN, x, z))
    back_bosses.append(cyl(3.6, SPLIT, yb - WALL + 0.5, x, z))
    pinholes.append(cyl(HOLE_R, SPLIT - 0.1, SPLIT + HOLE_DEPTH, x, z))

# ---- split into the two halves ----
BIG = 300
front_space = brick(-BIG, BIG, -BIG, SPLIT, -BIG, BIG)
back_space  = brick(-BIG, BIG, SPLIT, BIG, -BIG, BIG)

front = U(I(shell, front_space), *front_bosses, *pins)
back  = S(U(I(shell, back_space), *back_bosses), *pinholes)

for name, m in (("tank_front", front), ("tank_back", back)):
    m.merge_vertices()
    m.update_faces(m.nondegenerate_faces())
    m.fix_normals()
    print(f"{name}: watertight={m.is_watertight}  volume={m.volume/1000:.1f} cm3  "
          f"bbox={np.round(m.extents,1)}")
    m.export(os.path.join(OUT, f"{name}.stl"))

# ---- separate lid (prints flat, plug facing up, no supports) ----
LID_T    = 3.0     # plate thickness
PLUG_H   = 4.0     # how far the lip sinks into the tank
FIT      = 0.4     # clearance per side so it drops in after printing
PLUG_W   = 1.6     # lip wall thickness
iw, idp, ir = W - 2*WALL, D - 2*WALL, R - WALL
plate = prism(rrect(W + 2*RIM_OUT, D + 2*RIM_OUT, R + RIM_OUT), 0, LID_T)
plug  = S(prism(rrect(iw - 2*FIT, idp - 2*FIT, ir - FIT), LID_T - 0.001, LID_T + PLUG_H),
          prism(rrect(iw - 2*FIT - 2*PLUG_W, idp - 2*FIT - 2*PLUG_W, ir - FIT - PLUG_W),
                LID_T, LID_T + PLUG_H + 1))
lid = U(plate, plug)
lid.merge_vertices(); lid.update_faces(lid.nondegenerate_faces()); lid.fix_normals()
print(f"tank_lid: watertight={lid.is_watertight}  volume={lid.volume/1000:.1f} cm3  bbox={np.round(lid.extents,1)}")
lid.export(os.path.join(OUT, "tank_lid.stl"))

# sanity check: lid seated on the tank must not collide with the shell
seated = lid.copy()
seated.apply_transform(trimesh.transformations.rotation_matrix(np.pi, [1, 0, 0]))  # plug down
seated.apply_translation([0, 0, Z1 + LID_T])                                    # plate rests on the rim
clash = I(U(front, back), seated)
print("lid/tank overlap volume (mm3):", round(clash.volume, 3) if len(clash.faces) else 0.0)

# ---- fit check: the real OLED module (with tail and plugged Dupont housing) must not touch the shell ----
y_back = yf + FRONTWALL                       # pocket mouth
mod = U(
    brick(-PCB_W0/2, PCB_W0/2, y_back - 1.6, y_back, pcz - PCB_H0/2, pcz + PCB_H0/2),                 # PCB
    brick(-GLASS_W/2, GLASS_W/2, y_back - PCB_DEPTH, y_back - 1.6, pcz - 0.4 - GLASS_H/2, pcz - 0.4 + GLASS_H/2),  # glass
    brick(PCB_W0/2 - 1, PCB_W0/2 + TAIL, y_back - PCB_DEPTH, y_back - 1.6, pcz + 3.5, pcz + 10.0),    # flex tail
    brick(CONN_X - 8.9, CONN_X + 8.9, y_back - 2.54, y_back, pcz + PCB_H0/2 - 1.5, pcz + PCB_H0/2 + 14.0)  # Dupont housing
)
clash = I(front, mod)
print("OLED module / front shell overlap (mm3):", round(clash.volume, 3) if len(clash.faces) else 0.0)

# ---- assembly check: both halves pushed together must not overlap, pins must clear the holes ----
asm = I(front, back)
print("front/back overlap when assembled (mm3):", round(asm.volume, 3) if len(asm.faces) else 0.0)
