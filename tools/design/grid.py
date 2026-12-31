"""Where everything stands: the panel's own units, 15 x 8.2, the origin in the middle, y up. ui/Layout.h has the same numbers."""
M=6.55; HY=3.30
ring=lambda r:r*1.27+(.10 if r<.8 else .17)
WIN=(-6.55,-.22,2.62,2.62)                       # the display: left, bottom, right, top
BIG=(M-ring(1.12),1.07,1.12)
PY=-.80; PH=.40                                  # the row of pills under it
PILLS=[(-6.55,1.45),(-4.843,2.75),(-1.836,2.60),(1.021,1.599)]      # left edge, width: KEY, SCALE, STUDIO | LIVE, MIDI
HEAD=[(1.72,4.68),(4.835,5.575)]                 # presets, PRO; then two round ones
DOTS=[(M-.625,HY),(M-.145,HY)]
KY=-2.10
def small(pro):
    r=.46 if pro else .54; n=7 if pro else 4; e=M-ring(r); x1=e if pro else BIG[0]
    return [(-e+(x1+e)*i/(n-1),KY,r) for i in range(n)]
def wells(pro): return small(pro)+[BIG]
# the fractures: they run through the name, the display and the big knob, and between everything that is written
CRACKS={'A':[(-4.86,4.05),(-4.95,3.72),(-5.235,3.42),(-5.225,3.15),(-4.98,2.88),(-4.86,2.50)],
 'B':[(-1.55,-.10),(-1.90,-.45),(-1.965,-.80),(-1.70,-1.12),(-1.22,-1.42),(-.96,-1.85),(-1.05,-2.45),(-.93,-3.05),(-.70,-3.45),(-.78,-4.05)],
 'C':[(3.75,.35),(3.32,-.10),(3.18,-.55),(2.92,-.95),(3.02,-1.50),(2.90,-2.15),(3.03,-2.80),(3.16,-3.30),(3.55,-4.05)],
 'D':[(6.10,.35),(6.55,.02),(6.86,-.02),(7.45,-.42)],
 'E':[(2.45,1.42),(2.86,1.30),(3.12,1.36),(3.50,1.18)],
 'H':[(-7.45,-1.62),(-7.02,-1.30),(-6.30,-1.22),(-5.62,-1.26),(-5.08,-1.10),(-4.97,-.80),(-5.02,-.50),(-4.80,-.10)]}
NAME=(-6.9,2.9,-1.6,3.7)                          # the lettering, rendered once more at twice the size
