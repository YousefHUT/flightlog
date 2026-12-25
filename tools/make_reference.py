#!/usr/bin/env python3
"""Bir DataFlash logunu pymavlink ile çözüp altın testin referans CSV'lerini üretir.

Çıktı repoda saklanır; C++ testleri Python'a ihtiyaç duymaz.
"""

import argparse
import csv
from pathlib import Path

from pymavlink import DFReader

# Karşılaştırılan mesaj tipleri: tam sayı, ölçekli, ondalıklı, konum ve metin alanlarını kapsar
REFERENCE_TYPES = ["GPS", "MODE", "BAT", "BARO", "POS", "MSG", "PARM"]


def format_cell(value):
    """Değeri kayıpsız metne çevirir; repr, double'ı geri okununca aynı kalacak biçimde yazar."""
    if isinstance(value, float):
        return repr(value)
    return str(value)


def main():
    """Her referans tipi için bir CSV yazar."""
    # Komut satırı tanımı
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("log", type=Path, help="çözülecek .bin dosyası")
    parser.add_argument("output_directory", type=Path, help="CSV'lerin yazılacağı klasör")
    # Yorumlanan argümanlar
    arguments = parser.parse_args()
    arguments.output_directory.mkdir(parents=True, exist_ok=True)

    # Tip adı → [alan adları satırı, veri satırları...]
    rows_by_type = {name: [] for name in REFERENCE_TYPES}
    # pymavlink'in log okuyucusu
    reader = DFReader.DFReader_binary(str(arguments.log))
    while (message := reader.recv_match(type=REFERENCE_TYPES)) is not None:
        # Bu tipin şimdiye kadarki satırları
        rows = rows_by_type[message.get_type()]
        # Mesajın alan adları
        field_names = message.get_fieldnames()
        if not rows:
            rows.append(field_names)
        rows.append([format_cell(getattr(message, field_name)) for field_name in field_names])

    for name, rows in rows_by_type.items():
        if not rows:
            raise SystemExit(f"logda {name} mesajı yok")
        with (arguments.output_directory / f"{name}.csv").open("w", newline="", encoding="utf-8") as output:
            csv.writer(output, lineterminator="\n").writerows(rows)
        print(f"{name}: {len(rows) - 1} satır")


if __name__ == "__main__":
    main()
