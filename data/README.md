# Örnek veri

Repoda tek bir küçük log var: [`tests/data/sitl_small.bin`](../tests/data/sitl_small.bin) (1,2 MB). ArduCopter 4.7.3
simülatöründe uçuruldu: 30 m kalkış, 50 m kenarlı kare, LOITER, RTL. Büyük loglar repoya konmaz.

## Kendi SITL logunu üret

1. Simülatörü ve parametrelerini indir (Linux x86-64):

   ```bash
   mkdir -p sitl && cd sitl
   curl -fO https://firmware.ardupilot.org/Copter/stable/SITL_x86_64_linux_gnu/arducopter
   curl -fO https://raw.githubusercontent.com/ArduPilot/ardupilot/Copter-4.7.3/Tools/autotest/default_params/copter.parm
   chmod +x arducopter && cd ..
   ```

2. Python bağımlılığını kur:

   ```bash
   python3 -m venv .venv && .venv/bin/pip install -r tools/requirements.txt
   ```

3. Uçur (yaklaşık 20 saniye):

   ```bash
   .venv/bin/python tools/sitl_flight.py --sitl sitl/arducopter --defaults sitl/copter.parm --output ucus.bin
   ```

Repodaki küçük log şu ek parametrelerle üretildi:
`--parameter LOG_BITMASK=958 --parameter LOG_FILE_RATEMAX=5 --parameter SIM_ESC_TELEM=0`

> **Gizlilik:** ArduPilot simülatörü, bilgisayarının kimliğini (`/etc/machine-id`) loga yazar. `sitl_flight.py` bunu
> sıfırlarla değiştirir. Simülatörü elle çalıştırdıysan logu paylaşmadan önce bunu hesaba kat. Gerçek uçuş logları da
> kalkış konumunu içerir.

## Altın testin referansı

`tests/data/reference/` içindeki CSV'ler aynı logdan pymavlink 2.4.50 ile üretildi. Log değişirse yenile:

```bash
.venv/bin/python tools/make_reference.py tests/data/sitl_small.bin tests/data/reference
```

## Başka log kaynakları

- [ArduPilot forumu](https://discuss.ardupilot.org/): kullanıcıların paylaştığı gerçek `.bin` logları.
- [PX4 Flight Review](https://logs.px4.io/browse): ULog (`.ulg`) biçiminde; flightlog bunu henüz okumuyor.
