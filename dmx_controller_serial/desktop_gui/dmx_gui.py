"""
dmx_gui.py - GUI for the Serial DMX Controller

A modern dark-themed desktop application for controlling DMX-512 lighting
via the Adafruit Feather RP2040 serial DMX controller.

Requires: pip install pyserial customtkinter

Usage:  python dmx_gui.py
"""

import sys
import tkinter as tk

try:
    import customtkinter as ctk
except ImportError:
    print("customtkinter is required for the GUI.")
    print("Install it with:  pip install customtkinter")
    sys.exit(1)

from dmx_api import DMXController


# ── Theme ────────────────────────────────────────────────────────────────

FADERS_PER_PAGE = 16
WINDOW_WIDTH = 1060
WINDOW_HEIGHT = 720

COLOR_BG_DARK = "#1a1a2e"
COLOR_BG_FRAME = "#16213e"
COLOR_BG_CARD = "#0f3460"
COLOR_ACCENT = "#3a86ff"
COLOR_RED = "#e63946"
COLOR_GREEN = "#2ec4b6"
COLOR_TEXT = "#e0e0e0"
COLOR_TEXT_DIM = "#8898aa"
COLOR_SLIDER_BG = "#2a2a4a"

FONT_TITLE = ("Segoe UI", 20, "bold")
FONT_SECTION = ("Segoe UI", 13, "bold")
FONT_LABEL = ("Segoe UI", 11)
FONT_VALUE = ("Segoe UI Semibold", 11)
FONT_SMALL = ("Segoe UI", 10)
FONT_STATUS = ("Segoe UI", 10)


class DMXGui(ctk.CTk):
    def __init__(self):
        super().__init__()
        self.dmx = DMXController()
        self._current_page = 0
        self._fader_sliders = []
        self._fader_value_labels = []
        self._fader_channel_labels = []
        self._fader_blackout_buttons = []
        self._channel_values = [0] * 512
        self._channel_blackouts = [False] * 512
        self._is_master_blackout = False

        ctk.set_appearance_mode("dark")
        ctk.set_default_color_theme("blue")

        self._setup_window()
        self._create_header()
        self._create_connection_bar()
        self._create_master_controls()
        self._create_fader_section()
        self._create_status_bar()

        self._start_periodic_update()

        # Keyboard shortcuts
        self.bind("<Escape>", lambda e: self._on_blackout())
        self.bind("<Left>", lambda e: self._prev_page())
        self.bind("<Right>", lambda e: self._next_page())

        self.protocol("WM_DELETE_WINDOW", self._on_close)

    # ── Window Setup ────────────────────────────────────────────────────

    def _setup_window(self):
        self.title("DMX Controller")
        self.geometry(f"{WINDOW_WIDTH}x{WINDOW_HEIGHT}")
        self.minsize(900, 650)
        self.configure(fg_color=COLOR_BG_DARK)

        # Main grid weights
        self.grid_columnconfigure(0, weight=1)
        self.grid_rowconfigure(3, weight=1)  # Fader section expands

    # ── Header ──────────────────────────────────────────────────────────

    def _create_header(self):
        frame = ctk.CTkFrame(self, fg_color="transparent")
        frame.grid(row=0, column=0, sticky="ew", padx=20, pady=(15, 5))

        ctk.CTkLabel(
            frame, text="◆  DMX Controller",
            font=FONT_TITLE, text_color=COLOR_TEXT
        ).pack(side="left")

        ctk.CTkLabel(
            frame, text="Serial DMX-512 · Feather RP2040",
            font=FONT_SMALL, text_color=COLOR_TEXT_DIM
        ).pack(side="left", padx=(12, 0), pady=(4, 0))

    # ── Connection Bar ──────────────────────────────────────────────────

    def _create_connection_bar(self):
        frame = ctk.CTkFrame(self, fg_color=COLOR_BG_FRAME, corner_radius=10)
        frame.grid(row=1, column=0, sticky="ew", padx=20, pady=5)

        ctk.CTkLabel(
            frame, text="PORT", font=FONT_SMALL, text_color=COLOR_TEXT_DIM
        ).pack(side="left", padx=(15, 5), pady=10)

        # Port dropdown
        self._port_var = ctk.StringVar(value="Select port...")
        self._port_menu = ctk.CTkOptionMenu(
            frame, variable=self._port_var, values=["Scanning..."],
            width=250, font=FONT_LABEL,
            fg_color=COLOR_BG_CARD, button_color=COLOR_ACCENT,
            dropdown_fg_color=COLOR_BG_CARD
        )
        self._port_menu.pack(side="left", padx=5, pady=10)

        # Refresh ports button
        ctk.CTkButton(
            frame, text="⟳", width=36, font=("Segoe UI", 16),
            fg_color=COLOR_BG_CARD, hover_color=COLOR_ACCENT,
            command=self._refresh_ports
        ).pack(side="left", padx=(2, 10), pady=10)

        # Connect button
        self._connect_btn = ctk.CTkButton(
            frame, text="Connect", width=110, font=FONT_LABEL,
            fg_color=COLOR_GREEN, hover_color="#25a89e",
            text_color="#ffffff",
            command=self._toggle_connection
        )
        self._connect_btn.pack(side="left", padx=5, pady=10)

        # Status indicator
        self._status_dot = ctk.CTkLabel(
            frame, text="●", font=("Segoe UI", 16),
            text_color=COLOR_RED
        )
        self._status_dot.pack(side="left", padx=(15, 5), pady=10)

        self._status_label = ctk.CTkLabel(
            frame, text="Disconnected",
            font=FONT_LABEL, text_color=COLOR_TEXT_DIM
        )
        self._status_label.pack(side="left", padx=5, pady=10)

        self._refresh_ports()

    # ── Master Controls ─────────────────────────────────────────────────

    def _create_master_controls(self):
        frame = ctk.CTkFrame(self, fg_color=COLOR_BG_FRAME, corner_radius=10)
        frame.grid(row=2, column=0, sticky="ew", padx=20, pady=5)
        frame.grid_columnconfigure(3, weight=1)

        # Blackout button
        self._blackout_btn = ctk.CTkButton(
            frame, text="⬤  BLACKOUT", width=140, height=38,
            font=FONT_SECTION,
            fg_color=COLOR_BG_CARD, hover_color=COLOR_RED,
            text_color="#ffffff",
            command=self._on_blackout
        )
        self._blackout_btn.grid(row=0, column=0, padx=(15, 5), pady=12)

        # Reset button
        self._reset_btn = ctk.CTkButton(
            frame, text="RESET", width=100, height=38,
            font=FONT_SECTION,
            fg_color=COLOR_BG_CARD, hover_color="#c1121f",
            text_color="#ffffff",
            command=self._on_reset
        )
        self._reset_btn.grid(row=0, column=1, padx=(5, 20), pady=12)

        # Master label
        ctk.CTkLabel(
            frame, text="MASTER", font=FONT_SMALL, text_color=COLOR_TEXT_DIM
        ).grid(row=0, column=2, padx=(10, 5), pady=12)

        # Master slider
        self._master_slider = ctk.CTkSlider(
            frame, from_=0, to=100, number_of_steps=100,
            width=300,
            progress_color=COLOR_ACCENT, button_color="#ffffff",
            fg_color=COLOR_SLIDER_BG,
            command=self._on_master_change
        )
        self._master_slider.set(100)
        self._master_slider.grid(row=0, column=3, padx=5, pady=12, sticky="ew")

        # Master value
        self._master_value_label = ctk.CTkLabel(
            frame, text="100%", width=50,
            font=FONT_VALUE, text_color=COLOR_TEXT
        )
        self._master_value_label.grid(row=0, column=4, padx=(5, 15), pady=12)

    # ── Channel Faders ──────────────────────────────────────────────────

    def _create_fader_section(self):
        outer = ctk.CTkFrame(self, fg_color=COLOR_BG_FRAME, corner_radius=10)
        outer.grid(row=3, column=0, sticky="nsew", padx=20, pady=5)
        outer.grid_columnconfigure(0, weight=1)
        outer.grid_rowconfigure(1, weight=1)

        # Page navigation bar
        nav = ctk.CTkFrame(outer, fg_color="transparent")
        nav.grid(row=0, column=0, sticky="ew", padx=10, pady=(10, 5))

        self._prev_btn = ctk.CTkButton(
            nav, text="◀", width=36, font=("Segoe UI", 14),
            fg_color=COLOR_BG_CARD, hover_color=COLOR_ACCENT,
            command=self._prev_page
        )
        self._prev_btn.pack(side="left", padx=5)

        self._page_label = ctk.CTkLabel(
            nav, text="Channels 1–16",
            font=FONT_SECTION, text_color=COLOR_TEXT
        )
        self._page_label.pack(side="left", padx=10)

        self._next_btn = ctk.CTkButton(
            nav, text="▶", width=36, font=("Segoe UI", 14),
            fg_color=COLOR_BG_CARD, hover_color=COLOR_ACCENT,
            command=self._next_page
        )
        self._next_btn.pack(side="left", padx=5)

        # Page info
        total_pages = (512 + FADERS_PER_PAGE - 1) // FADERS_PER_PAGE
        self._page_info = ctk.CTkLabel(
            nav, text=f"Page 1 / {total_pages}",
            font=FONT_SMALL, text_color=COLOR_TEXT_DIM
        )
        self._page_info.pack(side="right", padx=10)

        # Faders container
        fader_frame = ctk.CTkFrame(outer, fg_color="transparent")
        fader_frame.grid(row=1, column=0, sticky="nsew", padx=10, pady=(0, 10))
        for c in range(FADERS_PER_PAGE):
            fader_frame.grid_columnconfigure(c, weight=1)
        fader_frame.grid_rowconfigure(1, weight=1)  # Slider row expands

        self._fader_sliders = []
        self._fader_value_labels = []
        self._fader_channel_labels = []
        self._fader_blackout_buttons = []

        for i in range(FADERS_PER_PAGE):
            col_frame = ctk.CTkFrame(fader_frame, fg_color="transparent")
            col_frame.grid(row=0, column=i, sticky="ns", padx=2, pady=0)
            col_frame.grid_rowconfigure(1, weight=1)

            # Channel label (top)
            ch_label = ctk.CTkLabel(
                col_frame, text=str(i + 1), width=36,
                font=FONT_SMALL, text_color=COLOR_TEXT_DIM
            )
            ch_label.grid(row=0, column=0, pady=(2, 2))
            self._fader_channel_labels.append(ch_label)

            # Vertical slider
            slider = ctk.CTkSlider(
                col_frame, from_=0, to=255,
                orientation="vertical", number_of_steps=255,
                width=24, height=310,
                progress_color=COLOR_ACCENT, button_color="#ffffff",
                button_length=16,
                fg_color=COLOR_SLIDER_BG,
                command=lambda val, idx=i: self._on_fader_change(idx, val)
            )
            slider.set(0)
            slider.grid(row=1, column=0, padx=8, pady=2, sticky="ns")
            self._fader_sliders.append(slider)

            # Value label (bottom)
            val_label = ctk.CTkLabel(
                col_frame, text="0", width=36,
                font=FONT_SMALL, text_color=COLOR_TEXT
            )
            val_label.grid(row=2, column=0, pady=(2, 2))
            self._fader_value_labels.append(val_label)
            
            # Blackout button
            btn = ctk.CTkButton(
                col_frame, text="B/O", width=36, height=24,
                font=("Segoe UI", 10, "bold"),
                fg_color=COLOR_BG_CARD, hover_color=COLOR_RED,
                command=lambda idx=i: self._on_channel_blackout_toggle(idx)
            )
            btn.grid(row=3, column=0, pady=(4, 5))
            self._fader_blackout_buttons.append(btn)

    # ── Status Bar ──────────────────────────────────────────────────────

    def _create_status_bar(self):
        frame = ctk.CTkFrame(self, fg_color=COLOR_BG_FRAME, corner_radius=8, height=30)
        frame.grid(row=4, column=0, sticky="ew", padx=20, pady=(5, 10))

        self._fps_label = ctk.CTkLabel(
            frame, text="FPS: —",
            font=FONT_STATUS, text_color=COLOR_TEXT_DIM
        )
        self._fps_label.pack(side="right", padx=15, pady=5)

        self._connection_status_label = ctk.CTkLabel(
            frame, text="No device connected",
            font=FONT_STATUS, text_color=COLOR_TEXT_DIM
        )
        self._connection_status_label.pack(side="left", padx=15, pady=5)

    # ── Event Handlers ──────────────────────────────────────────────────

    def _refresh_ports(self):
        ports = DMXController.list_ports()
        if ports:
            port_strings = [f"{dev}  ({desc})" for dev, desc in ports]
            self._port_menu.configure(values=port_strings)
            # Auto-select Adafruit device if found
            auto = DMXController.find_device()
            if auto:
                for ps in port_strings:
                    if ps.startswith(auto):
                        self._port_var.set(ps)
                        break
            else:
                self._port_var.set(port_strings[0])
        else:
            self._port_menu.configure(values=["No ports found"])
            self._port_var.set("No ports found")

    def _toggle_connection(self):
        if self.dmx.is_connected:
            self.dmx.disconnect()
            self._update_connection_ui(False)
        else:
            port_str = self._port_var.get()
            port = port_str.split("  (")[0].strip() if "  (" in port_str else port_str
            try:
                self.dmx.connect(port)
                self._update_connection_ui(True)
            except Exception as e:
                self._status_label.configure(text=f"Error: {e}", text_color=COLOR_RED)

    def _update_connection_ui(self, connected):
        if connected:
            self._connect_btn.configure(
                text="Disconnect", fg_color=COLOR_RED, hover_color="#c1121f"
            )
            self._status_dot.configure(text_color=COLOR_GREEN)
            self._status_label.configure(
                text=f"Connected to {self.dmx.port}", text_color=COLOR_GREEN
            )
            self._connection_status_label.configure(
                text=f"Connected to {self.dmx.port}"
            )
        else:
            self._connect_btn.configure(
                text="Connect", fg_color=COLOR_GREEN, hover_color="#25a89e"
            )
            self._status_dot.configure(text_color=COLOR_RED)
            self._status_label.configure(
                text="Disconnected", text_color=COLOR_TEXT_DIM
            )
            self._connection_status_label.configure(text="No device connected")
            self._fps_label.configure(text="FPS: —")

    def _on_blackout(self):
        self._is_master_blackout = not self._is_master_blackout
        if self._is_master_blackout:
            self.dmx.blackout()
            self._blackout_btn.configure(fg_color=COLOR_RED)
        else:
            self._blackout_btn.configure(fg_color=COLOR_BG_CARD)
            for i in range(512):
                if not self._channel_blackouts[i]:
                    self.dmx.set_channel(i + 1, self._channel_values[i])

    def _on_reset(self):
        self._is_master_blackout = False
        self._blackout_btn.configure(fg_color=COLOR_BG_CARD)
        self.dmx.blackout()
        self._channel_values = [0] * 512
        self._channel_blackouts = [False] * 512
        self._sync_all_controls()

    def _on_master_change(self, value):
        pct = int(value)
        self.dmx.master = pct / 100.0
        self._master_value_label.configure(text=f"{pct}%")

    def _on_fader_change(self, fader_index, value):
        val = int(value)
        channel = self._current_page * FADERS_PER_PAGE + fader_index + 1
        if 1 <= channel <= 512:
            self._channel_values[channel - 1] = val
            if not self._channel_blackouts[channel - 1] and not self._is_master_blackout:
                self.dmx.set_channel(channel, val)
            self._fader_value_labels[fader_index].configure(text=str(val))

    def _on_channel_blackout_toggle(self, fader_index):
        channel = self._current_page * FADERS_PER_PAGE + fader_index + 1
        if 1 <= channel <= 512:
            ch_idx = channel - 1
            is_blackout = not self._channel_blackouts[ch_idx]
            self._channel_blackouts[ch_idx] = is_blackout
            if is_blackout:
                if not self._is_master_blackout:
                    self.dmx.set_channel(channel, 0)
                self._fader_blackout_buttons[fader_index].configure(fg_color=COLOR_RED)
            else:
                if not self._is_master_blackout:
                    val = self._channel_values[ch_idx]
                    self.dmx.set_channel(channel, val)
                self._fader_blackout_buttons[fader_index].configure(fg_color=COLOR_BG_CARD)

    def _sync_all_controls(self):
        """Sync all UI controls to match the current DMX state."""
        # Current page faders
        self._load_fader_page()

    # ── Page Navigation ─────────────────────────────────────────────────

    def _prev_page(self):
        if self._current_page > 0:
            self._current_page -= 1
            self._load_fader_page()

    def _next_page(self):
        total_pages = (512 + FADERS_PER_PAGE - 1) // FADERS_PER_PAGE
        if self._current_page < total_pages - 1:
            self._current_page += 1
            self._load_fader_page()

    def _load_fader_page(self):
        start_ch = self._current_page * FADERS_PER_PAGE + 1
        total_pages = (512 + FADERS_PER_PAGE - 1) // FADERS_PER_PAGE

        self._page_label.configure(
            text=f"Channels {start_ch}–{min(start_ch + FADERS_PER_PAGE - 1, 512)}"
        )
        self._page_info.configure(
            text=f"Page {self._current_page + 1} / {total_pages}"
        )

        for i in range(FADERS_PER_PAGE):
            channel = start_ch + i
            if channel <= 512:
                val = self._channel_values[channel - 1]
                is_blackout = self._channel_blackouts[channel - 1]
                self._fader_channel_labels[i].configure(text=str(channel))
                self._fader_sliders[i].set(val)
                self._fader_value_labels[i].configure(text=str(val))
                self._fader_sliders[i].configure(state="normal")
                self._fader_blackout_buttons[i].configure(fg_color=COLOR_RED if is_blackout else COLOR_BG_CARD)
                self._fader_blackout_buttons[i].configure(state="normal")
            else:
                self._fader_channel_labels[i].configure(text="—")
                self._fader_sliders[i].set(0)
                self._fader_value_labels[i].configure(text="—")
                self._fader_sliders[i].configure(state="disabled")
                self._fader_blackout_buttons[i].configure(fg_color=COLOR_BG_CARD)
                self._fader_blackout_buttons[i].configure(state="disabled")

    # ── Periodic Update ─────────────────────────────────────────────────

    def _start_periodic_update(self):
        self._periodic_update()

    def _periodic_update(self):
        if self.dmx.is_connected:
            fps = self.dmx.fps
            self._fps_label.configure(text=f"FPS: {fps:.0f}")
        else:
            # Check if connection was lost unexpectedly
            if hasattr(self, '_connect_btn'):
                btn_text = self._connect_btn.cget("text")
                if btn_text == "Disconnect":
                    self._update_connection_ui(False)

        self.after(200, self._periodic_update)

    # ── Cleanup ─────────────────────────────────────────────────────────

    def _on_close(self):
        self.dmx.disconnect()
        self.destroy()


def main():
    app = DMXGui()
    app.mainloop()


if __name__ == "__main__":
    main()
