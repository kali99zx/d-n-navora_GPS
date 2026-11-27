import http.server
from pathlib import Path
import threading
import unittest
import unicodedata

import prepare_route

ROOT = Path(__file__).resolve().parents[1]


class ImportTests(unittest.TestCase):
    def test_local_gpx(self):
        text = prepare_route.read_source(str(ROOT / "examples/tuyen-mau.gpx"))
        output, count = prepare_route.convert(text, "Đường về của Trần Tiên")
        self.assertEqual(count, 4)
        self.assertIn("name=Đường về của Trần Tiên", output)
        self.assertIn(",track,Nguyễn Tất Thành", output)
        self.assertTrue(output.endswith(",arrive,Điểm đến\n"))

    def test_csv_preserves_turns_and_normalizes_accents(self):
        data = "name=Tuyến thử\n10,106,straight,Đường mới\n10.1,106.1,left,Ngõ nhỏ\n"
        output, count = prepare_route.convert(unicodedata.normalize("NFD", data), None)
        self.assertEqual(count, 2)
        self.assertIn(",left,Ngõ nhỏ", output)
        self.assertTrue(unicodedata.is_normalized("NFC", output))

    def test_reject_bad_and_unknown_sources(self):
        for text in [
            "lat,lon,turn\n10,106,left\n",
            "10,106,uturn\nnan,105.1,arrive\n",
            "10,106,straight\n10.1,106.1,up\n",
            "<html>Tải xuống</html>",
            "<gpx><trk><trkseg /><trkseg /></trk></gpx>",
        ]:
            with self.subTest(text=text), self.assertRaises(ValueError):
                prepare_route.convert(text, None)

    def test_dense_track_keeps_endpoints(self):
        track = "".join(f'<trkpt lat="{10+i/100000:.5f}" lon="106"/>' for i in range(600))
        output, count = prepare_route.convert(f"<gpx><trk><trkseg>{track}</trkseg></trk></gpx>", None)
        self.assertEqual(count, 2)
        self.assertIn("10.0000000,106.0000000,track,", output)
        self.assertIn("10.0059900,106.0000000,arrive,", output)

    def test_url_download_and_conversion(self):
        sample = (ROOT / "examples/tuyen-mau.gpx").read_bytes()

        class Handler(http.server.BaseHTTPRequestHandler):
            def do_GET(self):
                self.send_response(200)
                self.send_header("Content-Length", str(len(sample)))
                self.end_headers()
                self.wfile.write(sample)

            def log_message(self, *_):
                pass

        with http.server.ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
            listener = threading.Thread(target=server.serve_forever, daemon=True)
            listener.start()
            try:
                url = f"http://127.0.0.1:{server.server_port}/route.gpx"
                output, count = prepare_route.convert(prepare_route.read_source(url), None)
                self.assertEqual(count, 4)
                self.assertIn("Buôn Ma Thuột", output)
            finally:
                server.shutdown()
                listener.join()


if __name__ == "__main__":
    unittest.main()
