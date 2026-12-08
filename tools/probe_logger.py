#!/usr/bin/env python3
"""Диагностика логгера Deye/Solarman без ESP32.

Проверяет с компьютера в той же Wi-Fi сети:
  1) доступность TCP-портов логгера (8899, 502, 80);
  2) ответ на UDP 48899 (WIFIKIT-214028-READ / HF-A11ASSISTHREAD);
  3) ответ на кадр Solarman V5 (чтение 0x0000, 1 регистр) с разными SN.

Примеры:
  py -3 tools/probe_logger.py 192.168.25.14
  py -3 tools/probe_logger.py 192.168.25.14 --sn 1234567890
  py -3 tools/probe_logger.py --udp-only
"""

import argparse
import socket
import struct
import sys
import time

FRAME_START = 0xA5
FRAME_END = 0x15
CTRL_REQUEST = 0x4510
CTRL_RESPONSE = 0x1510


def crc16_modbus(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc


def build_frame(sn: int, seq: int, modbus: bytes, sensor_type: int = 0) -> bytes:
    body = struct.pack("<B", 0x02)                      # frame type
    body += struct.pack("<H", sensor_type)              # sensor type
    body += b"\x00" * 12                                # delivery/poweron/offset
    payload_len = 15 + len(modbus)
    header = struct.pack(
        "<BHHHI", FRAME_START, payload_len, CTRL_REQUEST, seq & 0xFFFF, sn
    )
    frame = header + body + modbus
    checksum = sum(frame[1:]) & 0xFF
    return frame + bytes([checksum, FRAME_END])


def read_modbus_request(slave: int, start: int, count: int) -> bytes:
    req = struct.pack(">BBHH", slave, 0x03, start, count)
    return req + struct.pack("<H", crc16_modbus(req))


def multi_read(host: str, sn: int, reads: list[tuple[int, int]], slave: int = 1) -> None:
    """Несколько чтений подряд в одном TCP-соединении, как делает опрос прошивки."""
    sock = socket.socket()
    sock.settimeout(3.0)
    sock.connect((host, 8899))
    seq = 1
    for start, count in reads:
        frame = build_frame(sn, seq, read_modbus_request(slave, start, count))
        seq = (seq + 1) & 0xFFFF
        sock.sendall(frame)
        data = b""
        try:
            while True:
                chunk = sock.recv(512)
                if not chunk:
                    break
                data += chunk
                if data.endswith(bytes([FRAME_END])):
                    break
        except socket.timeout:
            print(f"  {start:#06x}x{count}: таймаут")
            seq = (seq + 1) & 0xFFFF  # прошивка тоже тратит seq на неудачный кадр
            continue
        print(f"  {start:#06x}x{count}: {data.hex(' ')}")
        parse_response(data)
    sock.close()


def single_read(host: str, sn: int, start: int, count: int, slave: int = 1) -> None:
    """Один кадр V5 ровно как у прошивки: seq начинает с 0."""
    sock = socket.socket()
    sock.settimeout(3.0)
    sock.connect((host, 8899))
    for seq in (0, 1):
        frame = build_frame(sn, seq, read_modbus_request(slave, start, count))
        sock.sendall(frame)
        print(f"  запрос seq={seq} sn={sn} {start:#06x}x{count}: {frame.hex(' ')}")
        data = b""
        try:
            while True:
                chunk = sock.recv(512)
                if not chunk:
                    break
                data += chunk
                if data.endswith(bytes([FRAME_END])):
                    break
        except socket.timeout:
            print(f"    seq={seq}: таймаут")
            continue
        print(f"    ответ: {data.hex(' ')}")
        parse_response(data)
    sock.close()


def tcp_probe(host: str, sn: int, slave: int = 1, timeout: float = 2.0) -> None:
    for port in (8899, 502, 80):
        sock = socket.socket()
        sock.settimeout(timeout)
        try:
            sock.connect((host, port))
            print(f"  TCP {port}: открыт")
        except OSError as exc:
            print(f"  TCP {port}: нет ({exc.__class__.__name__}: {exc})")
            sock.close()
            continue

        if port == 8899:
            # LSW5 с прошивкой 5406 говорит голым Modbus RTU поверх TCP (без A5-обёртки).
            for label, start, count in (
                ("raw 0x0000x1", 0x0000, 1),
                ("raw 0x0003x5", 0x0003, 5),
                ("raw 0x0046x8", 0x0046, 8),
            ):
                req = read_modbus_request(slave, start, count)
                sock.sendall(req)
                try:
                    data = sock.recv(512)
                except socket.timeout:
                    print(f"    {label}: таймаут")
                    continue
                print(f"    {label}: {data.hex(' ')}")
                if len(data) >= 5 and data[1] == 0x03:
                    n = data[2] // 2
                    regs = [
                        (data[3 + i * 2] << 8) | data[4 + i * 2] for i in range(n)
                    ]
                    print("      Регистры: " + ", ".join(f"0x{r:04X}" for r in regs))
                    chars = "".join(
                        chr(r >> 8) + chr(r & 0xFF)
                        for r in regs
                        if 0x20 <= (r >> 8) < 0x7F and 0x20 <= (r & 0xFF) < 0x7F
                    )
                    if chars:
                        print(f"      ASCII: {chars}")
                elif len(data) >= 5:
                    print(f"      ответ с FC=0x{data[1]:02X}")

            for label, seq, sensor in (
                (f"SN={sn} 0x0000", 1, 0),
                (f"SN={sn} 0x0003", 2, 0),
                (f"SN={sn} sensor=1", 3, 1),
            ):
                start_addr = 0x0000 if "0x0000" in label else 0x0003
                frame = build_frame(sn, seq, read_modbus_request(slave, start_addr, 5), sensor)
                sock.sendall(frame)
                start = time.time()
                try:
                    data = sock.recv(512)
                except socket.timeout:
                    print(f"    {label}: таймаут ({time.time() - start:.2f} с), ответа нет")
                    continue
                if not data:
                    print(f"    {label}: соединение закрыто логгером")
                    break
                print(f"    {label}: {len(data)} байт -> {data.hex(' ')}")
                parse_response(data)
                # переподключаемся: логгер может закрывать сессию после ответа
                sock.close()
                sock = socket.socket()
                sock.settimeout(timeout)
                try:
                    sock.connect((host, port))
                except OSError:
                    break
        elif port == 502:
            req = read_modbus_request(slave, 0x0000, 1)
            sock.sendall(req)
            try:
                data = sock.recv(256)
                print(f"    Modbus TCP: {data.hex(' ')}")
            except socket.timeout:
                print("    Modbus TCP: таймаут")
        else:
            sock.sendall(b"GET / HTTP/1.0\r\n\r\n")
            try:
                data = sock.recv(256)
                print(f"    HTTP: {data[:80]!r}")
            except socket.timeout:
                print("    HTTP: таймаут")
        sock.close()


def split_frame(data: bytes) -> tuple[int, int, int] | None:
    """Ищет границу кадра по контрольной сумме: возвращает (end_pos, seq, sn)."""
    if not data or data[0] != FRAME_START:
        return None
    # Кадр: A5 len(2) ctrl(2) seq(2) sn(4) payload(len) checksum end
    for end_pos in range(len(data) - 1, 11, -1):
        if data[end_pos] != FRAME_END:
            continue
        checksum = data[end_pos - 1]
        if (sum(data[1:end_pos - 1]) & 0xFF) != checksum:
            continue
        payload_len = data[1] | (data[2] << 8)
        # Некоторые прошивки LSW5 пишут в длину на 1 меньше фактической.
        if abs(end_pos - 11 - payload_len) > 1:
            continue
        seq = data[5] | (data[6] << 8)
        sn = struct.unpack("<I", data[7:11])[0]
        return end_pos, seq, sn
    return None


def parse_response(data: bytes) -> None:
    if not data or data[0] != FRAME_START:
        print("      не Solarman V5 (нет 0xA5 в начале)")
        return
    split = split_frame(data)
    if not split:
        print(f"      кадр не разобран по checksum: {data.hex(' ')}")
        return
    end_pos, seq, sn = split
    ctrl = data[3] | (data[4] << 8)
    payload_len = data[1] | (data[2] << 8)
    payload = data[11:11 + payload_len]
    print(
        f"      Solarman: ctrl=0x{ctrl:04X} seq={seq} sn={sn} len={payload_len} "
        f"({end_pos + 1} байт кадра, всего {len(data)})"
    )
    # payload: type(1) status(1) time(12) modbus
    if payload_len > 14:
        modbus = payload[14:]
        print(f"      Modbus: {modbus.hex(' ')}")
        if len(modbus) >= 5 and modbus[1] == 0x03:
            count = modbus[2] // 2
            regs = [
                (modbus[3 + i * 2] << 8) | modbus[4 + i * 2]
                for i in range(count)
                if 5 + i * 2 < len(modbus)
            ]
            print("      Регистры: " + ", ".join(f"0x{r:04X}" for r in regs))


def udp_probe(timeout: float = 3.0, host: str | None = None) -> None:
    probes = [b"WIFIKIT-214028-READ", b"HF-A11ASSISTHREAD"]
    targets = ["255.255.255.255"]
    if host:
        targets.append(host)
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    sock.settimeout(0.4)

    for target in targets:
        for probe in probes:
            for suffix in (b"", b"\r\n"):
                sock.sendto(probe + suffix, (target, 48899))
            print(f"  UDP 48899 -> {target}: отправлено {probe.decode()}")

    start = time.time()
    seen = False
    while time.time() - start < timeout:
        try:
            data, addr = sock.recvfrom(512)
        except socket.timeout:
            continue
        seen = True
        print(f"  UDP ответ от {addr[0]}:{addr[1]}: {data!r}")
    if not seen:
        print("  UDP 48899: ответов нет (логгер не поддерживает автопоиск или порт закрыт)")
    sock.close()


def main() -> int:
    parser = argparse.ArgumentParser(description="Диагностика логгера Deye/Solarman")
    parser.add_argument("host", nargs="?", help="IP логгера, например 192.168.25.14")
    parser.add_argument(
        "--sn",
        type=lambda v: int(v, 0),
        default=0,
        help="серийный номер логгера, можно 0xD52AAADE (по умолчанию 0)",
    )
    parser.add_argument("--slave", type=int, default=1, help="Modbus slave id (по умолчанию 1)")
    parser.add_argument("--udp-only", action="store_true", help="только UDP-автопоиск")
    parser.add_argument(
        "--read",
        metavar="START:COUNT",
        help="один запрос как у прошивки, например 0x0000:1",
    )
    args = parser.parse_args()

    print("UDP-автопоиск (порт 48899):")
    udp_probe(host=args.host)

    if args.udp_only:
        return 0
    if not args.host:
        print("\nIP логгера не задан — TCP-проверка пропущена.")
        return 0

    if args.read:
        start_s, _, count_s = args.read.partition(":")
        print(f"\nОдиночное чтение {args.host} (как в прошивке):")
        single_read(args.host, args.sn, int(start_s, 0), int(count_s, 0), args.slave)
        return 0

    print(f"\nЧтение блоков {args.host} (SN {args.sn}):")
    blocks = [
        (0x0000, 1),
        (0x0003, 5),
        (0x0046, 8),
        (0x0096, 16),
        (0x00A6, 8),
        (0x00B6, 16),
        (0x00CE, 8),
    ]
    multi_read(args.host, args.sn, blocks, args.slave)
    print("\nПовтор 0x0000 x2 и 0x0003 x2 (проверка стабильности):")
    multi_read(args.host, args.sn, [(0x0000, 1), (0x0000, 1), (0x0003, 5), (0x0003, 5)], args.slave)
    return 0


if __name__ == "__main__":
    sys.exit(main())
