# MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
"""Gera Instalar_<APARELHO>_VENENO_<versao>.exe. Uso: python faz_instalador.py <aparelho> <versao> (depois do faz_payload.py)"""
import shutil, subprocess, sys, tempfile
from pathlib import Path

A = Path(__file__).resolve().parent
alvo, ver = sys.argv[1:3]
nome = f"Instalar_{alvo.upper()}_VENENO_{ver}"
with tempfile.TemporaryDirectory() as td:
    subprocess.run([sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean", "--console", "--onedir", "--name", nome,
                    "--distpath", str(A / "dist"), "--workpath", td, "--specpath", td, "--paths", str(A / "bridge"),
                    "--add-data", f"{A / 'bridge'};bridge", "--add-data", f"{A / ('payload_' + alvo) / 'payload'};payload",
                    "--exclude-module", "numpy", "--exclude-module", "PIL", "--exclude-module", "tkinter",
                    *sum((["--hidden-import", m] for m in ("concurrent.futures", "sevenzip", "patcher", "ext4", "ext4_dir", "fitpatch", "xzblocks", "bridgepatch")), []),
                    str(A / "instalar.py")], check=True)
print("pronto", A / "dist" / nome)
