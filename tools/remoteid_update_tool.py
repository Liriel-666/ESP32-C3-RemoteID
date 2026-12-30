#!/usr/bin/env python3
"""Local build and RSA-PSS signing helper for ESP32-C3 Remote ID.

Private keys are generated locally, encrypted with a passphrase and ignored by git.
The signed image format matches Arduino-ESP32 UPDATE_SIGN: app .bin + 512-byte
signature block (RSA-2048 signature followed by zero padding).
"""
from __future__ import annotations
import getpass
import os
from pathlib import Path
import subprocess
import tkinter as tk
from tkinter import messagebox, simpledialog
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding, rsa

def find_repo_root() -> Path | None:
    """Find the firmware checkout if it is available next to or above the tool."""
    script_dir = Path(__file__).resolve().parent
    for candidate in (script_dir, *script_dir.parents):
        if (candidate / "firmware").is_dir() and (candidate / ".gitignore").is_file():
            return candidate
    return None

# Key files always live beside the standalone tool, never at the drive root.
TOOL_DIR = Path(__file__).resolve().parent
KEY_DIR = TOOL_DIR / "keys"
# The firmware checkout is only needed for building/signing and updating public headers.
ROOT = find_repo_root() or TOOL_DIR
VARIANTS = {
    "FC / MAVLink": ("fc-mavlink", "remoteid_fc_mavlink", "fc_mavlink"),
    "M10 Standalone": ("m10-standalone", "remoteid_m10_standalone", "m10_standalone"),
}
FQBN = "esp32:esp32:esp32c3:PartitionScheme=min_spiffs,CDCOnBoot=cdc"

def key_paths(slug: str):
    return KEY_DIR / f"{slug}_private.pem", KEY_DIR / f"{slug}_public.pem"

def public_header(public_pem: bytes) -> str:
    data = public_pem + b"\0"
    rows = ["  " + ", ".join(f"0x{x:02x}" for x in data[i:i+12]) + "," for i in range(0, len(data), 12)]
    return ("#pragma once\n#include <Arduino.h>\n"
            "#ifndef REMOTEID_OTA_PUBLIC_KEY_READY\n#define REMOTEID_OTA_PUBLIC_KEY_READY 0\n#endif\n"
            "static const uint8_t OTA_PUBLIC_KEY[] PROGMEM = {\n" + "\n".join(rows) +
            "\n};\nstatic const size_t OTA_PUBLIC_KEY_LEN = sizeof(OTA_PUBLIC_KEY);\n")

def generate_keys(passphrase: str):
    KEY_DIR.mkdir(parents=True, exist_ok=True)
    print(f"Schluesselverzeichnis: {KEY_DIR}")
    for _, (folder, _, slug) in VARIANTS.items():
        private_path, public_path = key_paths(slug)
        if private_path.exists() or public_path.exists():
            raise RuntimeError(
                f"Schluesseldatei existiert bereits: {private_path} oder {public_path}. "
                "Vorhandene Schluessel werden aus Sicherheitsgruenden nicht ueberschrieben."
            )
        private = rsa.generate_private_key(public_exponent=65537, key_size=2048)
        encrypted = private.private_bytes(
            serialization.Encoding.PEM, serialization.PrivateFormat.PKCS8,
            serialization.BestAvailableEncryption(passphrase.encode("utf-8")))
        public = private.public_key().public_bytes(
            serialization.Encoding.PEM, serialization.PublicFormat.SubjectPublicKeyInfo)
        private_path.write_bytes(encrypted)
        public_path.write_bytes(public)
        header_path = ROOT / "firmware" / folder / "ota_public_key.h"
        if header_path.parent.is_dir():
            header_path.write_text(public_header(public), encoding="utf-8")
        else:
            print(f"Hinweis: Firmware-Ordner nicht gefunden; Public-Key-Header spaeter einpflegen: {header_path}")
    print("Zwei getrennte Schluesselpaare erzeugt. Private Schluessel sicher offline sichern.")

def build_and_sign(folder: str, sketch: str, slug: str, version: str, passphrase: str):
    if not (ROOT / "firmware" / folder).is_dir() or not (ROOT / "firmware" / "common" / "RemoteIDOta.h").is_file():
        raise FileNotFoundError(
            "Firmware-Repository nicht gefunden. Zum Bauen und Signieren muss der "
            "ESP32-C3-RemoteID-Quellordner mit firmware/ neben dem Tool oder in einem "
            "uebergeordneten Ordner liegen. Die Schluessel bleiben unter " + str(KEY_DIR)
        )
    private_path, _ = key_paths(slug)
    if not private_path.exists():
        raise FileNotFoundError(f"Privater Schluessel fehlt: {private_path}. Erst Schluessel erzeugen.")
    private = serialization.load_pem_private_key(private_path.read_bytes(), password=passphrase.encode("utf-8"))
    source = ROOT / "firmware" / folder
    build_dir = ROOT / "build" / sketch
    sketch_dir = build_dir / sketch
    output_dir = build_dir / "out"
    sketch_dir.mkdir(parents=True, exist_ok=True)
    output_dir.mkdir(parents=True, exist_ok=True)
    (sketch_dir / f"{sketch}.ino").write_bytes((source / f"{sketch}.ino").read_bytes())
    (sketch_dir / "ota_public_key.h").write_bytes((source / "ota_public_key.h").read_bytes())
    (sketch_dir / "RemoteIDOta.h").write_bytes((ROOT / "firmware/common/RemoteIDOta.h").read_bytes())
    if not (source / "ota_public_key.h").exists():
        raise FileNotFoundError("Oeffentlicher Schluessel-Header fehlt.")
    cmd = ["arduino-cli", "compile", "--fqbn", FQBN, "--output-dir", str(output_dir),
           "--build-property", "compiler.cpp.extra_flags=-DUPDATE_SIGN -DREMOTEID_OTA_PUBLIC_KEY_READY=1",
           str(sketch_dir)]
    subprocess.run(cmd, check=True, cwd=ROOT)
    candidates = list(output_dir.glob("*.bin"))
    candidates = [p for p in candidates if p.name.endswith(".ino.bin") or p.name == f"{sketch}.bin"]
    if len(candidates) != 1:
        raise RuntimeError(f"App-Binaerdatei nicht eindeutig gefunden: {[p.name for p in output_dir.glob('*.bin')]}")
    firmware = candidates[0].read_bytes()
    signature = private.sign(firmware, padding.PSS(mgf=padding.MGF1(hashes.SHA256()),
                           salt_length=padding.PSS.MAX_LENGTH), hashes.SHA256())
    if len(signature) > 512:
        raise RuntimeError("Signatur passt nicht in das Update-Format.")
    signed = firmware + signature + bytes(512 - len(signature))
    release_dir = ROOT / "release" / slug / version
    release_dir.mkdir(parents=True, exist_ok=True)
    target = release_dir / f"RemoteID-{slug}-{version}-signed.bin"
    target.write_bytes(signed)
    print(f"Signiertes Image erstellt: {target} ({len(signed)} Bytes)")

class App:
    def __init__(self, root):
        self.root = root
        root.title("ESP32-C3 Remote ID – Update-Werkzeug")
        root.geometry("480x270")
        tk.Label(root, text="Lokaler Build und signierte Update-Datei", font=("Segoe UI", 13, "bold")).pack(pady=12)
        self.version = tk.StringVar(value="0.1.0")
        tk.Label(root, text="Release-Version").pack()
        tk.Entry(root, textvariable=self.version, width=22).pack(pady=4)
        tk.Button(root, text="Schluessel fuer FC und M10 erzeugen", command=self.keys, width=38).pack(pady=8)
        for label in VARIANTS:
            tk.Button(root, text=f"{label} bauen und signieren",
                      command=lambda name=label: self.build(name), width=38).pack(pady=4)
        tk.Label(root, text=f"Private Schluessel: {KEY_DIR} (nicht weitergeben).").pack(pady=10)

    def keys(self):
        password = simpledialog.askstring("Schluessel-Passwort", "Passwort zum Verschluesseln beider privaten Schluessel:", show="*")
        if not password or len(password) < 12:
            messagebox.showerror("Passwort", "Bitte ein Passwort mit mindestens 12 Zeichen eingeben.")
            return
        try:
            generate_keys(password)
            messagebox.showinfo("Fertig", "Schluesselpaare erstellt. Private Schluessel offline sichern.")
        except Exception as exc:
            messagebox.showerror("Fehler", str(exc))

    def build(self, label):
        version = self.version.get().strip()
        if not version or any(c not in "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-" for c in version):
            messagebox.showerror("Version", "Bitte eine einfache Versionsangabe ohne Leerzeichen eingeben.")
            return
        password = simpledialog.askstring("Schluessel-Passwort", "Passwort fuer den privaten Signaturschluessel:", show="*")
        if not password:
            return
        folder, sketch, slug = VARIANTS[label]
        try:
            build_and_sign(folder, sketch, slug, version, password)
            messagebox.showinfo("Fertig", f"{label} wurde gebaut und signiert. Datei liegt unter release/{slug}/{version}/")
        except Exception as exc:
            messagebox.showerror("Build fehlgeschlagen", str(exc))

if __name__ == "__main__":
    App(tk.Tk()).root.mainloop()
