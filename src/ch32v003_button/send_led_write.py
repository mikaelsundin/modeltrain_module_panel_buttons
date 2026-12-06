#!/usr/bin/env python3

import argparse
import serial
import time


def crc7_calculate(data):
    #CRC-7/MMC polynomial: x^7 + x^3 + 1
    t = (0x00, 0x09, 0x12, 0x1B, 0x24, 0x2D, 0x36, 0x3F,
         0x48, 0x41, 0x5A, 0x53, 0x6C, 0x65, 0x7E, 0x77)
    crc = 0;

    for b in data:
        crc ^= b;

        crc = ((crc << 4) ^ t[crc >> 4]) & 0x7F;
        crc = ((crc << 4) ^ t[crc >> 4]) & 0x7F;

    return crc;


def send_led_write(ser):
    hdr = 0x80  # Command 0 (LED Write)

    # 
    payload = [0x00]*48


    for x in range(100):
        
        payload[0] = 0x01 if x & 0x01 else 0x02
        payload[42] = 0x01 if x & 0x01 else 0x02
        payload[3] = 0x01 if x & 0x01 else 0x02

        packet = bytearray()
        packet.append(hdr)
        packet.append(len(payload))
        packet.extend(payload)
        packet.append(crc7_calculate(packet))

        print("TX:", " ".join(f"{b:02X}" for b in packet))

        ser.write(packet)
        time.sleep(0.1)
        
        resp = ser.read_all()
        print(resp)
        


def main():
    parser = argparse.ArgumentParser(
        description="Send LED Write packet"
    )

    parser.add_argument(
        "-p", "--port",
        default="COM12",
        help="Serial port (default: COM12)"
    )

    parser.add_argument(
        "-b", "--baudrate",
        type=int,
        default=16666,
        help="Baud rate (default: 16666)"
    )

    args = parser.parse_args()

    with serial.Serial(
        port=args.port,
        baudrate=args.baudrate,
        timeout=1
    ) as ser:
        send_led_write(ser)


if __name__ == "__main__":
    main()
    