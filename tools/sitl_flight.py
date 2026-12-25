#!/usr/bin/env python3
"""ArduCopter SITL'de bilinen bir rota uçurur ve oluşan DataFlash logunu kaydeder.

Rota: 30 m kalkış, 50 m kenarlı kare, LOITER, RTL. Logun içinde ne olması
gerektiği önceden bilindiği için çözücünün ve özetin çıktısı bununla denetlenir.
"""

import argparse
import math
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from pymavlink import mavutil

# Kalkış irtifası (metre)
TAKEOFF_ALTITUDE_M = 30.0
# Karenin kenar uzunluğu (metre)
SQUARE_SIDE_M = 50.0
# Karenin köşeleri: kalkış noktasına göre kuzey ve doğu (metre); son köşe başlangıçtır
SQUARE_CORNERS_M = [(SQUARE_SIDE_M, 0.0), (SQUARE_SIDE_M, SQUARE_SIDE_M), (0.0, SQUARE_SIDE_M), (0.0, 0.0)]
# Hedefe varıldı sayılan uzaklık (metre)
ARRIVAL_RADIUS_M = 1.5
# Simülatörün kalkış noktası: enlem, boylam, irtifa, yön (ArduPilot'un örnek sahası)
HOME_LOCATION = "-35.363261,149.165230,584,0"
# Diğer SITL oturumlarıyla çakışmayan örnek numarası; bağlantı noktası 5760 + 10 * numara
SITL_INSTANCE = 7
# Tek bir adımın gerçek saatle en uzun süresi (saniye)
STEP_TIMEOUT_S = 90.0


class SitlFlight:
    """Çalışan simülatöre bağlanıp aracı adım adım uçurur."""

    def __init__(self, connection_address):
        """connection_address'teki simülatöre bağlanır ve ilk mesajını bekler."""
        # Simülatörle MAVLink bağlantısı
        self.link = mavutil.mavlink_connection(connection_address, source_system=255, retries=60)
        if self.link.wait_heartbeat(timeout=STEP_TIMEOUT_S) is None:
            raise TimeoutError("simülatörden heartbeat gelmedi")
        # Konum mesajını 20 Hz ister
        self.link.mav.request_data_stream_send(
            self.link.target_system, self.link.target_component, mavutil.mavlink.MAV_DATA_STREAM_ALL, 20, 1
        )

    def wait_until(self, description, condition, retry_action=None):
        """condition(mesaj) doğru olana kadar mesaj okur; retry_action verilirse saniyede bir yineler."""
        # Beklemenin son anı
        deadline = time.monotonic() + STEP_TIMEOUT_S
        # retry_action'ın sıradaki çalışma anı
        next_retry = 0.0
        while time.monotonic() < deadline:
            if retry_action is not None and time.monotonic() >= next_retry:
                retry_action()
                next_retry = time.monotonic() + 1.0
            # Simülatörden gelen sıradaki mesaj
            message = self.link.recv_match(blocking=True, timeout=1.0)
            if message is not None and condition(message):
                print(f"tamam: {description}", flush=True)
                return
        raise TimeoutError(f"zaman aşımı: {description}")

    def set_parameter(self, name, value):
        """Parametreyi ayarlar ve simülatörün onayını bekler."""
        self.wait_until(
            f"{name} = {value}",
            lambda message: message.get_type() == "PARAM_VALUE"
            and message.param_id == name
            and math.isclose(message.param_value, value, rel_tol=1e-6),
            lambda: self.link.param_set_send(name, value),
        )

    def set_mode(self, mode_name):
        """Uçuş modunu değiştirir ve heartbeat ile doğrular."""
        # Modun ArduCopter'daki numarası
        mode_number = self.link.mode_mapping()[mode_name]
        self.wait_until(
            f"mod {mode_name}",
            lambda message: message.get_type() == "HEARTBEAT" and message.custom_mode == mode_number,
            lambda: self.link.set_mode(mode_number),
        )

    def set_throttle_center(self):
        """LOITER'da irtifayı korumak için gaz çubuğunu ortada tutar."""
        # Kumanda kanalları; 65535 "değiştirme" demektir
        channels = [65535] * 8
        channels[2] = 1500
        self.link.mav.rc_channels_override_send(self.link.target_system, self.link.target_component, *channels)

    def wait_ready_to_arm(self):
        """Ön kontrollerin geçmesini bekler; gerçek uçuştaki gibi ilk arm denemesi başarılı olur."""
        # SYS_STATUS mesajında ön kontrollerin geçtiğini gösteren bit
        ready_flag = mavutil.mavlink.MAV_SYS_STATUS_PREARM_CHECK
        self.wait_until(
            "arm öncesi kontroller",
            lambda message: message.get_type() == "SYS_STATUS"
            and bool(message.onboard_control_sensors_health & ready_flag),
        )

    def arm(self):
        """Arm eder; ilk istek kaybolursa yineler."""
        self.wait_until("arm", self._is_armed, lambda: self._send_command(mavutil.mavlink.MAV_CMD_COMPONENT_ARM_DISARM, 1))

    def take_off(self):
        """Kalkar ve hedef irtifaya ulaşılmasını bekler."""
        self._send_command(mavutil.mavlink.MAV_CMD_NAV_TAKEOFF, 0, 0, 0, 0, 0, 0, TAKEOFF_ALTITUDE_M)
        self.wait_until(
            f"{TAKEOFF_ALTITUDE_M:.0f} m irtifa",
            lambda message: message.get_type() == "LOCAL_POSITION_NED" and -message.z > TAKEOFF_ALTITUDE_M - 0.5,
        )

    def fly_to(self, north_m, east_m):
        """Kalkış noktasına göre verilen konuma gider."""
        # Yalnızca konum alanlarının kullanıldığını bildiren maske
        position_only_mask = 0b110111111000
        self.wait_until(
            f"konum kuzey {north_m:.0f} m, doğu {east_m:.0f} m",
            lambda message: message.get_type() == "LOCAL_POSITION_NED"
            and math.hypot(message.x - north_m, message.y - east_m) < ARRIVAL_RADIUS_M,
            lambda: self.link.mav.set_position_target_local_ned_send(
                0, self.link.target_system, self.link.target_component, mavutil.mavlink.MAV_FRAME_LOCAL_NED,
                position_only_mask, north_m, east_m, -TAKEOFF_ALTITUDE_M, 0, 0, 0, 0, 0, 0, 0, 0
            ),
        )

    def hold(self, simulated_seconds):
        """Simülasyon saatiyle verilen süre kadar bekler."""
        # Beklemenin başladığı simülasyon zamanı (ms); ilk konum mesajıyla dolar
        start_times = []

        def elapsed(message):
            """İlk konum mesajından beri istenen süre geçtiyse True döndürür."""
            if message.get_type() != "LOCAL_POSITION_NED":
                return False
            start_times.append(message.time_boot_ms)
            return message.time_boot_ms - start_times[0] >= simulated_seconds * 1000

        self.wait_until(f"{simulated_seconds} s bekleme", elapsed, self.set_throttle_center)

    def wait_landed(self):
        """RTL'nin inişi bitirip motorları kapatmasını bekler."""
        self.wait_until(
            "iniş ve disarm",
            lambda message: message.get_type() == "HEARTBEAT" and not self._is_armed(message),
        )

    @staticmethod
    def _is_armed(message):
        """Heartbeat motorların çalıştığını bildiriyorsa True döndürür."""
        return message.get_type() == "HEARTBEAT" and bool(
            message.base_mode & mavutil.mavlink.MAV_MODE_FLAG_SAFETY_ARMED
        )

    def _send_command(self, command, *parameters):
        """MAVLink komutu gönderir; eksik parametreler sıfırdır."""
        # Komutun yedi parametresi
        padded_parameters = list(parameters) + [0] * (7 - len(parameters))
        self.link.mav.command_long_send(
            self.link.target_system, self.link.target_component, command, 0, *padded_parameters
        )


def fly(flight, parameters):
    """parameters'ı (ad, değer) ayarlar ve dosyanın başında anlatılan rotayı uçurur."""
    for name, value in parameters:
        flight.set_parameter(name, value)
    flight.set_mode("GUIDED")
    flight.wait_ready_to_arm()
    flight.arm()
    flight.take_off()
    for north_m, east_m in SQUARE_CORNERS_M:
        flight.fly_to(north_m, east_m)
    flight.set_throttle_center()
    flight.set_mode("LOITER")
    flight.hold(5)
    flight.set_mode("RTL")
    flight.wait_landed()
    # ArduPilot logu disarm'dan 15 s sonra kapatır; erken çıkılırsa son mesaj yarım kalır
    flight.hold(20)


def anonymize(log_bytes):
    """Simülatörün MSG mesajına yazdığı bilgisayar kimliğini aynı uzunlukta sıfırlarla değiştirir."""
    for identity_path in (Path("/etc/machine-id"), Path("/var/lib/dbus/machine-id")):
        if not identity_path.exists():
            continue
        # Kimliğin ilk karakterine simülatör örnek numarasını ekler; bu yüzden ilk karakter hariç aranır
        identity_tail = identity_path.read_bytes().strip()[1:]
        if len(identity_tail) < 16:
            continue
        # Kimliğin logda başladığı konum; bulunamazsa -1
        position = log_bytes.find(identity_tail)
        while position > 0:
            # Kimliğin logda bittiği konum
            end = position + len(identity_tail)
            log_bytes = log_bytes[: position - 1] + b"0" * (end - position + 1) + log_bytes[end:]
            position = log_bytes.find(identity_tail)
    return log_bytes


def parse_parameter(text):
    """"AD=DEĞER" biçimindeki metni (ad, sayı) ikilisine çevirir."""
    name, separator, value = text.partition("=")
    if not separator:
        raise argparse.ArgumentTypeError(f"AD=DEĞER bekleniyordu: {text}")
    return name, float(value)


def parse_arguments():
    """Komut satırı argümanlarını yorumlar."""
    # Komut satırı tanımı
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--sitl", type=Path, required=True, help="arducopter SITL programı")
    parser.add_argument("--defaults", type=Path, required=True, help="aynı sürümün copter.parm dosyası")
    parser.add_argument("--output", type=Path, required=True, help="kaydedilecek .bin dosyası")
    parser.add_argument("--speedup", type=int, default=10, help="simülasyon hızı (varsayılan 10)")
    parser.add_argument(
        "--parameter", type=parse_parameter, action="append", default=[], metavar="AD=DEĞER",
        help="uçuştan önce ayarlanacak ArduPilot parametresi; yinelenebilir",
    )
    return parser.parse_args()


def main():
    """Simülatörü geçici klasörde çalıştırır, uçurur ve logu kopyalar."""
    # Yorumlanan argümanlar
    arguments = parse_arguments()
    with tempfile.TemporaryDirectory(prefix="flightlog_sitl_") as working_directory:
        # Simülatörün çıktısı; hata olursa gösterilir
        console_path = Path(working_directory) / "console.txt"
        with console_path.open("wb") as console:
            # Çalışan simülatör
            simulator = subprocess.Popen(
                [
                    arguments.sitl.resolve(), "--model", "+", "--speedup", str(arguments.speedup),
                    "--defaults", arguments.defaults.resolve(), "--home", HOME_LOCATION, "-I", str(SITL_INSTANCE),
                ],
                cwd=working_directory, stdout=console, stderr=subprocess.STDOUT, stdin=subprocess.DEVNULL,
            )
            try:
                fly(SitlFlight(f"tcp:127.0.0.1:{5760 + 10 * SITL_INSTANCE}"), arguments.parameter)
            except Exception:
                print(console_path.read_text(errors="replace")[-2000:], file=sys.stderr)
                raise
            finally:
                simulator.terminate()
                try:
                    simulator.wait(timeout=5)
                except subprocess.TimeoutExpired:
                    simulator.kill()
                    simulator.wait()
        # Uçuşta oluşan loglar
        log_paths = sorted(Path(working_directory, "logs").glob("*.BIN"))
        if len(log_paths) != 1:
            raise RuntimeError(f"tek log bekleniyordu, bulunan: {len(log_paths)}")
        arguments.output.write_bytes(anonymize(log_paths[0].read_bytes()))
    print(f"{arguments.output}: {arguments.output.stat().st_size} bayt")


if __name__ == "__main__":
    main()
