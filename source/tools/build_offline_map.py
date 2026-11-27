#!/usr/bin/env python3
"""Build one local NAVMAP pack from an OpenStreetMap PBF (requires pyosmium)."""
import argparse
from collections import Counter, defaultdict
import json
import math
from pathlib import Path
import re
import struct
import unicodedata

import osmium

LAT, LON, RADIUS = 11.6862222222, 108.3364722222, 20_000
METERS = 6371000 * math.pi / 180
LON_SCALE = METERS * math.cos(math.radians(LAT))
ROAD_STYLES = {
    "motorway": 7, "motorway_link": 6, "trunk": 7, "trunk_link": 6,
    "primary": 7, "primary_link": 6, "secondary": 6, "secondary_link": 5,
    "tertiary": 5, "tertiary_link": 4, "unclassified": 4, "residential": 4,
    "living_street": 4, "service": 3, "track": 3, "path": 2, "footway": 2,
    "steps": 2, "cycleway": 2, "pedestrian": 2, "bridleway": 2, "road": 3,
}
SPEED = {"trunk": 55, "primary": 48, "secondary": 42, "tertiary": 35,
         "unclassified": 26, "residential": 23, "living_street": 15, "service": 14,
         "track": 12, "trunk_link": 35, "primary_link": 33, "secondary_link": 28,
         "tertiary_link": 23, "road": 15}
ALLOWED = {"yes", "designated", "permissive", "official"}
DENIED = {"no", "private", "agricultural", "forestry", "delivery", "destination",
          "customers", "permit", "discouraged"}
PAD = 1.5
R2 = RADIUS * RADIUS
POI_TAGS = [
    ("amenity", {"fuel", "charging_station"}),
    ("amenity", {"hospital", "clinic", "doctors", "pharmacy"}),
    ("amenity", {"restaurant", "cafe", "fast_food", "food_court", "marketplace"}),
    ("tourism", {"attraction", "viewpoint", "hotel", "guest_house", "camp_site", "museum", "picnic_site"}),
    ("amenity", {"school", "university", "college", "kindergarten"}),
]
PLACES = {"city", "town", "village", "hamlet", "suburb", "neighbourhood", "quarter", "locality"}


def name(tags):
    return tags.get("name:vi") or tags.get("name") or ""


def label(value, limit=67):
    value = unicodedata.normalize("NFC", " ".join(value.split()))
    return value.replace("\x00", "").encode()[:limit].decode("utf-8", "ignore")


def poi_type(tags):
    if tags.get("place") in PLACES:
        return 0
    for i, (tag, values) in enumerate(POI_TAGS, 1):
        if tags.get(tag) in values:
            return i
    if any(tags.get(k) for k in ("shop", "office", "amenity", "tourism", "historic", "leisure")):
        return 6
    return None


def access(tags):
    return next((tags[k] for k in ("motorcycle", "motor_vehicle", "vehicle", "access") if k in tags), "")


def inside(p):
    return p[0] * p[0] + p[1] * p[1] <= R2


def clip(a, b):
    if inside(a) and inside(b):
        return a, b, True, True
    dx, dy = b[0] - a[0], b[1] - a[1]
    length = dx * dx + dy * dy
    if not length:
        return None
    along = a[0] * dx + a[1] * dy
    disc = along * along - length * (a[0] * a[0] + a[1] * a[1] - R2)
    if disc <= 0:
        return None
    lo, hi = max(0, (-along - math.sqrt(disc)) / length), min(1, (-along + math.sqrt(disc)) / length)
    if hi <= lo:
        return None
    return ((a[0] + dx * lo, a[1] + dy * lo), (a[0] + dx * hi, a[1] + dy * hi),
            lo == 0, hi == 1)


def quantize(point):
    x, y = map(round, point)
    # Keep rounded vertices within the declared circle as well.
    while x*x + y*y > R2:
        if abs(x) >= abs(y):
            x -= 1 if x > 0 else -1
        else:
            y -= 1 if y > 0 else -1
    return x, y


def directions(tags):
    highway = tags.get("highway", "")
    if highway not in SPEED or access(tags) in DENIED or tags.get("area") == "yes":
        return 0
    if highway == "track" and access(tags) not in ALLOWED and tags.get("surface") not in {
        "asphalt", "concrete", "concrete:plates", "paving_stones", "paved", "compacted"
    }:
        return 0
    if tags.get("service") in {"driveway", "parking_aisle", "emergency_access"} and access(tags) not in ALLOWED:
        return 0
    desc = tags.get("oneway:motorcycle", tags.get("oneway:motor_vehicle", tags.get("oneway")))
    if desc is None and tags.get("junction") in {"roundabout", "circular"}:
        desc = "yes"
    if desc in {"yes", "true", "1"}:
        return 1
    if desc == "-1":
        return -1
    return 2 if desc in {None, "no", "0", "false"} else 0


class Nodes(osmium.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.locations = {}
        self.pois = []
        self.barriers = set()

    def node(self, node):
        lat = node.location.lat
        if abs(lat - LAT) > PAD * RADIUS / METERS:
            return
        lon = node.location.lon
        if abs(lon - LON) > PAD * RADIUS / LON_SCALE:
            return
        p = ((lon - LON) * LON_SCALE, (lat - LAT) * METERS)
        self.locations[node.id] = p
        tags = node.tags
        if (tags.get("barrier") in {"bollard", "block", "gate", "lift_gate", "cycle_barrier",
                                   "jersey_barrier", "chain", "swing_gate", "motorcycle_barrier"}
            and access(tags) not in ALLOWED):
            self.barriers.add(node.id)
        if tags.get("name") or tags.get("name:vi"):
            cat = poi_type(tags)
            if cat is not None and inside(p):
                self.pois.append((*quantize(p), cat, label(name(tags))))


class Ways(osmium.SimpleHandler):
    def __init__(self, nodes):
        super().__init__()
        self.nodes = nodes
        self.segments = set()
        self.points = []
        self.by_id = {}
        self.arcs = defaultdict(list)
        self.names = {"": 0}
        self.relations = []
        self.way_ids = set()
        self.unhandled = Counter()

    def vertex(self, loc, node_id=None):
        if node_id is not None and node_id in self.by_id:
            return self.by_id[node_id]
        n = len(self.points)
        self.points.append(quantize(loc))
        if node_id is not None:
            self.by_id[node_id] = n
        return n

    def add_arc(self, frm, to, speed, label_id, way):
        a, b = self.points[frm], self.points[to]
        # Tenths of a second. No edge is faster than 70 km/h.
        cost = max(1, math.ceil(math.hypot(a[0]-b[0], a[1]-b[1]) * 36 / speed))
        self.arcs[frm].append((to, cost, label_id, way))
        self.way_ids.add(way)

    def way(self, way):
        tags = way.tags
        road = tags.get("highway")
        style = ROAD_STYLES.get(road)
        cls = poi_type(tags) if name(tags) else None
        if style is None:
            if tags.get("waterway") in {"river", "stream", "canal", "drain"} or tags.get("natural") == "water" or tags.get("landuse") == "reservoir":
                style = 0
            elif tags.get("natural") in {"wood", "scrub"} or tags.get("landuse") in {"forest", "orchard", "meadow"} or tags.get("leisure") == "park":
                style = 1
            elif tags.get("railway") in {"rail", "narrow_gauge"}:
                style = 8
            elif cls is None:
                return
        refs = [(n.ref, self.nodes.locations.get(n.ref)) for n in way.nodes]
        if cls is not None:
            coords = [p for _, p in (refs[:-1] if len(refs) > 2 and refs[0][0] == refs[-1][0] else refs) if p is not None]
            if coords:
                p = (sum(x for x, _ in coords) / len(coords), sum(y for _, y in coords) / len(coords))
                if inside(p):
                    self.nodes.pois.append((*quantize(p), cls, label(name(tags))))
        if style is None:
            return
        direction = directions(tags)
        speed = SPEED.get(road, 15)
        speed_str = tags.get("maxspeed", "")
        if re.fullmatch(r"[0-9]{1,3}", speed_str) and int(speed_str) > 0:
            speed = min(speed, int(speed_str))
        surface = tags.get("surface", "")
        if surface in {"unpaved", "gravel", "dirt", "earth", "mud", "ground", "sand"}:
            speed = min(speed, 15)
        street = label(name(tags) or tags.get("ref", ""))
        label_id = None
        for (aid, a), (bid, b) in zip(refs, refs[1:]):
            if a is None or b is None:
                continue
            cut = clip(a, b)
            if cut is None:
                continue
            u, v, u_full, v_full = cut
            q, r = quantize(u), quantize(v)
            if q != r:
                lo, hi = sorted([q, r])
                self.segments.add((style, *lo, *hi))
            if not direction or q == r or aid in self.nodes.barriers or bid in self.nodes.barriers:
                continue
            if label_id is None:
                label_id = self.names.setdefault(street, len(self.names))
            begin = self.vertex(u, aid if u_full else None)
            end = self.vertex(v, bid if v_full else None)
            spans = max(1, math.ceil(math.hypot(v[0]-u[0], v[1]-u[1]) / 65))
            chain = [begin]
            for j in range(1, spans):
                chain.append(self.vertex((u[0]+(v[0]-u[0])*j/spans, u[1]+(v[1]-u[1])*j/spans)))
            chain.append(end)
            for s, t in zip(chain, chain[1:]):
                if direction in (1, 2):
                    self.add_arc(s, t, speed, label_id, way.id)
                if direction in (-1, 2):
                    self.add_arc(t, s, speed, label_id, way.id)

    def relation(self, relation):
        tags = relation.tags
        if tags.get("type") not in {"restriction", "restriction:motorcycle", "restriction:motor_vehicle"}:
            return
        members = list(relation.members)
        sources = [m.ref for m in members if m.role == "from" and m.type == "w"]
        targets = [m.ref for m in members if m.role == "to" and m.type == "w"]
        if not any(fr in self.way_ids for fr in sources) or not any(to in self.way_ids for to in targets):
            return
        rule = tags.get("restriction:motorcycle") or tags.get("restriction:motor_vehicle")
        if not rule:
            if {"motorcycle", "motor_vehicle", "vehicle"} & set(re.split(r"[; ,]+", tags.get("except", ""))):
                return
            rule = tags.get("restriction")
        if not rule or not rule.startswith(("no_", "only_")):
            self.unhandled["conditional or unsupported"] += 1
            return
        via = [m.ref for m in members if m.role == "via" and m.type == "n"]
        if len(via) != 1:
            self.unhandled["via-way"] += 1
            return
        if via[0] in self.by_id:
            self.relations.append((rule, set(sources), set(targets), self.by_id[via[0]]))


def write_pack(ways, target):
    unique = {}
    for x, y, cat, text in sorted(set(ways.nodes.pois), key=lambda p: (p[2], p[3], p[0], p[1])):
        if text:
            unique.setdefault((cat, text.casefold(), round(x / 35), round(y / 35)), (x, y, cat, text))
    pois = list(unique.values())
    segments = sorted(ways.segments)
    starts, edges = [], []
    inbound = defaultdict(list)
    for source in range(len(ways.points)):
        starts.append(len(edges))
        for to, cost, name_id, way in sorted(set(ways.arcs[source])):
            inbound[to].append((len(edges), source, way))
            edges.append((to, cost, name_id, way))
    starts.append(len(edges))
    forbidden = set()
    for rule, from_ways, to_ways, via in ways.relations:
        for eid, prev, way in inbound[via]:
            if way not in from_ways:
                continue
            for exit_id in range(starts[via], starts[via + 1]):
                node, _, _, exit_way = edges[exit_id]
                matches = exit_way in to_ways and (rule != "no_u_turn" or node == prev)
                if (not matches if rule.startswith("only_") else matches):
                    forbidden.add((eid, exit_id))
    n_s, n_p, n_n, n_e, n_l, n_t = map(len, (segments, pois, ways.points, edges, ways.names, forbidden))
    limits = (210000, 4096, 125000, 260000, 4400, 24000)
    counts = (n_s, n_p, n_n, n_e, n_l, n_t)
    if any(count > cap for count, cap in zip(counts, limits)) or not all(counts[:5]):
        raise ValueError(f"Pack exceeds limits or is incomplete: {counts}")
    with target.open("xb") as out:
        out.write(struct.pack("<4sIii7I", b"NVM1", 1, round(LAT * 1e7), round(LON * 1e7), RADIUS, *counts))
        for style, ax, ay, bx, by in segments:
            out.write(struct.pack("<hhhhBB", ax, ay, bx, by, style, 0))
        for x, y, cat, text in pois:
            out.write(struct.pack("<hhB3x68s", x, y, cat, text.encode()))
        for (x, y), first in zip(ways.points, starts):
            out.write(struct.pack("<hhI", x, y, first))
        for to, cost, name_id, _ in edges:
            out.write(struct.pack("<IHH", to, cost, name_id))
        for text in ways.names:
            out.write(struct.pack("<68s", text.encode()))
        for pair in sorted(forbidden):
            out.write(struct.pack("<II", *pair))
    return {"center": [LAT, LON], "radius_m": RADIUS, "bytes": target.stat().st_size, "segments": n_s,
            "places": n_p, "nodes": n_n, "arcs": n_e, "road_names": n_l,
            "turn_pairs": n_t, "unsupported_turn_relations": dict(ways.unhandled)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    nodes = Nodes()
    nodes.apply_file(str(args.source))
    print(f"Read {len(nodes.locations)} local nodes", flush=True)
    ways = Ways(nodes)
    ways.apply_file(str(args.source))
    print(json.dumps(write_pack(ways, args.output), ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
