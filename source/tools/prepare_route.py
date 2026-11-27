#!/usr/bin/env python3
"""Convert a GPX or validate a route CSV from disk/URL, producing active.csv."""
import argparse
import math
from pathlib import Path
import unicodedata
from urllib.parse import urlsplit
from urllib.request import Request, urlopen
import xml.etree.ElementTree as ET

MAX_INPUT = 8 * 1024 * 1024
MAX_POINTS = 512
MANEUVERS = {"track", "straight", "left", "right", "slight_left", "slight_right",
             "uturn", "arrive"}
Point = tuple[float, float, str, str]


def read_source(source):
    if urlsplit(source).scheme.lower() in {"http", "https"}:
        request = Request(source, headers={"User-Agent": "TranTien-Route-Import/0.3.1"})
        with urlopen(request, timeout=20) as response:
            if urlsplit(response.geturl()).scheme not in {"http", "https"}:
                raise ValueError("Liên kết chuyển hướng sang giao thức không hỗ trợ.")
            data = response.read(MAX_INPUT + 1)
    else:
        with open(source, "rb") as stream:
            data = stream.read(MAX_INPUT + 1)
    if len(data) > MAX_INPUT:
        raise ValueError("File nguồn vượt 8 MiB.")
    return data.decode("utf-8-sig").strip()


def field(value, max_bytes):
    clean = "".join(" " if c == "," or unicodedata.category(c)[0] == "C" else c for c in value)
    clean = unicodedata.normalize("NFC", " ".join(clean.split()))
    return clean.encode()[:max_bytes].decode("utf-8", errors="ignore")


def coords(raw_lat, raw_lon):
    lat, lon = float(raw_lat), float(raw_lon)
    if not (-90 <= lat <= 90 and -180 <= lon <= 180):
        raise ValueError("Tọa độ nằm ngoài phạm vi.")
    return lat, lon


def parse_csv(text):
    name = "Tuyến đường"
    points = []
    for lineno, line in enumerate(text.splitlines(), start=1):
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("name="):
            name = line[5:]
            continue
        try:
            columns = line.split(",", 3)
            lat, lon = coords(*columns[:2])
            turn = columns[2].strip().lower()
            if turn not in MANEUVERS:
                raise ValueError(f"Chỉ dẫn không hỗ trợ: {turn}")
            points.append((lat, lon, turn, columns[3] if len(columns) > 3 else ""))
        except (TypeError, ValueError, IndexError) as error:
            raise ValueError(f"CSV dòng {lineno} không hợp lệ: {error}") from error
    return name, points


def simplify(points, tolerance):
    # Project each point into local meters before computing distance to the chord.
    def error_squared(p, a, b):
        def east(lon, origin):
            return (lon - origin + 180) % 360 - 180

        scale = 111_320 * math.cos(math.radians(a[0]))
        px, py = east(p[1], a[1]) * scale, (p[0] - a[0]) * 110_540
        dx, dy = east(b[1], a[1]) * scale, (b[0] - a[0]) * 110_540
        length = dx * dx + dy * dy
        t = max(0, min(1, (px * dx + py * dy) / length)) if length else 0
        return (px - dx * t) ** 2 + (py - dy * t) ** 2

    # Keep named waypoints and the endpoints.
    anchors = [0, *(i for i in range(1, len(points) - 1) if points[i][3]), len(points) - 1]
    keep = set(anchors)
    todo = list(zip(anchors, anchors[1:]))
    while todo:
        lo, hi = todo.pop()
        split, worst = None, tolerance ** 2
        for i in range(lo + 1, hi):
            dist = error_squared(points[i], points[lo], points[hi])
            if dist > worst:
                split, worst = i, dist
        if split is not None:
            keep.add(split)
            if len(keep) > MAX_POINTS:
                return None
            todo.extend(((lo, split), (split, hi)))
    return [points[i] for i in sorted(keep)]


def parse_gpx(text):
    if "<!DOCTYPE" in text.upper():
        raise ValueError("GPX có DTD không được hỗ trợ.")
    root = ET.fromstring(text)
    if root.tag.rsplit("}", 1)[-1] != "gpx":
        raise ValueError("Link không trả về file GPX hoặc CSV tuyến. Cần link tải trực tiếp.")
    tracks = root.findall("./{*}trk")
    routes = root.findall("./{*}rte")
    if len(tracks) + len(routes) != 1:
        raise ValueError("File GPX cần đúng một track hoặc route.")
    container = (tracks or routes)[0]
    if tracks:
        segments = container.findall("./{*}trkseg")
        if len(segments) != 1:
            raise ValueError("File GPX cần đúng một đoạn track, tránh nối qua đoạn bị đứt.")
        elements = segments[0].findall("./{*}trkpt")
    else:
        elements = container.findall("./{*}rtept")
    points = []
    if len(elements) > 100_000:
        raise ValueError("GPX có quá nhiều điểm; hãy chia thành nhiều file.")
    for element in elements:
        lat, lon = coords(element.get("lat", ""), element.get("lon", ""))
        point = (lat, lon, "track", element.findtext("./{*}name", ""))
        if not points or point[:2] != points[-1][:2]:
            points.append(point)
    if len(points) > MAX_POINTS:
        for tolerance in (3, 5, 8, 12, 20):
            result = simplify(points, tolerance)
            if result is not None and len(result) <= MAX_POINTS:
                points = result
                break
        else:
            raise ValueError("Tuyến vẫn vượt 512 điểm ở sai số 20 m; hãy chia nhỏ.")
    if points:
        lat, lon, _, label = points[-1]
        points[-1] = (lat, lon, "arrive", label or "Điểm đến")
    return container.findtext("./{*}name") or "Tuyến GPX", points


def convert(text, name_override):
    name, points = parse_gpx(text) if text.startswith("<") else parse_csv(text)
    if not 2 <= len(points) <= MAX_POINTS:
        raise ValueError(f"Tuyến cần 2–{MAX_POINTS} điểm, hiện có {len(points)}.")
    rows = [f"name={field(name_override or name, 90)}"]
    rows.extend(f"{lat:.7f},{lon:.7f},{turn},{field(label, 120)}" for lat, lon, turn, label in points)
    return "\n".join(rows) + "\n", len(points)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", help="File GPX/CSV hoặc URL tải trực tiếp (HTTP/HTTPS)")
    parser.add_argument("-o", "--output", type=Path, default=Path("active.csv"))
    parser.add_argument("--name", help="Tên tuyến trên màn hình")
    parser.add_argument("--force", action="store_true", help="Cho phép ghi đè file đầu ra")
    args = parser.parse_args()
    try:
        output, count = convert(read_source(args.source), args.name)
        with args.output.open("w" if args.force else "x", encoding="utf-8", newline="\n") as file:
            file.write(output)
    except (OSError, ValueError, ET.ParseError) as error:
        parser.exit(1, f"Lỗi: {error}\n")
    print(f"Đã tạo {args.output} ({count} điểm). Chép vào /navora/active.csv trên thẻ SD.")


if __name__ == "__main__":
    main()
