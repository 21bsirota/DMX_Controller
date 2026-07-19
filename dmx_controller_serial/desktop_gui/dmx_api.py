"""
dmx_api.py - Python API for the Serial DMX Controller (Adafruit Feather RP2040)

Protocol: 0xAA 0x55 + 512 bytes of DMX channel data over USB serial.

Usage:
    from dmx_api import DMXController

    # Auto-detect and connect
    with DMXController() as dmx:
        dmx.set_channel(1, 255)           # Set channel 1 to full
        dmx.set_rgb(1, 255, 0, 128)       # Set channels 1-3 as RGB
        dmx.blackout()                    # All channels to 0

    # Manual connection
    dmx = DMXController()
    dmx.connect("COM3")
    dmx.set_channel(1, 255)
    dmx.master = 0.5                      # 50% master dimmer
    dmx.disconnect()

Requires: pip install pyserial
"""

import threading
import time

import serial
import serial.tools.list_ports


HEADER = b'\xAA\x55'
DMX_CHANNELS = 512
ADAFRUIT_VID = 0x239A


class DMXController:
    """Thread-safe DMX controller that continuously streams data to the device."""

    def __init__(self):
        self._channels = bytearray(DMX_CHANNELS)
        self._master = 1.0
        self._lock = threading.Lock()
        self._serial = None
        self._running = False
        self._thread = None
        self._fps = 0.0
        self._port_name = None

    # ── Connection ──────────────────────────────────────────────────────

    @staticmethod
    def find_device():
        """Auto-detect an Adafruit device by USB vendor ID. Returns port name or None."""
        for p in serial.tools.list_ports.comports():
            if p.vid == ADAFRUIT_VID:
                return p.device
        return None

    @staticmethod
    def list_ports():
        """List all available serial ports as (device, description) tuples."""
        return [(p.device, p.description) for p in serial.tools.list_ports.comports()]

    def connect(self, port=None):
        """Connect to the DMX controller. Auto-detects if port is None."""
        if self.is_connected:
            self.disconnect()

        if port is None:
            port = self.find_device()
            if port is None:
                raise ConnectionError(
                    "No Adafruit device found. Available ports: "
                    + ", ".join(f"{d} ({desc})" for d, desc in self.list_ports())
                )

        self._serial = serial.Serial(port, 115200, timeout=1)
        self._port_name = port
        self._running = True
        self._thread = threading.Thread(target=self._send_loop, daemon=True)
        self._thread.start()

    def disconnect(self):
        """Disconnect from the DMX controller."""
        self._running = False
        if self._thread:
            self._thread.join(timeout=2)
            self._thread = None
        if self._serial and self._serial.is_open:
            self._serial.close()
        self._serial = None
        self._port_name = None
        self._fps = 0.0

    @property
    def is_connected(self):
        """True if the device is connected and the send thread is running."""
        return (
            self._serial is not None
            and self._serial.is_open
            and self._running
        )

    @property
    def port(self):
        """The currently connected serial port name, or None."""
        return self._port_name

    @property
    def fps(self):
        """The measured DMX output frame rate in frames per second."""
        return self._fps

    # ── Channel Control ─────────────────────────────────────────────────

    def set_channel(self, channel, value):
        """Set a single DMX channel (1-indexed, value 0-255)."""
        if not 1 <= channel <= DMX_CHANNELS:
            raise ValueError(f"Channel must be 1–{DMX_CHANNELS}, got {channel}")
        with self._lock:
            self._channels[channel - 1] = max(0, min(255, int(value)))

    def get_channel(self, channel):
        """Get the current value of a DMX channel (1-indexed)."""
        if not 1 <= channel <= DMX_CHANNELS:
            raise ValueError(f"Channel must be 1–{DMX_CHANNELS}, got {channel}")
        with self._lock:
            return self._channels[channel - 1]

    def set_channels(self, start_channel, values):
        """Set multiple consecutive channels starting from start_channel (1-indexed)."""
        if not 1 <= start_channel <= DMX_CHANNELS:
            raise ValueError(f"Channel must be 1–{DMX_CHANNELS}, got {start_channel}")
        with self._lock:
            for i, v in enumerate(values):
                idx = start_channel - 1 + i
                if idx >= DMX_CHANNELS:
                    break
                self._channels[idx] = max(0, min(255, int(v)))

    def get_all_channels(self):
        """Return a copy of all 512 channel values as a list."""
        with self._lock:
            return list(self._channels)

    def set_rgb(self, start_channel, r, g, b):
        """Set three consecutive channels as an RGB triplet (1-indexed start)."""
        self.set_channels(start_channel, [r, g, b])

    def blackout(self):
        """Set all 512 channels to 0."""
        with self._lock:
            self._channels = bytearray(DMX_CHANNELS)

    @property
    def master(self):
        """Master dimmer (0.0–1.0). Scales all output without changing stored values."""
        return self._master

    @master.setter
    def master(self, value):
        self._master = max(0.0, min(1.0, float(value)))

    # ── Background Send Thread ──────────────────────────────────────────

    def _send_loop(self):
        """Continuously send DMX frames at ~44 Hz."""
        frame_count = 0
        fps_timer = time.monotonic()

        while self._running:
            # Build the output frame (apply master dimmer)
            with self._lock:
                if self._master >= 1.0:
                    data = bytes(self._channels)
                else:
                    data = bytes(
                        max(0, min(255, int(v * self._master)))
                        for v in self._channels
                    )

            # Send to device
            try:
                self._serial.write(HEADER + data)
            except (serial.SerialException, OSError):
                self._running = False
                break

            # Track FPS
            frame_count += 1
            now = time.monotonic()
            elapsed = now - fps_timer
            if elapsed >= 1.0:
                self._fps = frame_count / elapsed
                frame_count = 0
                fps_timer = now

            time.sleep(0.023)  # ~44 Hz refresh rate

    # ── Context Manager ─────────────────────────────────────────────────

    def __enter__(self):
        if not self.is_connected:
            self.connect()
        return self

    def __exit__(self, *args):
        self.disconnect()

    def __repr__(self):
        status = f"connected to {self._port_name}" if self.is_connected else "disconnected"
        return f"<DMXController ({status})>"
