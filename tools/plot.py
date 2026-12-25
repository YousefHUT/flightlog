#!/usr/bin/env python3
"""Bir uçuş logundan irtifa, yer hızı, batarya ve rota grafiklerini tek PNG olarak çizer.

Veriyi flightlog'un summary ve export komutlarından alır; logu kendisi çözmez.
Özetten farklı olarak yerde geçen süreyi de gösterir.
"""

import argparse
import csv
import io
import json
import math
import subprocess
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402 (arka uç önce seçilmeli)

# Renkler: tek seri olduğu için bütün panellerde aynı mavi, yazılar nötr tonlarda
SERIES_COLOR = "#257de0"
SURFACE_COLOR = "#ffffff"
PRIMARY_TEXT_COLOR = "#191919"
SECONDARY_TEXT_COLOR = "#666666"
GRID_COLOR = "#e6e6e6"
# Bir derece enlemin metre karşılığı (R = 6371 km)
METERS_PER_DEGREE = math.radians(1) * 6371000
# 3B konum kilidini gösteren en küçük GPS durumu
MINIMUM_FIX_STATUS = 3
# Voltaj ekseninin en dar aralığı (V); küçük oynamaların büyük görünmesini önler
MINIMUM_VOLTAGE_SPAN = 1.0


class FlightlogError(RuntimeError):
    """flightlog komutunun bildirdiği hata."""


def run_flightlog(program, *arguments):
    """flightlog'u çalıştırır ve sonucunu döndürür."""
    try:
        return subprocess.run([program, *arguments], capture_output=True, text=True, encoding="utf-8", check=False)
    except OSError as error:
        raise FlightlogError(f"flightlog çalıştırılamadı ({program}): {error.strerror}") from error


def read_summary(program, log_path):
    """Uçuş özetini sözlük olarak döndürür; log okunamıyorsa FlightlogError fırlatır."""
    # summary komutunun sonucu
    result = run_flightlog(program, "summary", log_path, "--json")
    if result.returncode != 0:
        raise FlightlogError(result.stderr.strip())
    return json.loads(result.stdout)


def read_messages(program, log_path, message_name, required_columns):
    """message_name mesajlarını sözlük listesi olarak döndürür.

    Mesaj logda yoksa ya da required_columns alanlarından biri eksikse liste boştur.
    """
    # export komutunun sonucu
    result = run_flightlog(program, "export", log_path, message_name)
    if result.returncode != 0:
        # Özet okunabildiğine göre log sağlam; hiç çıktı yoksa bu mesaj tipi logda yoktur
        if not result.stdout:
            return []
        raise FlightlogError(result.stderr.strip())
    # CSV'nin satırları; her satır alan adı → metin sözlüğüdür
    rows = list(csv.DictReader(io.StringIO(result.stdout)))
    if any(column not in rows[0] for column in required_columns):
        return []
    return rows


def keep_first_sensor(rows):
    """Çift sensörlü logda yalnızca ilk satırdaki sensörün satırlarını bırakır."""
    # Sensör numarasının sütunu; tek sensörlü tiplerde yoktur
    instance_column = next((name for name in ("I", "Inst", "Instance") if rows and name in rows[0]), None)
    if instance_column is None:
        return rows
    return [row for row in rows if row[instance_column] == rows[0][instance_column]]


def row_seconds(row):
    """Satırın araç açılışından beri geçen zamanını saniye olarak döndürür; zaman alanı yoksa None verir.

    2014 ve öncesinde zaman milisaniyedir. O dönemin GPS mesajında TimeMS, GPS haftasının saatidir; aracın saati T'dedir.
    """
    if "TimeUS" in row:
        return int(row["TimeUS"]) / 1e6
    # Milisaniye zamanın sütunu
    column = "T" if "T" in row and "Lat" in row else "TimeMS"
    return int(row[column]) / 1e3 if column in row else None


def read_voltages(program, log_path):
    """Batarya mesajlarını, Volt alanı volt cinsinden olacak biçimde döndürür; eski sürümlerin CURR mesajını da tanır."""
    rows = read_messages(program, log_path, "BAT", ["Volt"])
    if rows:
        return rows
    rows = read_messages(program, log_path, "CURR", ["Volt"])
    # Sayı olarak ölçümler
    values = [float(row["Volt"]) for row in rows]
    # Çok eski sürümler voltajı tam sayı santivolt yazar: ondalık bölüm yoktur ve değerler yüzlerle ifade edilir
    if values and all(value.is_integer() for value in values) and max(values) > 100:
        return [{**row, "Volt": str(float(row["Volt"]) / 100)} for row in rows]
    return rows


def time_series(rows, column):
    """Satırlardan (saniye listesi, değer listesi) çıkarır; sayı olmayan değerleri atlar."""
    # (saniye, değer) çiftleri
    points = [(row_seconds(row), float(row[column])) for row in rows]
    points = [(seconds, value) for seconds, value in points if seconds is not None and math.isfinite(value)]
    return [seconds for seconds, _ in points], [value for _, value in points]


def route_meters(gps_rows):
    """GPS noktalarını ilk noktaya göre (doğu, kuzey) metre listelerine çevirir."""
    if not gps_rows:
        return [], []
    # Rotanın başlangıç noktası (derece)
    start_latitude, start_longitude = float(gps_rows[0]["Lat"]), float(gps_rows[0]["Lng"])
    # Bir derece boylam kutuplara yaklaştıkça kısalır
    east_scale = METERS_PER_DEGREE * math.cos(math.radians(start_latitude))
    # Noktaların başlangıca göre doğuya ve kuzeye uzaklıkları
    east = [(float(row["Lng"]) - start_longitude) * east_scale for row in gps_rows]
    north = [(float(row["Lat"]) - start_latitude) * METERS_PER_DEGREE for row in gps_rows]
    return east, north


def style_axes(axes, title, x_label, y_label):
    """Panelin başlığını, eksen adlarını ve sade ızgarasını ayarlar."""
    axes.set_title(title, loc="left", color=PRIMARY_TEXT_COLOR, fontsize=12, fontweight="bold", pad=10)
    axes.set_xlabel(x_label, color=SECONDARY_TEXT_COLOR)
    axes.set_ylabel(y_label, color=SECONDARY_TEXT_COLOR)
    axes.tick_params(colors=SECONDARY_TEXT_COLOR, length=0)
    axes.grid(color=GRID_COLOR, linewidth=0.8)
    axes.set_axisbelow(True)
    for spine in axes.spines.values():
        spine.set_visible(False)


def show_missing(axes, panel_name):
    """Verisi olmayan panele bunu yazar ve terminale bildirir."""
    axes.set_xticks([])
    axes.set_yticks([])
    axes.text(0.5, 0.5, "veri yok", transform=axes.transAxes, ha="center", va="center", color=SECONDARY_TEXT_COLOR)
    print(f"{panel_name}: veri yok")


def mark_point(axes, x, y, label, offset):
    """Bir noktayı işaretler ve yanına label yazar; offset yazının nokta cinsinden kaymasıdır."""
    axes.plot([x], [y], "o", markersize=8, color=SERIES_COLOR, markeredgecolor=SURFACE_COLOR, markeredgewidth=2, zorder=3)
    axes.annotate(
        label, (x, y), xytext=offset, textcoords="offset points", color=PRIMARY_TEXT_COLOR, fontsize=9,
        ha="left" if offset[0] >= 0 else "right", va="bottom" if offset[1] >= 0 else "top",
    )


def draw_series(axes, panel_name, series, unit, extreme):
    """Zaman grafiği çizer; extreme (max veya min) ile seçilen noktayı değeriyle işaretler."""
    # Grafiğin yatay ve düşey değerleri
    seconds, values = series
    if not values:
        show_missing(axes, panel_name)
        return
    axes.plot(seconds, values, color=SERIES_COLOR, linewidth=2, solid_capstyle="round", solid_joinstyle="round")
    # İşaretlenen değerin sırası
    index = values.index(extreme(values))
    # Yazı, grafiğin sağ yarısındaki noktada sola açılır; böylece taşmaz
    in_right_half = seconds[index] > (seconds[0] + seconds[-1]) / 2
    # İşaretlenen noktanın adı
    name = "en yüksek" if extreme is max else "en düşük"
    mark_point(
        axes, seconds[index], values[index], f"{name} {values[index]:.1f} {unit}",
        (-8 if in_right_half else 8, 6 if extreme is max else -6),
    )
    axes.margins(y=0.18)


def widen_voltage_axis(axes):
    """Voltaj eksenini en az MINIMUM_VOLTAGE_SPAN kadar geniş tutar."""
    # Eksenin şu anki sınırları
    lower, upper = axes.get_ylim()
    if upper - lower < MINIMUM_VOLTAGE_SPAN:
        # Eksenin ortası; genişletme bunun iki yanına eşit yapılır
        middle = (lower + upper) / 2
        axes.set_ylim(middle - MINIMUM_VOLTAGE_SPAN / 2, middle + MINIMUM_VOLTAGE_SPAN / 2)


def draw_route(axes, gps_rows):
    """Kuşbakışı rotayı, eksenleri eşit ölçekli olarak çizer."""
    # Rotanın metre cinsinden noktaları
    east, north = route_meters(gps_rows)
    if not east:
        show_missing(axes, "Rota")
        return
    axes.plot(east, north, color=SERIES_COLOR, linewidth=2, solid_capstyle="round", solid_joinstyle="round")
    mark_point(axes, east[0], north[0], "başlangıç", (10, -10))
    axes.set_aspect("equal", adjustable="datalim")
    axes.margins(0.12)


def draw_flight(program, log_path, output_path):
    """Dört paneli çizer ve output_path'e kaydeder."""
    # Uçuş özeti; logun okunabildiğini de doğrular
    summary = read_summary(program, log_path)
    # İrtifanın alındığı mesaj ve alan, özetin seçtiği kaynakla aynıdır
    altitude_source = summary["altitude_source"]
    altitude_column = {"POS": "RelHomeAlt", "BARO": "Alt"}.get(altitude_source)
    # İrtifa mesajları
    altitude_rows = []
    if altitude_source:
        altitude_rows = keep_first_sensor(
            read_messages(program, log_path, altitude_source, [altitude_column])
        )
    # 3B kilitli GPS mesajları. Süzme, sensör seçiminden önce gelir: çalışmayan GPS seçilmesin
    gps_rows = keep_first_sensor([
        row for row in read_messages(program, log_path, "GPS", ["Status", "Lat", "Lng", "Spd"])
        if int(row["Status"]) >= MINIMUM_FIX_STATUS
    ])
    # Sıfırdan büyük voltaj ölçümleri
    battery_rows = keep_first_sensor([
        row for row in read_voltages(program, log_path) if float(row["Volt"]) > 0
    ])

    # Görüntünün tamamı ve 2x2 panelleri
    figure, panels = plt.subplots(2, 2, figsize=(12, 8), facecolor=SURFACE_COLOR, layout="constrained")
    (altitude_axes, speed_axes), (battery_axes, route_axes) = panels
    style_axes(altitude_axes, "İrtifa (kalkış noktasına göre)", "süre (s)", "m")
    style_axes(speed_axes, "Yer hızı", "süre (s)", "m/s")
    style_axes(battery_axes, "Batarya voltajı", "süre (s)", "V")
    style_axes(route_axes, "Rota (kuşbakışı)", "doğu (m)", "kuzey (m)")
    draw_series(altitude_axes, "İrtifa", time_series(altitude_rows, altitude_column), "m", max)
    draw_series(speed_axes, "Yer hızı", time_series(gps_rows, "Spd"), "m/s", max)
    draw_series(battery_axes, "Batarya", time_series(battery_rows, "Volt"), "V", min)
    if battery_rows:
        widen_voltage_axis(battery_axes)
    draw_route(route_axes, gps_rows)
    figure.savefig(output_path, dpi=130)
    plt.close(figure)


def main():
    """Komut satırını yorumlar; hatayı tek satırda bildirip 1 ile çıkar."""
    # Komut satırı tanımı
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("log", help="çizilecek .bin dosyası")
    parser.add_argument("--flightlog", default="build/flightlog", help="flightlog programı (varsayılan build/flightlog)")
    parser.add_argument("-o", "--output", type=Path, default=Path("ucus.png"), help="PNG dosyası (varsayılan ucus.png)")
    # Yorumlanan argümanlar
    arguments = parser.parse_args()
    if arguments.output.suffix.lower() != ".png":
        sys.exit(f"çıktı adı .png ile bitmeli: {arguments.output}")
    try:
        draw_flight(arguments.flightlog, arguments.log, arguments.output)
    except (FlightlogError, OSError) as error:
        sys.exit(str(error))
    print(f"{arguments.output} kaydedildi")


if __name__ == "__main__":
    main()
