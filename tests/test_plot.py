#!/usr/bin/env python3
"""tools/plot.py'yi gerçek ve eksik verili loglarla sınar.

Kullanım: test_plot.py <flightlog programı>. matplotlib yoksa 77 ile çıkar; ctest bunu "atlandı" sayar.
"""

import importlib.util
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

# Deponun kök klasörü
REPOSITORY = Path(__file__).resolve().parent.parent
# Sınanan betik
PLOT_SCRIPT = REPOSITORY / "tools" / "plot.py"
# Rotası bilinen SITL logu
SITL_LOG = REPOSITORY / "tests" / "data" / "sitl_small.bin"
# Her PNG dosyasının ilk sekiz baytı
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
# flightlog programının yolu; komut satırından gelir
flightlog_path = ""


def make_mode_only_log():
    """Yalnızca MODE mesajı içeren, GPS'siz ve bataryasız küçük bir log döndürür."""
    # MODE tipini tanımlayan FMT mesajı
    format_message = b"\xa3\x95\x80" + struct.pack(
        "<BB4s16s64s", 150, 14, b"MODE", b"QMBB", b"TimeUS,Mode,ModeNum,Rsn"
    )
    return format_message + b"\xa3\x95\x96" + struct.pack("<QBBB", 1000000, 4, 4, 1)


def make_old_plane_log():
    """2014 tarzı log döndürür: milisaniye zaman, santivolt CURR ve ayrı saatli GPS."""
    # (tip numarası, ad, alan tipleri, alan adları, struct biçimi, mesaj değerleri)
    definitions = [
        (151, b"BARO", b"If", b"TimeMS,Alt", "<If", [(1000, 0.0), (2000, 25.0)]),
        (152, b"CURR", b"Ih", b"TimeMS,Volt", "<Ih", [(1000, 1172), (2000, 1160)]),
        (153, b"GPS", b"BILLfI", b"Status,TimeMS,Lat,Lng,Spd,T", "<BIiifI",
         [(3, 8697800, -353630038, 1491655691, 1.0, 1000), (3, 8698800, -353620038, 1491655691, 5.0, 2000)]),
    ]
    log = b""
    for type_id, name, type_codes, columns, layout, rows in definitions:
        length = 3 + struct.calcsize(layout)
        log += b"\xa3\x95\x80" + struct.pack("<BB4s16s64s", type_id, length, name, type_codes, columns)
        for row in rows:
            log += b"\xa3\x95" + bytes([type_id]) + struct.pack(layout, *row)
    return log


def run_plot(log_path, output_path):
    """Betiği çalıştırır ve sonucunu döndürür."""
    return subprocess.run(
        [sys.executable, str(PLOT_SCRIPT), str(log_path), "--flightlog", flightlog_path, "-o", str(output_path)],
        capture_output=True, text=True, timeout=60, check=False,
    )


class PlotTest(unittest.TestCase):
    """plot.py'nin dışarıdan görülen davranışı."""

    def setUp(self):
        # Test bitince silinen klasör
        temporary_directory = tempfile.TemporaryDirectory()
        self.addCleanup(temporary_directory.cleanup)
        self.directory = Path(temporary_directory.name)
        # Oluşması beklenen görüntü
        self.image_path = self.directory / "ucus.png"

    def test_draws_real_flight(self):
        """Gerçek logdan dolu bir PNG çıkar."""
        result = run_plot(SITL_LOG, self.image_path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertTrue(self.image_path.read_bytes().startswith(PNG_SIGNATURE))
        self.assertGreater(self.image_path.stat().st_size, 10_000)
        self.assertNotIn("veri yok", result.stdout)

    def test_missing_data_is_reported_not_fatal(self):
        """Verisi olmayan panel "veri yok" der, çizim durmaz."""
        log_path = self.directory / "mode_only.bin"
        log_path.write_bytes(make_mode_only_log())
        result = run_plot(log_path, self.image_path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertTrue(self.image_path.read_bytes().startswith(PNG_SIGNATURE))
        for panel in ("İrtifa", "Yer hızı", "Batarya", "Rota"):
            self.assertIn(f"{panel}: veri yok", result.stdout)

    def test_invalid_log_fails_clearly(self):
        """DataFlash olmayan dosyada görüntü oluşmaz ve neden yazılır."""
        log_path = self.directory / "text.bin"
        log_path.write_text("log değil", encoding="utf-8")
        result = run_plot(log_path, self.image_path)
        self.assertEqual(result.returncode, 1)
        self.assertIn("geçerli DataFlash mesajı bulunamadı", result.stderr)
        self.assertNotIn("Traceback", result.stderr)
        self.assertFalse(self.image_path.exists())

    def test_old_log_fields_are_understood(self):
        """2014 ve öncesinin alan adlarıyla dört panel de dolar."""
        log_path = self.directory / "old.bin"
        log_path.write_bytes(make_old_plane_log())
        result = run_plot(log_path, self.image_path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn("veri yok", result.stdout)

    def test_only_png_output_is_accepted(self):
        """PNG olmayan çıktı adı açık bir hatadır; log dosyasının üzerine de yazılmaz."""
        for name in ("ucus.xyz", "ucus.bin", "ucus"):
            result = run_plot(SITL_LOG, self.directory / name)
            self.assertEqual(result.returncode, 1)
            self.assertIn(".png", result.stderr)
            self.assertNotIn("Traceback", result.stderr)

    def test_unexpected_gps_fields_are_treated_as_missing(self):
        """Beklenen alanları olmayan GPS mesajı betiği durdurmaz."""
        # Yalnızca Status alanı olan GPS tipi ve bir mesajı
        format_message = b"\xa3\x95\x80" + struct.pack("<BB4s16s64s", 151, 4, b"GPS", b"B", b"Status")
        log_path = self.directory / "odd_gps.bin"
        log_path.write_bytes(format_message + b"\xa3\x95\x97\x03" + make_mode_only_log())
        result = run_plot(log_path, self.image_path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("Rota: veri yok", result.stdout)


if __name__ == "__main__":
    if importlib.util.find_spec("matplotlib") is None:
        print("matplotlib kurulu değil, test atlandı")
        sys.exit(77)
    flightlog_path = str(Path(sys.argv.pop(1)).resolve())
    unittest.main()
