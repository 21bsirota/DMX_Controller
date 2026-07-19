"""
Test script for the serial DMX controller (Adafruit Feather RP2040).

Protocol: 0xAA 0x55 + 512 bytes of DMX channel data.

Usage:
    python test_dmx.py                     # Auto-detect port, run chase animation
    python test_dmx.py --port COM6         # Specify port
    python test_dmx.py --static 255 128 0  # Set channels 1-3 to R=255 G=128 B=0
    python test_dmx.py --ramp              # Ramp channel 1 from 0 to 255 and back
    python test_dmx.py --blackout          # Set all channels to 0

Requires: pip install pyserial
"""

import argparse
import math
import struct
import sys
import time

import serial
import serial.tools.list_ports


HEADER = bytes([0xAA, 0x55])
DMX_CHANNELS = 512


def find_feather_port():
    """Auto-detect the Feather RP2040 serial port."""
    ports = serial.tools.list_ports.comports()
    for p in ports:
        # Adafruit Feather RP2040 USB VID:PID
        if p.vid == 0x239A:
            print(f"Found Adafruit device on {p.device} ({p.description})")
            return p.device
    # Fall back to any available port
    if ports:
        print(f"No Adafruit device found. Available ports:")
        for p in ports:
            print(f"  {p.device}: {p.description} (VID:PID={p.vid}:{p.pid})")
    return None


def send_dmx(ser, channels):
    """Send a full 512-channel DMX frame over serial."""
    # Pad or truncate to exactly 512 bytes
    data = bytearray(DMX_CHANNELS)
    for i, val in enumerate(channels[:DMX_CHANNELS]):
        data[i] = max(0, min(255, int(val)))
    ser.write(HEADER + bytes(data))


def test_static(ser, r, g, b):
    """Set channels 1-3 to a static RGB color."""
    print(f"Setting static color: R={r} G={g} B={b}")
    print("Press Ctrl+C to stop.")
    channels = [0] * DMX_CHANNELS
    channels[0] = r
    channels[1] = g
    channels[2] = b
    try:
        while True:
            send_dmx(ser, channels)
            time.sleep(0.05)
    except KeyboardInterrupt:
        print("\nStopped.")


def test_blackout(ser):
    """Set all channels to 0."""
    print("Sending blackout (all channels = 0)...")
    channels = [0] * DMX_CHANNELS
    for _ in range(10):
        send_dmx(ser, channels)
        time.sleep(0.05)
    print("Done.")


def test_ramp(ser, channel=0):
    """Ramp a single channel up and down."""
    print(f"Ramping channel {channel + 1} from 0->255->0. Press Ctrl+C to stop.")
    channels = [0] * DMX_CHANNELS
    try:
        while True:
            # Ramp up
            for val in range(256):
                channels[channel] = val
                send_dmx(ser, channels)
                time.sleep(0.01)
            # Ramp down
            for val in range(255, -1, -1):
                channels[channel] = val
                send_dmx(ser, channels)
                time.sleep(0.01)
    except KeyboardInterrupt:
        print("\nStopped.")


def test_chase(ser):
    """Smooth RGB chase animation across channels 1-3."""
    print("Running RGB chase animation. Press Ctrl+C to stop.")
    channels = [0] * DMX_CHANNELS
    t = 0.0
    try:
        while True:
            # Smooth sine-wave RGB cycle
            channels[0] = int((math.sin(t) + 1) / 2 * 255)
            channels[1] = int((math.sin(t + 2.094) + 1) / 2 * 255)  # +120 degrees
            channels[2] = int((math.sin(t + 4.189) + 1) / 2 * 255)  # +240 degrees
            send_dmx(ser, channels)
            t += 0.03
            time.sleep(0.02)
    except KeyboardInterrupt:
        print("\nStopped.")


def main():
    parser = argparse.ArgumentParser(description="Test the serial DMX controller")
    parser.add_argument("--port", "-p", help="Serial port (e.g. COM6). Auto-detects if omitted.")
    parser.add_argument("--static", "-s", nargs=3, type=int, metavar=("R", "G", "B"),
                        help="Set channels 1-3 to a static RGB value (0-255)")
    parser.add_argument("--ramp", "-r", action="store_true", help="Ramp channel 1 up and down")
    parser.add_argument("--blackout", "-b", action="store_true", help="Set all channels to 0")
    # Default is chase animation
    args = parser.parse_args()

    port = args.port or find_feather_port()
    if not port:
        print("Error: No serial port found. Specify one with --port", file=sys.stderr)
        sys.exit(1)

    print(f"Opening {port}...")
    ser = serial.Serial(port, 115200, timeout=1)
    time.sleep(0.5)  # Let the connection settle

    try:
        if args.static:
            test_static(ser, *args.static)
        elif args.ramp:
            test_ramp(ser)
        elif args.blackout:
            test_blackout(ser)
        else:
            test_chase(ser)
    finally:
        # Blackout on exit
        send_dmx(ser, [0] * DMX_CHANNELS)
        ser.close()
        print("Port closed.")


if __name__ == "__main__":
    main()
