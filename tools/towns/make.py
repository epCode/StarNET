#!/usr/bin/env python3
"""Draws the five towns of Tatooine.

    python3 tools/towns/make.py

writes lib/game/t_bree.txt (Anchorhead), t_gondol.txt (Tosche Station),
t_minas.txt (Mos Eisley), t_lorien.txt (Jawa Trading Camp), t_khazad.txt
(Mos Espa), and lib/game/npc_posts.txt (who stands where in them). Change the
town's function below and run it again: do not edit the maps themselves.
It checks that every store and staircase can be reached on foot.
Letters on the screen are about twice as high as wide, so a round thing is
twice as many columns wide as it has rows.
"""
import math, os, random, sys

H, W = 66, 198
GAME = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'lib', 'game')

# Ground and buildings: numbers from f_info.txt
STAIRS, SHOP, DOOR = 7, 74, 32
SAND, DIRT, ROCKY, PAVED, GOURDS, TRACK, GRATE = 91, 88, 207, 200, 18, 321, 309
WALL, WHITE, STEEL = 60, 125, 280
ROOF, DOME, DOMETOP, VENT, CHIMNEY = 190, 191, 194, 192, 195
CLIFF, STONE, VAPORATOR, TANK, BARREL = 97, 98, 139, 323, 198
SPEEDER, STALL, AWNING, BED, BENCH, TABLE = 301, 302, 315, 304, 307, 30
SCRAP, HULL, TREADS, PODRACER, OLDHULL, SEATS = 316, 317, 318, 319, 320, 322
MACHINE, CRATE, LAMP, FIRE, STATUE, BARRICADE, GLOW, GLASS = 286, 287, 145, 144, 291, 310, 149, 188
FENCE_H, FENCE_V, POST, BARS_H, BARS_V, BARS_O = 111, 112, 115, 116, 117, 120
INN, SICKDOOR, SICKBAY, PROTECTED = 134, 231, 232, 210
PEN = -DIRT # dirt behind bars: nobody can walk or teleport there
WALKABLE = {STAIRS, SHOP, DOOR, SAND, DIRT, ROCKY, PAVED, GOURDS, TRACK, GRATE, SEATS, LAMP, FIRE, INN, SICKBAY, PROTECTED, 5, None}
LETTER = {SAND: '-', DIRT: ',', ROCKY: 'r', PAVED: 'O', GOURDS: '%', TRACK: '.', GRATE: 'g', WALL: '#', WHITE: 'w', STEEL: 'H',
	ROOF: 'X', DOME: 'U', DOMETOP: 'S', VENT: 'Y', CHIMNEY: 'c', CLIFF: '^', STONE: 'T', VAPORATOR: 't', TANK: 'W', BARREL: 'V',
	SPEEDER: 'Q', STALL: '=', AWNING: 'A', BED: '_', BENCH: 'n', TABLE: 'I', SCRAP: ';', HULL: 'C', TREADS: 'Z', PODRACER: 'R',
	OLDHULL: 'K', SEATS: '"', MACHINE: 'M', CRATE: 'o', LAMP: '~', FIRE: 'F', STATUE: 'J', BARRICADE: 'x', GLOW: '*', GLASS: 'G',
	FENCE_H: '}', FENCE_V: '|', POST: 'i', BARS_H: '[', BARS_V: ']', BARS_O: '(', INN: 'q', SICKDOOR: '+', SICKBAY: 'P', PROTECTED: 'p',
	DOOR: 'D', 5: "'", PEN: 's'}


class Town:
	def __init__(self, seed):
		self.m = [[None] * W for _ in range(H)]
		self.posts, self.start, self.r = [], None, random.Random(seed)

	# ---- single things
	def ok(self, y, x, edge=2): return edge <= y < H - edge and edge <= x < W - edge
	def put(self, y, x, f, special=0):
		y, x = int(round(y)), int(round(x))
		if self.ok(y, x): self.m[y][x] = None if f is None else (f, special)
	def at(self, y, x):
		c = self.m[int(y)][int(x)]
		return c[0] if c else None
	def post(self, y, x, job): self.posts.append((int(round(y)), int(round(x)), job))
	def free(self, y1, x1, y2, x2, only=(None, SAND, DIRT)):
		return all(self.ok(y, x) and self.at(y, x) in only for y in range(y1, y2 + 1) for x in range(x1, x2 + 1))

	# ---- shapes
	def rect(self, y1, x1, y2, x2, f):
		for y in range(y1, y2 + 1):
			for x in range(x1, x2 + 1): self.put(y, x, f)
	def frame(self, y1, x1, y2, x2, f, g=None, corner=None):
		for x in range(x1, x2 + 1): self.put(y1, x, f); self.put(y2, x, f)
		for y in range(y1, y2 + 1): self.put(y, x1, g or f); self.put(y, x2, g or f)
		if corner:
			for y in (y1, y2):
				for x in (x1, x2): self.put(y, x, corner)
	def disc(self, cy, cx, r, f, inner=-1, wide=2.0, where=None):
		for y in range(int(cy - r) - 1, int(cy + r) + 2):
			for x in range(int(cx - r * wide) - 2, int(cx + r * wide) + 3):
				d = math.hypot(y - cy, (x - cx) / wide)
				if inner < d <= r and (where is None or where(y, x)): self.put(y, x, f)
	def road(self, points, half, f, over=(None, SAND, DIRT)):
		"""a way through all the points"""
		for (ya, xa), (yb, xb) in zip(points, points[1:]):
			n = int(max(abs(yb - ya) * 2, abs(xb - xa))) + 1
			for i in range(n + 1):
				y, x = ya + (yb - ya) * i / n, xa + (xb - xa) * i / n
				for dy in range(-int(half) - 1, int(half) + 2):
					for dx in range(-int(half * 2) - 1, int(half * 2) + 2):
						if math.hypot(dy, dx / 2) <= half + .1:
							yy, xx = int(round(y + dy)), int(round(x + dx))
							if self.ok(yy, xx, 1) and self.at(yy, xx) in over: self.m[yy][xx] = (f, 0)
	def strew(self, n, f, y1, x1, y2, x2, on=(None, SAND), room=1):
		tries = n * 40
		while n > 0 and tries:
			tries -= 1
			y, x = self.r.randint(y1, y2), self.r.randint(x1, x2)
			if self.free(y - room, x - room, y + room, x + room, on): self.put(y, x, f); n -= 1

	# ---- buildings
	def shop(self, y, x, store, out):
		"""the entrance of a store. out = direction to the street"""
		self.put(y, x, SHOP, store)
		dy, dx = {'s': (1, 0), 'n': (-1, 0), 'e': (0, 1), 'w': (0, -1)}[out]
		for k in (1, 2):
			if self.at(y + dy * k, x + dx * k) not in WALKABLE: self.put(y + dy * k, x + dx * k, DIRT)
	def dome(self, cy, cx, r, store=None, out='s', wide=2.0, roof=DOME, rim=ROOF):
		"""a closed round house. With a store: its entrance is on the side `out`"""
		if r == int(r): r += .15 # otherwise there is a single letter on top
		self.disc(cy, cx, r, rim, wide=wide)
		self.disc(cy, cx, r - 1, roof, wide=wide)
		if r > 2: self.disc(cy, cx, r - 2, DOMETOP, wide=wide)
		self.put(cy, cx + 1, CHIMNEY)
		if store is not None: self.shop(*self.edge(cy, cx, out), store, out)
	def edge(self, cy, cx, out):
		dy, dx = {'s': (1, 0), 'n': (-1, 0), 'e': (0, 1), 'w': (0, -1)}[out]
		y, x = int(round(cy)), int(round(cx))
		while self.ok(y + dy, x + dx) and self.at(y + dy, x + dx) in (ROOF, DOME, DOMETOP, WALL, WHITE, CHIMNEY, VENT, HULL): y += dy; x += dx
		return y, x
	def block(self, y1, x1, y2, x2, stores=(), out='s', roof=DOME, wall=WHITE):
		"""a closed square house. stores = [(row or column of the entrance, store)]"""
		self.rect(y1, x1, y2, x2, roof)
		self.frame(y1, x1, y2, x2, ROOF)
		self.put((y1 + y2) // 2, (x1 + x2) // 2, VENT)
		for a in range(x1, x2 + 1) if out in 'sn' else range(y1, y2 + 1):
			self.put(y2 if out == 's' else y1 if out == 'n' else a, a if out in 'sn' else x2 if out == 'e' else x1, wall)
		for a, store in stores:
			self.shop(y2 if out == 's' else y1 if out == 'n' else a, a if out in 'sn' else x2 if out == 'e' else x1, store, out)
	def hut(self, cy, cx, r, out='s', floor=DIRT, wide=2.0, who='guest', wall=WHITE):
		"""a round house that one can enter"""
		self.disc(cy, cx, r, wall, wide=wide)
		self.disc(cy, cx, r - 1, floor, wide=wide)
		dy, dx = {'s': (1, 0), 'n': (-1, 0), 'e': (0, 1), 'w': (0, -1)}[out]
		y, x = int(round(cy)), int(round(cx))
		while self.at(y, x) != wall: y += dy; x += dx
		while self.at(y, x) == wall: self.put(y, x, DOOR if self.at(y + dy, x + dx) != wall else floor); y += dy; x += dx
		if self.at(y, x) not in WALKABLE: self.put(y, x, DIRT)
		b = {'s': (-1, -2), 'n': (1, 2), 'e': (1, -2), 'w': (-1, 2)}[out]
		if self.at(cy + b[0], cx + b[1]) == floor: self.put(cy + b[0], cx + b[1], BED)
		if who and self.r.random() < .75: self.post(cy, cx, who)
	def room(self, y1, x1, y2, x2, doors, floor=DIRT, wall=WHITE, things=(), who=None, door=DOOR):
		"""a square house that one can enter"""
		self.rect(y1, x1, y2, x2, floor)
		self.frame(y1, x1, y2, x2, wall)
		for y, x in doors: self.put(y, x, door)
		for y, x, f in things: self.put(y, x, f)
		if who: self.post((y1 + y2) // 2, (x1 + x2) // 2, who)
	def inn(self, y1, x1, y2, x2, at, out='s'):
		"""the cantina: rooms to sleep in behind the entrance"""
		self.rect(y1, x1, y2, x2, INN)
		self.frame(y1, x1, y2, x2, WHITE)
		self.shop(y2 if out == 's' else y1 if out == 'n' else at, at if out in 'sn' else x2 if out == 'e' else x1, 7, out)
		self.start = ((y1 + y2) // 2, (x1 + x2) // 2)
	def clinic(self, y1, x1, store_at, exit_at, out='s'):
		"""the med clinic (store 3) with a bed for those who have been killed: 8 columns, 5 rows"""
		y2, x2 = y1 + 4, x1 + 7
		self.rect(y1, x1, y2, x2, DOME); self.frame(y1, x1, y2, x2, WHITE)
		self.rect(y2 - 2, x2 - 4, y2 - 1, x2 - 1, SICKBAY)
		row = y2 if out == 's' else y1
		if out == 'n': self.rect(y1, x1, y2, x2, DOME); self.frame(y1, x1, y2, x2, WHITE); self.rect(y1 + 1, x2 - 4, y1 + 2, x2 - 1, SICKBAY)
		self.put(row, x1 + exit_at, SICKDOOR); self.shop(row, x1 + store_at, 3, out)
		k = 1 if out == 's' else -1
		if self.at(row + k, x1 + exit_at) not in WALKABLE: self.put(row + k, x1 + exit_at, DIRT)
	def stall(self, y, x, job='vendor', f=None):
		"""somebody sells something here. He stands in the gap"""
		f = f or self.r.choice((STALL, AWNING))
		self.put(y, x - 1, f); self.put(y, x + 1, f); self.put(y, x, DIRT)
		self.post(y, x, job)
	def bay(self, cy, cx, r, gate='s', what='empty', f=ROCKY):
		"""a docking bay: a round pit with a wall around it"""
		if r == int(r): r += .15
		self.disc(cy, cx, r, WHITE); self.disc(cy, cx, r - 1, f)
		self.disc(cy, cx, r - 2, SAND)
		g = {'s': (1, 0), 'n': (-1, 0), 'e': (0, 1), 'w': (0, -1)}[gate]
		for k in range(int(r * (1 if g[0] else 2)) - 3, int(r * (1 if g[0] else 2)) + 2):
			for s in (-1, 0, 1):
				y, x = cy + g[0] * k + (s if g[1] else 0), cx + g[1] * k + (s if g[0] else 0)
				if self.at(y, x) == WHITE: self.put(y, x, f)
		if what == 'ship': # nothing here has flown for a long time
			for dy, w in ((-2, 2), (-1, 4), (0, 6), (1, 4), (2, 2)):
				if abs(dy) < r - 1:
					for x in range(-w, w + 1): self.put(cy + dy, cx + x, OLDHULL)
			self.put(cy, cx + 7, SCRAP); self.put(cy + 1, cx - 6, CRATE)
		elif what == 'crates':
			for dy in (-1, 0, 1):
				for x in range(-5, 6): 
					if x % 4 and self.r.random() < .8: self.put(cy + dy * 2 if r > 4 else cy + dy, cx + x, CRATE)
		elif what == 'scrap':
			for _ in range(12): self.put(cy + self.r.randint(-int(r) + 2, int(r) - 2), cx + self.r.randint(-int(r) + 1, int(r) - 1), SCRAP)
			self.put(cy + 1, cx - 3, OLDHULL); self.put(cy + 1, cx - 2, OLDHULL); self.put(cy, cx - 2, OLDHULL)
		elif what == 'speeders':
			for dy in (-1, 1):
				for x in range(-6, 7, 4): self.put(cy + dy, cx + x, SPEEDER)
			self.post(cy, cx, 'worker')
	def rocks(self, cy, cx, r, f=STONE):
		for y in range(int(cy - r) - 1, int(cy + r) + 2):
			for x in range(int(cx - 2 * r) - 2, int(cx + 2 * r) + 3):
				d = math.hypot(y - cy, (x - cx) / 2) + self.r.random() * r * .5
				if d < r and self.ok(y, x, 3) and self.at(y, x) in (None, SAND): self.put(y, x, f)
	def dune(self, cy, cx, r, f=DIRT):
		"""the shadow of a dune: a sickle"""
		for y in range(int(cy - r) - 1, int(cy + r) + 2):
			for x in range(int(cx - 2.4 * r) - 2, int(cx + 2.4 * r) + 3):
				if self.ok(y, x) and self.at(y, x) is None and math.hypot(y - cy, (x - cx) / 2.4) <= r < math.hypot(y - cy + r * .55, (x - cx + r * .4) / 2.4) + r * .2: self.put(y, x, f)

	# ---- the file
	def check(self, name, stores):
		found = sorted(c[1] for row in self.m for c in row if c and c[0] == SHOP)
		if found != sorted(stores): sys.exit('%s: stores missing %s, too many %s' % (name, sorted(set(stores) - set(found)), [s for s in found if found.count(s) > 1 or s not in stores]))
		if sum(1 for row in self.m for c in row if c and c[0] == STAIRS) != 1: sys.exit(name + ': there must be one staircase')
		seen, todo, closed = {(1, 1)}, [(1, 1)], []
		while todo:
			y, x = todo.pop()
			for dy in (-1, 0, 1):
				for dx in (-1, 0, 1):
					p = (y + dy, x + dx)
					if p in seen or not (0 < p[0] < H - 1 and 0 < p[1] < W - 1) or self.at(*p) not in WALKABLE: continue
					seen.add(p); 
					if self.at(*p) != SHOP: todo.append(p)
		for y in range(1, H - 1):
			for x in range(1, W - 1):
				f = self.at(y, x)
				if f in (SHOP, STAIRS) and (y, x) not in seen: sys.exit('%s: nobody can reach %d,%d (%s)' % (name, y, x, self.m[y][x]))
				if f == SICKDOOR and not any((y + a, x + b) in seen for a in (-1, 0, 1) for b in (-1, 0, 1)): sys.exit('%s: the sickbay has no way out' % name)
				if f in WALKABLE and f not in (INN, SICKBAY, SHOP) and (y, x) not in seen: closed.append((y, x))
		for y, x in seen:
			if any(self.at(y + a, x + b) == PEN for a in (-1, 0, 1) for b in (-1, 0, 1)): sys.exit('%s: the animals can get out at %d,%d' % (name, y, x))
		for y, x, job in self.posts:
			if (job == 'eopie') != (self.at(y, x) == PEN): sys.exit('%s: %s at %d,%d is on the wrong side of the bars' % (name, job, y, x))
		if len(closed) > 8: print('%s: %d squares are closed in, like %d,%d' % ((name, len(closed)) + closed[0]))
		self.posts = [p for p in self.posts if (p[0], p[1]) in seen or p[2] == 'eopie']

	def write(self, file, name, stores, stairs, title):
		self.check(name, stores)
		shops = {s: str(s + 1) if s < 9 else None for s in stores}
		pool = iter('abdefhjklmuvyzBELN$!@/<\\{`')
		legend, rows, chars = [], [], {}
		def char(c):
			if c is None: return ' '
			f, s = c
			if c in chars: return chars[c]
			if f == SHOP: ch = shops[s] or next(pool); 
			elif f == STAIRS: ch = '>'
			else: ch = LETTER[f]
			chars[c] = ch
			if f == SHOP and s < 9 or f == STAIRS: return ch
			if f == SHOP: legend.append('F:%s:74:3:0:0:0:0:0:0:%d' % (ch, s))
			elif f == INN: legend.append('F:q:134:4194323')
			elif f == PEN: legend.append('F:%s:%d:7' % (ch, DIRT))
			else: legend.append('F:%s:%d:3' % (ch, f))
			return ch
		for y in range(H): rows.append('D:' + ''.join('&' if y in (0, H - 1) or x in (0, W - 1) else char(self.m[y][x]) for x in range(W)))
		with open(os.path.join(GAME, file), 'w', newline='\n') as f:
			f.write('# %s\n#\n# Drawn by tools/towns/make.py: change it there, not here.\n\n%%:t_pref.txt\n\nF:>:7:3:0:0:0:0:0:0:%d\n%s\n\n%s\n' % (title, stairs, '\n'.join(legend), '\n'.join(rows)))
			if self.start: f.write('\nP:%d:%d\n' % self.start)


def anchorhead():
	"""One curved street, a market in its bend, and fields of vaporators around it"""
	t = Town(1977)
	street = lambda x: 45 - 24 * math.sin(math.pi * min(max(x - 4, 0), 190) / 190)
	t.road([(street(x), x) for x in range(3, 196, 3)], 1.5, DIRT)
	# fields: rows of vaporators, hubba gourds between them
	for y0, x0, rows, cols in ((5, 8, 5, 5), (5, 154, 5, 5), (52, 44, 3, 5), (52, 124, 3, 4), (24, 4, 3, 4), (24, 168, 3, 4), (4, 84, 2, 5)):
		for i in range(rows):
			for k in range(cols):
				y, x = y0 + i * 4, x0 + k * 8 + (i % 2) * 3
				if t.free(y - 1, x - 2, y + 1, x + 2, (None, GOURDS)): t.put(y, x, VAPORATOR)
				if i % 2 == 0:
					for a in range(-3, 4):
						if t.ok(y + 2, x + a) and t.at(y + 2, x + a) is None: t.put(y + 2, x + a, GOURDS)
	# homesteads: a court below the ground, rooms around it, a dome above
	for y, x, side in ((9, 58, 1), (9, 140, -1), (57, 22, 1), (57, 108, -1), (54, 184, -1)):
		t.disc(y, x, 6, None, wide=2.2)
		t.disc(y, x, 4.2, CLIFF); t.disc(y, x, 3.1, DIRT)
		t.rect(y + 3, x - 1, y + 4, x + 1, DIRT)
		t.put(y, x - 2, VAPORATOR); t.put(y - 1, x + 3, TABLE); t.put(y - 2, x, TANK)
		t.hut(y - 1, x + side * 15, 2.4, 's', who='guest')
		t.post(y + 1, x + 2, 'worker'); t.put(y + 3, x + side * 12, SPEEDER)
	# the market
	t.disc(37, 99, 8.4, DIRT, wide=2.6)
	t.disc(37, 99, 1.2, TANK); 
	for k in range(4): t.put(37 + (-2, -2, 2, 2)[k], 99 + (-5, 5, -5, 5)[k], BENCH)
	for y, x in ((32, 88), (32, 99), (32, 110), (37, 84), (37, 114), (42, 88), (42, 99), (42, 110)): t.stall(y, x)
	for y, x in ((34, 93), (40, 104), (35, 107)): t.post(y, x, 'guest')
	t.post(33, 118, 'police'); t.post(41, 80, 'police'); t.post(39, 95, 'droid')
	t.road([(29, 99), (22, 99)], 1.5, DIRT)
	# houses along the street: first the northern side, then the southern one
	for x, store in ((40, 8), (56, 57), (72, 2), (88, 1), (104, 56), (120, 0), (150, 5), (164, 12)):
		low = int(min(street(k) for k in range(x - 7, x + 8))) - 3
		if store in (56, 0): t.block(low - 4, x - 6, low, x + 6, [(x, store)])
		else: t.dome(low - 2, x, 2.6, store, 's')
	for x, store in ((44, 6), (62, 10), (138, 4), (156, 58)):
		top = int(max(street(k) for k in range(x - 7, x + 8))) + 3
		if store == 10: t.block(top, x - 7, top + 5, x + 6, [(x, store)], 'n')
		else: t.dome(top + 2, x, 2.6, store, 'n')
	# the cantina and the clinic at the market, with the oldest farmer of the town in front of it
	t.inn(43, 66, 49, 76, 46, 'e')
	t.block(43, 122, 48, 131, [(46, 3)], 'w')
	t.post(48, 80, 'musician')
	for x in (18, 182): t.hut(street(x) - 6, x, 2.4, 's')
	# the old mine
	t.rocks(47, 11, 5); t.disc(47, 11, 1.6, DIRT); t.road([(47, 12), (45, 18), (43, 24)], 1, DIRT, (None, SAND, DIRT, STONE))
	t.put(47, 11, STAIRS)
	for y, x, r in ((60, 76, 2.4), (45, 192, 2), (20, 192, 2), (30, 30, 2)): t.rocks(y, x, r)
	for x in range(28, 180, 16): t.put(street(x) - 2, x + 4, LAMP)
	t.strew(4, SPEEDER, 24, 40, 46, 160)
	return t, 't_bree.txt', 'anchorhead', [0, 1, 2, 3, 4, 5, 6, 7, 8, 10, 12, 56, 57, 58], 4, 'Anchorhead'


def tosche():
	"""A garage, a reactor and a repair yard, and then only dunes"""
	t = Town(4)
	for y, x, r in ((9, 22, 5), (15, 48, 6), (7, 84, 4), (60, 14, 5), (52, 184, 7), (59, 150, 5), (30, 20, 7), (18, 186, 5), (44, 26, 4), (6, 120, 5), (36, 188, 4), (61, 112, 3)): t.dune(y, x, r)
	# the way through the desert
	t.road([(38, 1), (40, 20), (43, 40), (44, 70), (44, 100), (42, 130), (44, 160), (40, 196)], 1.4, DIRT)
	t.road([(1, 100), (12, 104), (18, 118), (30, 119), (44, 118)], 1.2, DIRT)
	# the garage: one big hall with a gate to the south and one to the east; stores along its northern wall
	t.rect(17, 56, 39, 112, GRATE); t.frame(17, 56, 39, 112, WALL)
	t.rect(17, 56, 22, 112, ROOF); t.rect(18, 57, 21, 111, DOME)
	for x in range(57, 112): t.put(22, x, WALL)
	for k, store in enumerate((0, 1, 2, 5, 12, 30, 56)): t.shop(22, 60 + k * 8, store, 's'); t.put(19, 60 + k * 8, VENT)
	for k in range(7): t.put(23, 60 + k * 8, GRATE); t.put(24, 60 + k * 8, GRATE)
	t.rect(39, 80, 39, 88, GRATE); t.rect(29, 112, 32, 112, GRATE); t.rect(30, 56, 31, 56, GRATE)
	for x in (68, 100): # pits with something in pieces
		for y in range(33, 39): t.put(y, x, WALL)
	for y, x in ((27, 62), (27, 76), (27, 90), (27, 104), (35, 61), (35, 106), (36, 74), (36, 94)):
		for a in range(3): t.put(y, x + a, SPEEDER)
	for y, x in ((26, 68), (33, 59), (37, 59), (33, 109), (37, 109), (25, 110), (29, 84)): t.put(y, x, MACHINE)
	for y, x in ((37, 65), (37, 66), (36, 66), (37, 103), (37, 104), (34, 72), (28, 58), (25, 58)): t.put(y, x, CRATE)
	for y, x in ((28, 64), (28, 78), (36, 92), (28, 105)): t.post(y, x, 'worker')
	for y, x in ((30, 72), (31, 98)): t.post(y, x, 'droid')
	for y, x in ((26, 82), (34, 84), (40, 78)): t.post(y, x, 'guest')
	# the reactor
	cy, cx = 26, 146
	t.disc(cy, cx, 10.4, WALL); t.disc(cy, cx, 9.4, GRATE); t.disc(cy, cx, 5.4, GLASS, 4.5); t.disc(cy, cx, 4.5, GRATE); t.disc(cy, cx, 2.4, GLOW)
	t.rect(cy, cx - 11, cy, cx - 8, GRATE)
	for dy, dx in ((1, 0), (-1, 0), (0, 1), (0, -1)):
		for k in range(-2, 3):
			y, x = cy + dy * 10 + (k if dx else 0) * .5, cx + dx * 20 + (k if dy else 0)
			for s in (0, 1): t.put(y - dy * s, x - dx * s, GRATE)
	for a in range(12):
		y, x = cy + 7.4 * math.sin(a * math.pi / 6 + .26), cx + 14.8 * math.cos(a * math.pi / 6 + .26)
		if a % 3 != 1: t.put(y, x, MACHINE)
	t.post(cy + 7, cx + 1, 'worker'); t.post(cy - 7, cx - 2, 'worker'); t.post(cy + 11, cx - 5, 'police')
	# what belongs to it stands around it
	t.block(4, 140, 10, 152, [(146, 27)], 's', roof=DOMETOP) # the tower
	t.dome(20, 177, 3, 35, 'w'); t.dome(28, 177, 3, 33, 'w'); t.dome(36, 177, 3, 28, 'w')
	t.dome(9, 124, 3, 8, 's')
	# the medics
	t.clinic(47, 120, 1, 4, 'n'); t.dome(50, 138, 3, 31, 'n'); t.dome(50, 154, 3, 34, 'n'); t.dome(50, 170, 3, 4, 'n')
	# bars, a stage, and water
	t.inn(47, 46, 53, 58, 52, 'n'); t.dome(49, 68, 2.6, 29, 'n'); t.dome(49, 82, 2.6, 36, 'n'); t.block(47, 92, 52, 106, [(99, 32)], 'n')
	t.rect(44, 96, 45, 102, DIRT); t.post(45, 97, 'musician'); t.post(45, 101, 'musician')
	t.dome(33, 42, 2.6, 37, 's'); 
	for k in range(3): t.put(31 + k, 34, TANK)
	t.post(39, 40, 'vendor'); t.stall(41, 66); t.stall(41, 96)
	# the yard with everything that nobody could repair
	t.frame(8, 24, 26, 48, FENCE_H, FENCE_V, POST); t.rect(9, 25, 25, 47, DIRT)
	t.rect(26, 34, 26, 38, DIRT); t.rect(15, 48, 17, 48, DIRT)
	for k in range(38): t.put(t.r.randint(10, 23), t.r.randint(26, 46), SCRAP)
	for k in range(9): t.put(t.r.randint(10, 23), t.r.randint(26, 46), SPEEDER)
	for y, w in ((13, 5), (14, 7), (15, 4)):
		for x in range(-w, w + 1): t.put(y, 36 + x, OLDHULL)
	t.rect(19, 24, 25, 32, DIRT); t.dome(22, 29, 2.4, 6, 'e'); t.rect(22, 34, 26, 36, DIRT)
	t.rect(16, 40, 17, 48, DIRT); t.rect(17, 36, 22, 38, DIRT); t.post(24, 40, 'worker'); t.post(12, 28, 'vendor')
	t.dome(57, 90, 2.6, 22, 'n')
	for y, x in ((58, 44), (58, 64), (59, 126), (6, 60), (10, 162)): t.hut(y, x, 2.4, 'n' if y > 40 else 's', who='worker')
	# the line that brings the power to the farms
	for x in range(8, 190, 12): t.put(56 + 2.5 * math.sin(x / 25), x, MACHINE) if t.free(int(55 + 2.5 * math.sin(x / 25)), x - 1, int(58 + 2.5 * math.sin(x / 25)), x + 1, (None, DIRT)) else None
	for y in range(8, 60, 7): t.put(y, 190, VAPORATOR)
	for y, x in ((34, 6), (28, 8), (22, 6), (16, 9)): t.put(y, x, VAPORATOR)
	# an old shaft in the rocks
	t.rocks(10, 180, 5, CLIFF); t.disc(10, 180, 1.8, DIRT); t.road([(10, 180), (14, 184), (20, 184)], 1, DIRT, (None, SAND, DIRT, CLIFF)); t.put(10, 180, STAIRS)
	for x in (46, 62, 78, 94, 112, 130, 148, 166): t.put(46 if x < 118 else 45, x + 2, LAMP) if t.at(46 if x < 118 else 45, x + 2) in (None, DIRT) else None
	return t, 't_gondol.txt', 'tosche', list(range(9)) + [12, 22] + list(range(27, 38)) + [56], 3, 'Tosche Station'


def eisley():
	"""The wheel of the old quarter around the wreck of the Dowager Queen, and docking bays everywhere"""
	t = Town(94)
	cy, cx = 33, 74
	pol = lambda r, a: (cy + r * math.sin(a), cx + 2 * r * math.cos(a))
	R = ((5.4, 7.0), (14.0, 15.8), (24.0, 25.6)) # the ring streets
	t.disc(cy, cx, R[2][1], PAVED, R[2][0])
	t.disc(cy, cx, R[1][1], PAVED, R[1][0])
	t.disc(cy, cx, R[0][1], PAVED)
	for k in range(8): t.road([pol(6, k * math.pi / 4), pol(25, k * math.pi / 4)], .9, PAVED)
	# streets to the newer parts
	t.road([(33, 124), (33, 196)], 1.5, PAVED); t.road([(33, 24), (33, 1)], 1.2, PAVED)
	t.road([(16, 110), (13, 130), (13, 192)], 1.1, PAVED); t.road([(50, 110), (52, 130), (52, 192)], 1.1, PAVED); t.road([(13, 158), (52, 158)], 1.1, PAVED)
	t.road([(1, 74), (8, 74)], 1.2, PAVED); t.road([(58, 74), (64, 74)], 1.2, PAVED)
	# the wreck: the first ship that ever came here, they say
	t.disc(cy, cx, 5.4, DIRT)
	for y, a, b in ((-2, -6, 3), (-1, -10, 7), (0, -11, 9), (1, -8, 10), (2, -3, 5)):
		for x in range(a, b + 1): t.put(cy + y, cx + x, OLDHULL)
	for y, x in ((-1, 3), (0, 3), (0, 4), (1, 4), (0, -4), (1, -4)): t.put(cy + y, cx + x, SCRAP)
	for y, x in ((-3, -7), (3, 8), (-3, 6), (3, -8), (4, 0)): t.put(cy + y, cx + x, SCRAP)
	t.post(cy + 4, cx - 5, 'guest'); t.post(cy - 4, cx + 1, 'guest')
	# inside of the wheel: one house in each sector of the inner ring, two in the outer one
	inner = (1, 4, 0, 5, 2, 14, 8, 3)
	for k in range(8):
		y, x = pol(10.6, (k + .5) * math.pi / 4); y, x = int(round(y)), int(round(x))
		out = ('w', 'n', 'n', 'e', 'e', 's', 's', 'w')[k]
		if inner[k] == 3: t.clinic(y - 2, x - 4, 1, 4, 's')
		else: t.dome(y, x, 2.5, inner[k], out)
	outer = (56, 13, 15, 19, None, 18, 6, None, 21, None, 11, 16, None, 17, 20, None)
	for k in range(16):
		a = (k + .5) * math.pi / 8 + (.02 if k % 2 == 0 else -.02)
		y, x = pol(20, a); y, x = int(round(y)), int(round(x))
		s, c = math.sin(a), math.cos(a)
		inside = k % 3 == 0
		out = ('n' if s > 0 else 's') if abs(s) > .5 else ('w' if c > 0 else 'e')
		if inside: out = {'n': 's', 's': 'n', 'e': 'w', 'w': 'e'}[out]
		if outer[k] is None: t.hut(y, x, 2.5, out)
		else: t.dome(y, x, 2.5, outer[k], out)
	for k in range(24):
		y, x = pol(17.3 if k % 2 else 22.6, k * math.pi / 12 + .13)
		if t.free(int(y) - 1, int(x) - 1, int(y) + 1, int(x) + 1, (None, SAND)): t.put(y, x, t.r.choice((VAPORATOR, SPEEDER, BARREL, CRATE)))
	# the cantina at the main street, with a queue in front of it
	t.inn(24, 126, 30, 140, 133, 's'); t.put(31, 129, LAMP); t.put(31, 137, LAMP)
	for x in (129, 131, 136): t.post(32, x, 'guest')
	t.post(31, 135, 'police')
	t.dome(21, 148, 3, 22, 's'); t.dome(40, 134, 3, 48, 'n')
	# docking bays
	t.bay(42, 176, 7, 'n', 'ship'); t.shop(42, 163, 81, 'w') # Docking Bay 94
	t.rect(42, 160, 42, 162, ROCKY)
	t.bay(23, 176, 6, 's', 'crates')
	t.bay(6, 122, 4, 's', 'speeders'); t.bay(7, 146, 4.4, 's', 'scrap'); t.bay(7, 176, 4.4, 's', 'ship')
	t.bay(59, 128, 4.4, 'n', 'crates'); t.bay(59, 150, 4.4, 'n', 'ship'); t.bay(60, 172, 4, 'n', 'scrap')
	t.bay(7, 14, 4.4, 'e', 'scrap'); t.bay(58, 14, 4.8, 'e', 'speeders'); t.bay(41, 151, 4, 's', 'crates')
	t.bay(22, 10, 3.6, 's', 'empty')
	# the market between the wheel and the bays
	for k, x in enumerate(range(128, 156, 7)): t.stall(35, x)
	for x in (164, 171, 178, 185): t.stall(35 if x < 170 else 31, x)
	for x in (166, 180, 188): t.post(33, x, 'guest')
	t.post(34, 124, 'police'); t.post(14, 100, 'droid'); t.post(12, 156, 'police')
	# stables: the gate stays closed, because nobody can push an eopie aside. The stableman is in front of it
	t.frame(42, 4, 50, 22, BARS_H, BARS_V, BARS_O); t.rect(43, 5, 49, 21, PEN); t.put(42, 11, BARS_O); t.put(42, 15, BARS_O)
	for x in (6, 9, 18): t.put(49, x, BARREL)
	for y, x in ((44, 7), (47, 10), (45, 13), (47, 16), (44, 19)): t.post(y, x, 'eopie')
	t.post(40, 13, 'worker')
	for y, x in ((5, 34), (6, 50), (60, 36), (61, 52), (5, 98), (59, 190), (5, 191)): t.hut(y, x, 2.6, 's' if y < 33 else 'n')
	for y in range(18, 50, 6): t.put(y, 194, VAPORATOR)
	t.rocks(28, 9, 1.6)
	# a bay that the desert has taken back, with a hole in its floor
	t.bay(59, 107, 3.6, 'n', 'empty', DIRT); t.put(60, 107, STAIRS); t.put(58, 104, SCRAP); t.put(60, 110, SCRAP)
	for x in range(30, 196, 18):
		if t.at(31, x) is None: t.put(31, x, LAMP)
	return t, 't_minas.txt', 'eisley', list(range(9)) + [11] + list(range(13, 23)) + [48, 56, 81], 3, 'Mos Eisley'


def jawas():
	"""Sandcrawlers in a ring, and in the middle everything that they want to get rid of"""
	t = Town(1138)
	cy, cx = 33, 99
	t.disc(cy, cx, 16, DIRT, wide=3.3)
	def crawler(y, x, w, h, stores, out, nose=1, hold=False):
		"""w columns, h rows; its nose shows to the right (1) or to the left (-1)"""
		x1, y1 = x - w // 2, y - h // 2
		t.rect(y1 - 1, x1 - 2, y1 + h, x1 + w + 1, None)
		for i in range(h):
			cut = max(0, abs(i - (h - 1) / 2) - .5) * 1.6
			for k in range(w):
				if (k >= w - cut if nose > 0 else k < cut): continue
				t.put(y1 + i, x1 + k, HULL)
		for k in range(2, w - 4):
			for row in (y1 - 1, y1 + h):
				t.put(row, x1 + (k if nose > 0 else w - 1 - k), TREADS)
		if hold: # the back door is open
			a, b = (x1 + 3, x1 + w - 7) if nose > 0 else (x1 + 6, x1 + w - 4)
			t.rect(y1 + 1, a, y1 + h - 2, b, GRATE)
			for i in range(y1 + 2, y1 + h - 2):
				for k in range(a + 2, b):
					if t.r.random() < .28: t.put(i, k, t.r.choice((CRATE, SCRAP, MACHINE)))
			t.rect(y, a, y, b, GRATE)
		row, k = (y1 + h, 1) if out == 's' else (y1 - 1, -1)
		for i, s in stores:
			t.shop(row - k, x1 + i, s, out); t.put(row, x1 + i, DIRT); t.put(row + k, x1 + i, DIRT)
			for a in (-1, 1): t.put(row, x1 + i + a, HULL)
		if hold:
			t.rect(min(row, row - k * 2), x1 + w // 2, max(row, row - k * 2), x1 + w // 2 + 1, GRATE)
			t.post(y, x1 + w // 2 + 3, 'worker')
	def tall(y, x, w, h, stores, out, nose=1):
		"""the same, but it shows up or down"""
		x1, y1 = x - w // 2, y - h // 2
		t.rect(y1 - 1, x1 - 3, y1 + h, x1 + w + 2, None)
		for i in range(h):
			cut = max(0, (i - h + 3 if nose > 0 else 2 - i)) * 2
			for k in range(cut, w - cut): t.put(y1 + i, x1 + k, HULL)
			if 1 < i < h - 2:
				for k in (x1 - 2, x1 - 1, x1 + w, x1 + w + 1): t.put(y1 + i, k, TREADS)
		for i, s in stores:
			c = x1 + w - 1 if out == 'e' else x1
			d = 1 if out == 'e' else -1
			t.shop(y1 + i, c, s, out)
			for a in (1, 2): t.put(y1 + i, c + d * a, DIRT)
			for j in (-1, 1): t.put(y1 + i + j, c + d, HULL); t.put(y1 + i + j, c + d * 2, HULL)
	# the ring
	crawler(9, 56, 30, 7, [(8, 0), (20, 1)], 's', -1)
	crawler(7, 100, 36, 8, [(10, 24), (17, 127), (24, 56)], 's', 1)      # the clan's fortress. 127 = parts for lightsabers
	crawler(10, 144, 30, 7, [(8, 2), (19, 5)], 's', 1, True)
	tall(24, 176, 14, 14, [(4, 8), (9, 25)], 'w', 1)
	tall(44, 178, 14, 14, [(4, 16), (9, 23)], 'w', -1)
	crawler(57, 142, 30, 7, [(8, 6), (20, 21)], 'n', 1)
	crawler(59, 98, 32, 7, [(8, 11), (22, 22)], 'n', -1, True)
	crawler(56, 54, 30, 7, [(8, 26), (20, 4)], 'n', -1)
	# the seventh is a cantina, and the medics have their own dome
	t.rect(38, 14, 48, 30, None); t.rect(38, 14, 47, 28, HULL); t.inn(39, 15, 46, 27, 43, 'e')
	for x in range(13, 28): t.put(37, x, TREADS); t.put(48, x, TREADS)
	t.put(43, 28, DIRT); t.put(43, 29, DIRT); t.put(43, 27, SHOP, 7)
	t.clinic(20, 16, 1, 4, 's')
	t.hut(22, 34, 2.6, 'e', who='medic')
	# the middle: a fire, stalls around it
	t.disc(cy, cx, 1, FIRE); t.disc(cy, cx, 2.4, None, 1)
	for a in range(10):
		y, x = cy + 6.6 * math.sin(a * math.pi / 5), cx + 20 * math.cos(a * math.pi / 5)
		t.stall(int(round(y)), int(round(x)))
	for y, x in ((30, 94), (36, 104), (30, 105), (36, 93)): t.post(y, x, 'guest'); 
	for y, x in ((31, 90), (35, 108)): t.put(y, x, BENCH)
	# pens for droids
	for y, x in ((20, 72), (20, 124), (46, 74), (45, 122)):
		t.rect(y - 2, x - 8, y + 2, x + 8, DIRT); t.frame(y - 2, x - 8, y + 2, x + 8, BARS_H, BARS_V, BARS_O)
		gate = y + 2 if y < 33 else y - 2
		t.rect(gate, x - 1, gate, x + 1, DIRT)
		for k in (-6, -4, 4, 6): t.put(y - 1, x + k, MACHINE)
		t.post(y, x - 4, 'droid'); t.post(y, x + 3, 'droid'); t.put(y + 1, x + 6, SCRAP)
		t.post(gate + (1 if y < 33 else -1), x + 3, 'vendor')
	t.post(18, 100, 'police'); t.post(33, 164, 'police'); t.post(33, 36, 'police'); t.post(48, 98, 'police')
	# heaps
	for y, x, n in ((33, 60, 16), (33, 140, 16), (28, 152, 9), (39, 48, 9), (18, 46, 7), (50, 30, 8), (17, 158, 7), (51, 160, 7)):
		for _ in range(n): 
			a, b = y + int(t.r.gauss(0, 1.3)), x + int(t.r.gauss(0, 3.5))
			if t.free(a, b, a, b, (None, DIRT)): t.put(a, b, SCRAP)
	# the old wreck of a crawler, half in the sand. Something has dug a hole below it
	t.rect(9, 12, 13, 36, None)
	for y, a, b in ((9, 16, 26), (10, 13, 30), (11, 12, 33), (12, 14, 31), (13, 18, 24)):
		for x in range(a, b + 1): t.put(y, x, OLDHULL if t.r.random() < .85 else SCRAP)
	t.rect(11, 20, 11, 34, DIRT); t.put(11, 20, STAIRS); t.put(11, 24, DIRT)
	for y, x, r in ((4, 180, 3), (62, 8, 3), (61, 188, 3), (5, 10, 2.5), (33, 6, 2)): t.rocks(y, x, r)
	for y, x, r in ((8, 184, 4), (54, 8, 4), (28, 190, 4), (60, 118, 3), (4, 78, 3), (30, 10, 4)): t.dune(y, x, r)
	t.strew(12, VAPORATOR, 4, 4, 61, 193, (None,), 2)
	for y, x in ((26, 80), (26, 118), (40, 80), (40, 118)): t.put(y, x, LAMP)
	return t, 't_lorien.txt', 'jawas', list(range(9)) + [11, 16, 21, 22, 23, 24, 25, 26, 56, 127], 3, 'Jawa Trading Camp'


def espa():
	"""One street winds from end to end: through the crater with the old city, past the quarters, to the arena"""
	t = Town(1999)
	street = lambda x: 33 - 15 * math.sin(2 * math.pi * (x - 16) / 112)
	path = [(street(x), x) for x in range(16, 197, 3)]
	path = [(33, 1), (33, 16)] + [p for p in path if p[1] < 172] + [(30, 178), (33, 188), (33, 196)]
	# the crater
	t.disc(33, 72, 13.4, CLIFF, wide=2.0); t.disc(33, 72, 12.2, ROCKY, wide=2.0)
	for a in (0, math.pi): t.road([(33 + 14.5 * math.sin(a), 72 + 29 * math.cos(a)), (33 + 9 * math.sin(a), 72 + 18 * math.cos(a))], 1.4, ROCKY, (None, SAND, CLIFF, DIRT))
	t.road(path, 1.5, ROCKY, (None, SAND, DIRT, CLIFF))
	t.disc(33, 72, 2.4, DIRT); t.put(33, 72, STATUE)
	for k in range(6): t.put(33 + 3.6 * math.sin(k * math.pi / 3 + .5), 72 + 7.2 * math.cos(k * math.pi / 3 + .5), (BENCH, LAMP)[k % 2])
	t.dome(25, 66, 2.6, 56, 's'); t.dome(25, 82, 2.6, 8, 's'); t.dome(41, 64, 2.6, 1, 'n'); t.dome(41, 80, 2.6, 20, 'n')
	t.post(30, 74, 'guest'); t.post(36, 68, 'musician'); t.post(35, 76, 'police'); t.stall(37, 84); t.stall(29, 60)
	# the street
	def beside(x, up, gap=3):
		ys = [street(k) for k in range(x - 6, x + 7)]
		return int(min(ys)) - gap if up else int(math.ceil(max(ys))) + gap
	for x, store, up in ((26, 0, True), (44, 2, True), (36, 4, False), (100, 6, False), (118, 17, True)):
		y = beside(x, up)
		t.dome(y - 2 if up else y + 2, x, 2.6, store, 's' if up else 'n')
	y = beside(142, True); t.block(y - 4, 134, y, 150, [(138, 19)], 's'); t.clinic(y - 4, 154, 1, 4, 's')
	t.inn(beside(168, True, 5) - 5, 164, beside(168, True, 5), 176, 169, 's')
	for x in range(20, 190, 13):
		if 46 < x < 98: continue
		y = int(street(min(x, 172)))
		for s in (-1, 1):
			if t.free(y + 2 * s, x - 2, y + 2 * s, x + 2, (None, SAND, ROCKY)) and t.r.random() < .7: t.stall(y + 2 * s, x)
	for x in (22, 50, 108, 130, 150, 164): t.post(street(x), x, 'guest'); 
	t.post(street(124), 124, 'police'); t.post(33, 12, 'police'); t.post(street(160) + 1, 160, 'droid')
	# the slave quarters: cells on cells
	for row, y in enumerate((4, 9, 14)):
		for k in range((6, 5, 5)[row]):
			x = 90 + k * 8 + (row % 2) * 4
			t.room(y, x, y + 3, x + 6, [(y + 3, x + 2 + k % 3)], who='guest' if t.r.random() < .55 else None,
				things=((y + 1, x + 1, BED), (y + 1, x + 5, t.r.choice((BED, TABLE, CRATE, MACHINE)))), wall=t.r.choice((WHITE, WALL)))
	t.post(8, 88, 'guest'); t.post(18, 100, 'guest'); t.post(13, 88, 'droid')
	# the junkyard, and its owner's shop
	t.frame(46, 18, 62, 58, FENCE_H, FENCE_V, POST); t.rect(47, 19, 61, 57, DIRT); t.rect(46, 34, 46, 38, DIRT)
	for _ in range(60): t.put(t.r.randint(49, 60), t.r.randint(20, 56), SCRAP)
	for _ in range(8): t.put(t.r.randint(49, 60), t.r.randint(20, 56), t.r.choice((SPEEDER, CRATE, MACHINE)))
	for y, w in ((56, 6), (57, 8), (58, 4)):
		for x in range(-w, w + 1): t.put(y, 47 + x, OLDHULL)
	t.put(55, 26, PODRACER); t.put(55, 27, PODRACER); t.put(55, 29, PODRACER)
	t.rect(47, 26, 55, 46, DIRT); t.dome(50, 42, 2.8, 5, 'w'); t.post(49, 34, 'vendor'); t.post(54, 32, 'droid')
	# the arena
	ay, ax = 46, 152
	t.disc(ay, ax, 16, WALL, wide=2.5, where=lambda y, x: y > 29)
	t.disc(ay, ax, 15, SEATS, wide=2.5, where=lambda y, x: y > 30)
	t.disc(ay, ax, 11.4, BARS_O, wide=2.5); t.disc(ay, ax, 10.6, TRACK, wide=2.5); t.disc(ay, ax, 5.6, BARS_O, wide=2.6); t.disc(ay, ax, 4.8, DIRT, wide=2.6)
	for y, x in ((30, 152), (31, 152), (62, 152), (61, 152), (46, 112), (46, 113), (46, 114), (46, 190), (46, 191), (46, 192)):
		for s in range(-3, 4): t.put(y + (s * .4 if y == 46 else 0), x + (s if y != 46 else 0), SEATS)
	for a in (0, math.pi, math.pi / 2, -math.pi / 2): # ways to the track
		for r in (11, 11.4, 5.2, 5.6):
			for s in (-2, -1, 0, 1, 2): t.put(ay + r * math.sin(a) + (s * .5 if abs(math.cos(a)) > .5 else 0), ax + 2.5 * r * math.cos(a) + (s if abs(math.sin(a)) > .5 else 0), TRACK if r > 8 else DIRT)
	for y, x in ((44, 128), (47, 129), (45, 134)): t.put(y, x, PODRACER); t.put(y, x + 1, PODRACER); t.put(y, x + 3, PODRACER); t.post(y + 1, x, 'racer' if y == 44 else 'worker')
	t.room(44, 146, 48, 158, [(48, 152)], GRATE, WALL, ((45, 148, MACHINE), (45, 156, MACHINE), (46, 150, TABLE)), 'guest') # the announcers
	for a in range(16):
		y, x = ay + 13 * math.sin(a * math.pi / 8 + .2), ax + 32.5 * math.cos(a * math.pi / 8 + .2)
		if t.at(y, x) == SEATS: t.post(y, x, 'guest')
	for x in range(131, 176, 11): t.post(34, x, 'guest'); t.post(58, x, 'guest')
	t.road([(street(150) + 2, 152), (30, 152)], 1.2, ROCKY)
	# more houses
	for y, x, o in ((8, 30, 's'), (7, 48, 's'), (12, 64, 's'), (55, 72, 'n'), (58, 88, 'n'), (60, 106, 'n'), (6, 144, 's'), (5, 186, 's'), (26, 188, 's'), (24, 10, 's')): t.hut(y, x, 2.6, o)
	# the mine in the hills behind the town
	t.rocks(55, 7, 5, CLIFF); t.disc(55, 7, 1.7, DIRT); t.road([(55, 8), (51, 11), (46, 10), (34, 10)], 1, DIRT, (None, SAND, DIRT, CLIFF)); t.put(55, 7, STAIRS)
	t.dome(42, 18, 2.4, 59, 'w')
	for y, x, r in ((5, 6, 3), (61, 122, 2), (15, 190, 3), (62, 194, 2)): t.rocks(y, x, r)
	t.strew(16, VAPORATOR, 4, 4, 61, 193, (None,), 2); t.strew(5, SPEEDER, 10, 10, 50, 190, (None, ROCKY), 1)
	return t, 't_khazad.txt', 'espa', list(range(9)) + [17, 19, 20, 56, 59], 3, 'Mos Espa'


def main():
	out = ['# File: npc_posts.txt', '#', '# Who stands where in the towns of Tatooine. Drawn by tools/towns/make.py: change it there.', '# A:town:row:column:job     (towns and jobs: see npc_info.txt)', '']
	for f in (anchorhead, tosche, eisley, jawas, espa):
		t, file, name, stores, stairs, title = f()
		t.write(file, name, stores, stairs, title)
		out += ['A:%s:%d:%d:%s' % (name, y, x, job) for y, x, job in t.posts] + ['']
		print('%-10s %d stores, %d people' % (name, len(stores), len(t.posts)))
	open(os.path.join(GAME, 'npc_posts.txt'), 'w', newline='\n').write('\n'.join(out))


if __name__ == '__main__': main()
