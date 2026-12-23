#!/usr/bin/env python3
"""the L'CRONX bank: 12 styles, 6 kits each (patterns and sound settings written for this port; the engine and its ten presets are trockenmoos')"""
import json, os
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
E = "................"; H8 = "x.x.x.x.x.x.x.x."; H16 = "xxxxxxxxxxxxxxxx"; OFF = "..x...x...x...x."; F4 = "X...X...X...X..."; BB = "....X.......X..."
# style: bpm, base globals, base sounds (voice: {param: value}), threads, kits [(name, 8 rows, bpm offset, extra sounds, extra globals)]
S = [
("TECHNO", 132, dict(drive=.35, feed=.12, ghost=.4, kompost=.1), dict(KICK=dict(pitch=-2, decay=.42, bite=1.2), HAT=dict(density=360, grain=6, level=.45), OPEN=dict(decay=.3, level=.42), CLAP=dict(spray=.15, level=.55)), [("KICK", "HAT", .3)], [
 ("Croydon Warehouse", [F4, E, BB, H16, OFF, E, "...x..x....x..x.", E], 0, {}, {}),
 ("Iron Hall", [F4, E, "....x.......x..x", "x.xxx.xxx.xxx.xx", OFF, "..........x..x..", E, "X..............."], 4, dict(BELL=dict(pitch=-14, decay=1.8, level=.3, scan=.4), KICK=dict(drive=0, tone=-.2)), dict(kompost=.3)),
 ("Tunnel Four", ["X...X...X..xX...", E, E, H16, "......x.......x.", "...x......x.....", "x..x..x..x..x..x", E], 6, dict(TOM=dict(pitch=-7, decay=.5), WOOD=dict(pitch=7, level=.4)), dict(myzel=.4)),
 ("Press Line", [F4, "...............x", BB, H8, OFF, E, "x.xx.x.xx.x.x.xx", E], 8, dict(WOOD=dict(grain=60, scan=.5, pitch=-5, level=.55), KICK=dict(decay=.3)), dict(drive=.55)),
 ("Night Bus 119", [F4, E, "....x.......x...", "..x...x...x...x.", E, "x......x..x.....", "....x.x.....x.x.", "........x......."], -4, dict(TOM=dict(pitch=-4), BELL=dict(pitch=5, level=.3)), dict(swing=.08)),
 ("Strobe Room", ["X...X...X...X.x.", "............x.xx", BB, H16, OFF, E, E, "x..x..x..x..x..x"], 10, dict(BELL=dict(pitch=12, decay=.2, grain=8, level=.28), HAT=dict(tone=.4)), dict(tfOn=1, tfWarp=.15, tfStutter=.25, tfShuffle=0, tfFray=.2))]),
("HOUSE", 123, dict(swing=.12, drive=.2, feed=.1, ghost=.35), dict(KICK=dict(decay=.5, tone=-.1), HAT=dict(level=.42, density=260), OPEN=dict(decay=.35, level=.45), CLAP=dict(decay=.3, level=.62)), [("CLAP", "HAT", .2)], [
 ("Sunday Basement", [F4, E, BB, H8, OFF, E, "...x..x...x..x..", E], 0, {}, {}),
 ("Rubber Floor", ["X...X...X...X..x", E, BB, "x.x.x.xxx.x.x.xx", OFF, "x..x..x.........", E, E], 2, dict(TOM=dict(pitch=2, decay=.25)), {}),
 ("Dusty Keys", [F4, "......x........x", "....x.......x...", H8, OFF, E, "x...x..x..x.....", "x......x........"], -3, dict(BELL=dict(pitch=-3, decay=1.2, level=.3, spray=.3)), dict(kompost=.25)),
 ("Vinyl Shuffle", [F4, "....x.......x..x", E, H16, "..x...x...x.....", E, "x..x....x..x....", E], 1, dict(SNARE=dict(decay=.18, pitch=3), HAT=dict(wear=.6)), dict(swing=.22)),
 ("Late Garden", [F4, E, BB, "..x...x...x...x.", E, "...x..x....x....", "x.x..x.x..x.x...", "............x..."], -1, dict(WOOD=dict(pitch=5, level=.45), TOM=dict(level=.55)), dict(myzel=.6, myzelDiv=3)),
 ("Double Decker", ["X...X...X.x.X...", E, "....X..x....X...", H8, OFF, E, E, "x..x..x...x..x.."], 3, dict(BELL=dict(pitch=7, decay=.3, level=.35)), {})]),
("DUB", 116, dict(kompost=.55, recover=4, feed=.15, ghost=.6, myzel=.5, myzelDiv=4), dict(KICK=dict(pitch=-4, decay=.8, tone=-.3), SNARE=dict(spray=.35, decay=.6, level=.6), HAT=dict(level=.35), CLAP=dict(decay=.9, spray=.4, level=.5)), [("SNARE", "CLAP", .4), ("KICK", "TOM", .3)], [
 ("Deep Moss", [F4, E, "............x...", OFF, E, E, "......x.........", "x..............."], 0, dict(BELL=dict(pitch=-12, decay=2.5, level=.3)), {}),
 ("Echo Yard", ["X.....x.X.......", "........x.......", E, H8, "......x.......x.", "...........x..x.", E, E], -40, dict(TOM=dict(pitch=-6, decay=.9)), {}),
 ("Rain on Tin", [F4, E, "....x...........", "x..x..x..x..x..x", E, E, "..x..x....x..x..", E], 4, dict(HAT=dict(density=80, grain=12, spray=.5, decay=.25), WOOD=dict(spray=.4)), {}),
 ("Slow Tide", ["X.........x.....", "....x.......x...", E, "x...x...x...x...", E, "..............x.", E, "....x..........."], -36, dict(BELL=dict(pitch=-9, scan=.3, decay=2.2, level=.32)), dict(kompost=.75)),
 ("Channel Fog", [F4, E, "...............x", "..x...x...x..xx.", E, "x...............", E, "........x......."], 6, dict(TOM=dict(pitch=-12, decay=1.6, scan=.3, level=.6)), {}),
 ("Chalk Pit", ["X...X...X...X...", "............x...", "....x...........", E, "..x.......x.....", E, "x.....x.....x...", E], 2, dict(WOOD=dict(pitch=-9, decay=.4, spray=.3)), dict(recover=7))]),
("BREAKS", 138, dict(drive=.35, swing=.1, feed=.2, ghost=.55), dict(KICK=dict(decay=.35, bite=1.2), SNARE=dict(decay=.24, bite=1.25), HAT=dict(level=.42)), [("SNARE", "WOOD", .25)], [
 ("Brick Lane Cut", ["X.x.......x.....", "....X..x.x..X..x", E, H8, "..............x.", E, E, E], 0, {}, {}),
 ("Stairwell", ["X..x..x...x..x..", "....X.......X...", "...............x", "x.xxx.x.x.xxx.x.", E, E, ".......x........", E], -6, dict(SNARE=dict(pitch=-3)), dict(kompost=.2)),
 ("Loose Bolts", ["X.....x.xx......", "....X..x....X.x.", E, H16, E, ".x...........x..", "..x...x....x...x", E], 4, dict(WOOD=dict(pitch=4, level=.5), HAT=dict(wear=.7)), {}),
 ("Rucksack", ["X.x...x...x.x...", "....X..x....X...", E, "x.x.x.x.x.x.x.x.", "......x.........", E, E, "x......x........"], -34, dict(BELL=dict(pitch=-5, level=.3)), dict(swing=.25)),
 ("Half Pipe", ["X......x..x.....", "........X......x", "........x.......", "x.xxx.xxx.xxx.xx", E, "............x.x.", E, E], 2, dict(KICK=dict(pitch=-3, decay=.6)), {}),
 ("Torn Tape", ["X.x.....x.x...x.", "....X.x.....X..x", E, "xx.xxx.xxx.xxx.x", E, E, "x...x.....x.....", E], 6, dict(SNARE=dict(scan=.6, grain=14)), dict(tfOn=1, tfWarp=.35, tfStutter=.4, tfShuffle=.2, tfFray=.4))]),
("JUNGLE", 168, dict(drive=.35, swing=.08, feed=.25, ghost=.5), dict(KICK=dict(decay=.35, pitch=-1), SNARE=dict(decay=.2, bite=1.3, pitch=2), HAT=dict(level=.4, decay=.06)), [("SNARE", "SNARE", 0), ("SNARE", "WOOD", .3)], [
 ("Selhurst Rush", ["X.x.......xx....", "....X..x.x..X..x", E, H8, "..............x.", E, E, E], 4, {}, {}),
 ("Concrete Vines", ["X..x......x.....", "....X..x.x....X.", E, "x.xxx.x.x.xxx.x.", E, "..x........x....", E, E], 0, dict(TOM=dict(pitch=5, decay=.2)), dict(myzel=.7)),
 ("Snare Weather", ["X.........x.....", "x.x.X.xx.x.xX.xx", E, H8, E, E, E, "x..............."], 6, dict(SNARE=dict(wear=.7), BELL=dict(pitch=-10, decay=2, level=.28)), dict(recover=2.5)),
 ("Sub Station", ["X.....x...x.....", "....X.......X..x", E, "x.x.x.x.x.x.x.x.", "...........x....", "x.........x.....", E, E], 6, dict(TOM=dict(pitch=-17, decay=1.4, level=.8, bite=.4)), {}),
 ("Broken Lift", ["X.x...x.....x...", "....X.x.x...X.x.", E, H16, E, E, "...x..x....x..x.", E], 2, dict(WOOD=dict(pitch=9, level=.42)), dict(tfOn=1, tfWarp=.4, tfStutter=.6, tfShuffle=.3, tfFray=.3)),
 ("Canopy", ["X.........x..x..", "....X..x....X...", "............x...", "xx.xx.xxxx.xx.xx", E, E, "x..x..x.....x...", "....x......x...."], 0, dict(BELL=dict(pitch=2, decay=.8, level=.28)), dict(kompost=.3))]),
("ELECTRO", 128, dict(drive=.25, feed=.1, ghost=.4), dict(KICK=dict(decay=.6, pitch=-2, bite=1.1), SNARE=dict(decay=.22, tone=.2), HAT=dict(level=.45, decay=.05, density=420, grain=5), CLAP=dict(level=.5)), [("KICK", "WOOD", .2)], [
 ("Vector Street", ["X.....x...x.....", BB, E, H16, "..x.......x.....", E, E, E], 0, {}, {}),
 ("Copper Robot", ["X..x..x.........", "....X.......X...", "....x.......x...", H8, E, "..........x.x.xx", E, "x...x.x...x.x..."], -4, dict(BELL=dict(pitch=9, decay=.25, grain=7, level=.32), TOM=dict(pitch=6, decay=.18)), {}),
 ("Pager Code", ["X.....x..x..x...", "....X.......X..x", E, "x.xxx.xxx.xxx.xx", E, E, "x..x..x..x..x...", "..x..x....x..x.."], 6, dict(BELL=dict(pitch=16, decay=.12, grain=4, level=.28)), {}),
 ("Cold Circuit", ["X.x.....x.x.....", BB, E, "x...x...x...x.x.", "......x.........", "...........x..x.", E, "X..............."], 2, dict(BELL=dict(pitch=-7, scan=.2, decay=2.4, level=.3)), dict(kompost=.35)),
 ("Lift Music", ["X......x..x.....", "....x.......x...", "............x...", H16, OFF, E, "...x..x...x.....", E], -8, dict(HAT=dict(tone=.5)), dict(swing=.14)),
 ("Magnet Rail", ["X.....x...x..x..", "....X..x....X...", E, "xxxxx.xxxxxxx.xx", E, "x..x............", E, "........x...x..."], 8, dict(TOM=dict(pitch=-9, decay=.7), BELL=dict(pitch=4, level=.3)), dict(drive=.45))]),
("HIP HOP", 90, dict(swing=.2, drive=.3, feed=.08, ghost=.4), dict(KICK=dict(decay=.5, pitch=-2, tone=-.15), SNARE=dict(decay=.35, pitch=-2, bite=1.2), HAT=dict(level=.4)), [("SNARE", "HAT", .15)], [
 ("Corner Shop", ["X.....x..x......", BB, E, H8, "..............x.", E, E, E], 0, {}, {}),
 ("Crate Nine", ["X..x......x..x..", BB, E, "x.xxx.x.x.x.x.xx", E, E, "......x.........", "x......x........"], 3, dict(BELL=dict(pitch=-8, decay=1.4, spray=.4, level=.28)), dict(kompost=.25)),
 ("Brown Paper", ["X.x.....x.x.....", "....X.......X..x", E, H8, E, "...........x....", E, E], -6, dict(SNARE=dict(wear=.6, tone=-.3)), dict(kompost=.4)),
 ("Bus Stop Nod", ["X......x..x.....", BB, "....x.......x...", "x.x.x.xxx.x.x.x.", E, E, "x..x..x.........", E], -2, dict(WOOD=dict(pitch=-4, level=.45)), dict(swing=.28)),
 ("Low Ceiling", ["X.........x.....", BB, E, "x...x...x...x...", E, "x..............x", E, "....x..x........"], -12, dict(TOM=dict(pitch=-16, decay=1.6, level=.8, bite=.4), BELL=dict(pitch=-3, level=.28)), {}),
 ("Pocket Change", ["X..x..x...x.....", BB, E, "xx.xxx.xxx.xxx.x", "......x.........", E, "..x....x..x....x", E], 6, dict(WOOD=dict(pitch=11, decay=.07, level=.42)), {})]),
("TRAP", 140, dict(drive=.4, feed=.05, ghost=.3), dict(KICK=dict(decay=.4, pitch=1), TOM=dict(pitch=-19, decay=1.9, level=.85, bite=.35, spray=.02), CLAP=dict(level=.7), HAT=dict(level=.42, decay=.05, density=450, grain=5)), [("CLAP", "SNARE", .2)], [
 ("Tower Block", ["X......x..x.....", E, "........X.......", H16, E, "X......x..x.....", E, E], 0, {}, dict(tfOn=1, tfWarp=0, tfStutter=.35, tfShuffle=0, tfFray=.1)),
 ("Glass Teeth", ["X.....x.....x...", E, "........X......x", "x.xxx.xxx.xxx.xx", "...........x....", "X.....x.....x...", E, "x...x...x...x..."], 4, dict(BELL=dict(pitch=7, decay=.6, level=.3)), {}),
 ("Night Fare", ["X..x......x.....", "............x...", "........X.......", H8, E, "X.........x.....", "....x..x........", E], -8, dict(WOOD=dict(pitch=5)), dict(kompost=.2)),
 ("Steel Shutter", ["X.x.......x..x..", "........X.......", "........x.......", H16, E, "X.........x.....", E, "..x...........x."], 6, dict(BELL=dict(pitch=-13, decay=1.6, level=.32, scan=.4)), dict(drive=.6)),
 ("Slow Smoke", ["X.........x.....", E, "........X.......", "x.x.x.x.x.xxx.x.", "..............x.", "X.........x.....", E, "....x.......x..."], -14, dict(BELL=dict(pitch=-5, spray=.5, decay=1.8, level=.28)), dict(kompost=.35)),
 ("Ice Drill", ["X...x.....x...x.", E, "........X...x...", "xxxxxxx.xxxxxxx.", E, "X...x.....x.....", "x..x..x..x..x..x", E], 10, dict(WOOD=dict(pitch=14, grain=5, decay=.05, level=.36)), dict(tfOn=1, tfWarp=.1, tfStutter=.6, tfShuffle=.1, tfFray=.2))]),
("INDUSTRIAL", 126, dict(drive=.8, kompost=.45, recover=3, feed=.3, ghost=.6, spur=.03), dict(KICK=dict(decay=.4, bite=1.4, tone=-.1), SNARE=dict(scan=.4, grain=50, spray=.4), WOOD=dict(pitch=-9, scan=.4, grain=70, level=.75), BELL=dict(pitch=-16, scan=.2, decay=2.2, level=.35), HAT=dict(density=60, grain=4, spray=.7, level=.4)), [("WOOD", "BELL", .3), ("KICK", "TOM", .3)], [
 ("Scrap Yard", [F4, "....X.......X..x", E, H16, E, E, "x.xx.x.xx.x.x.xx", "x..............."], 0, {}, {}),
 ("Steam Valve", ["X..x..X..x..X...", "....X.......X...", E, "x.x.x.x.x.x.x.x.", "......x.......x.", E, "x..x..x..x..x..x", E], -20, dict(OPEN=dict(decay=.9, scan=.4, level=.5)), {}),
 ("Rivet Gun", [F4, "....xxxx....xxxx", E, H16, E, "x..x..x.........", E, "........x......."], 12, dict(SNARE=dict(decay=.12, wear=.8)), {}),
 ("Slag Heap", ["X.....X...X.....", "....X.......X...", "............x...", E, E, "x.x...x.x...x...", "xxxx....xxxx....", "x..............."], -30, dict(TOM=dict(pitch=-10, scan=.3, decay=1.1)), dict(kompost=.8)),
 ("Night Shift", [F4, E, "....X.......X...", H16, OFF, E, "x...x..x..x...x.", E], 8, dict(CLAP=dict(spray=.6, scan=.5)), {}),
 ("Crane Song", ["X...X...X..X..X.", "....x.......x...", E, "x..x..x..x..x..x", E, "..x.....x.......", E, "x.....x.....x..."], -6, dict(BELL=dict(pitch=-9, scan=.5, level=.4)), dict(myzel=.7, myzelDiv=4))]),
("GLITCH", 118, dict(tfOn=1, tfWarp=.6, tfStutter=.6, tfShuffle=.45, tfFray=.7, feed=.35, ghost=.6, myzel=.5, myzelDiv=0), dict(HAT=dict(grain=4, density=500, level=.42), SNARE=dict(grain=9, scan=1.6), WOOD=dict(pitch=9, grain=5, level=.45), BELL=dict(pitch=-11, decay=.4, grain=7, level=.38), KICK=dict(decay=.3)), [("HAT", "WOOD", .4), ("SNARE", "BELL", .35)], [
 ("Bad Sector", ["x..x...x.x....x.", "....x..x....x...", "..........x.....", "xxx.x.xxx.xx.x.x", E, "..x.....x..x", "x..x.x..x..x.x", "x......x...."], 0, {}, {}),
 ("Packet Loss", ["X.....x....x..", "....x....x.....", E, "x.xx.x.xxx.x.xx", "......x", E, "x.x..x.x..x", E], 14, {}, dict(tfWarp=.8)),
 ("Ant Colony", ["x.......x.......", "............x...", E, H16, E, E, "x.xx.xx.x.xx.", "x..x.x...x."], 22, dict(WOOD=dict(pitch=16, decay=.05), HAT=dict(decay=.04)), dict(feed=.7)),
 ("Sand Clock", ["X...........x...", E, "........x.......", "x...x...x...x...", E, "...x.......", E, "x.............."], -14, {}, dict(feed=.85, ghost=.85, tfOn=0)),
 ("Skipping Disc", [F4, "....x.......x...", E, "x.x.x.x.x.x.x", E, E, "..x..x..x..x..", "x........x"], 6, {}, dict(tfStutter=.9, tfWarp=.2)),
 ("Crossed Wires", ["x..x..x..x..x", "....X.......X...", E, "xx.xx.xx.xx.xx", ".......x", "x....x....x....", E, "..x....x..."], 10, dict(TOM=dict(pitch=8, decay=.15)), dict(myzel=.9))]),
("AMBIENT", 84, dict(kompost=.7, recover=6, feed=.4, ghost=.7, myzel=.75, myzelDiv=4, drive=.05), dict(KICK=dict(pitch=-7, decay=1.2, bite=.3, tone=-.4, level=.7), BELL=dict(pitch=-7, decay=3, spray=.5, scan=.3, level=.42), TOM=dict(decay=1.6, spray=.4, scan=.4, level=.5), WOOD=dict(decay=.6, spray=.5, level=.4), HAT=dict(density=40, decay=.5, spray=.8, grain=20, level=.3)), [("KICK", "BELL", .4), ("BELL", "WOOD", .4), ("WOOD", "HAT", .4), ("TOM", "BELL", .3)], [
 ("Lake at Six", ["x...............", E, E, "....x.......x...", E, E, "..........x.....", "x......."], 0, {}, {}),
 ("Moss Clock", ["x.......x.......", E, E, "x...x...x...x...", E, E, "x.....x....", "............x..."], 6, {}, {}),
 ("Salt Boats", ["x.........x.....", E, E, E, "......x.........", "...x.......", "x....", E], -8, dict(OPEN=dict(decay=2, scan=.2, spray=.6, level=.35)), {}),
 ("Cave Breath", ["x...............", E, "........x.......", E, E, "x.............", E, "....x......"], -14, dict(CLAP=dict(decay=2.4, spray=.8, scan=.2, level=.4)), dict(kompost=.9)),
 ("Fern", ["x.....x.........", E, E, "x..x..x..x..x", E, E, "...x....x", "x............"], 12, dict(BELL=dict(pitch=5)), {}),
 ("First Snow", [E, E, E, "x.....x.....x...", E, "x...............", ".....x.....", "x....x...."], 4, dict(BELL=dict(pitch=12, level=.32)), dict(feed=.6))]),
("PERCUSSION", 112, dict(feed=.3, ghost=.55, myzel=.65, swing=.1), dict(TOM=dict(decay=.35, level=.8), WOOD=dict(level=.7), BELL=dict(decay=.4, level=.45), KICK=dict(decay=.4), HAT=dict(level=.35)), [("TOM", "WOOD", .4), ("WOOD", "BELL", .3), ("KICK", "TOM", .3)], [
 ("Eight Hands", ["X.....x...x.....", E, E, H8, E, "x..x..x..x..x.x.", "x.xx.xx.x.xx", "x..x.x"], 0, {}, {}),
 ("Market Day", ["X...X...X...X...", E, "....x.......x...", E, OFF, "..xx..x...xx..x.", "x..x..x...x.x...", E], 12, dict(TOM=dict(pitch=3)), {}),
 ("Dry Riverbed", ["X.......x..x....", E, E, "x.x.x.x.x.x.x.x", E, "x..x....x.x.", "xx.x.xx.x.x.xx", E], -10, dict(TOM=dict(pitch=-5, wear=.6), WOOD=dict(wear=.6)), dict(recover=3)),
 ("Goat Bells", ["X.....x.........", E, E, "..x...x...x...x.", E, "x.....x..x", E, "x.x..x.xx.x"], 4, dict(BELL=dict(pitch=5, decay=.7, level=.5)), {}),
 ("Seven Steps", ["X...x..", "....x..x......", E, "x.x.xx.", E, "..x...x", "x..x.x.", E], 8, {}, dict(swing=0)),
 ("Hollow Log", ["X..x..x.x..x..x.", E, E, E, "......x.......x.", "x.....x...", "x.xx.x.x.xx", "............x..."], 20, dict(WOOD=dict(pitch=-10, decay=.3), TOM=dict(pitch=-8)), {})]),
]
LV = json.load(open(os.path.join(R, 'layout', 'bank_levels.json')))   # master level per kit, from its measured loudness (tests/host.cpp)
out, seen = [], set()
for style, bpm, g, v, m, kits in S:
    for name, rows, db, xv, xg in kits:
        assert name not in seen and len(rows) == 8, name; seen.add(name)
        out += ["preset " + name, "bpm %d" % (bpm + db)] + ["row " + r for r in rows]; assert all(0 < len(r) <= 16 and set(r) <= set("xX.") for r in rows), name
        for k, x in {**g, **xg, 'master': LV.get(name, .8)}.items(): out.append("g %s %g" % (k, x))
        for vo in sorted(set(v) | set(xv)):
            for k, x in {**v.get(vo, {}), **xv.get(vo, {})}.items():
                if k == "drive": continue
                out.append("v %s %s %g" % (vo, k, x))
        out += ["m %s %s %g" % t for t in m if t[0] != t[1]]
os.makedirs(os.path.join(R, "data", "presets"), exist_ok=True); open(os.path.join(R, "data", "presets", "lcronx.txt"), "w").write("\n".join(out) + "\n"); print("bank:", len(seen), "kits")
