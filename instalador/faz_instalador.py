# MX5 VENENO | @JOHNSTARCZ (Starcz), 2026 | github.com/pagueobaixista-afk/headrush-mx5-veneno
"""Gera Instalar_<APARELHO>_VENENO_<versao>.exe. Uso: python faz_instalador.py <aparelho> <versao> (depois do faz_payload.py)"""
import shutil, subprocess, sys, tempfile
from pathlib import Path

A = Path(__file__).resolve().parent
alvo, ver = sys.argv[1:3]
nome = f"Instalar_{alvo.upper()}_VENENO_{ver}"
num = tuple((list(map(int, ver.lstrip("v").split("."))) + [0, 0, 0])[:4])
campos = [("CompanyName", "JOHNSTARCZ (community project)"), ("FileDescription", f"{alvo.capitalize()} VENENO {ver} installer (unofficial)"),
          ("FileVersion", ".".join(map(str, num))), ("InternalName", nome), ("OriginalFilename", nome + ".exe"), ("ProductName", "VENENO " + ver),
          ("ProductVersion", ".".join(map(str, num))), ("LegalCopyright", "GPL-3.0: JOHNSTARCZ")]
with tempfile.TemporaryDirectory() as td:
    vf = Path(td) / "versao.txt"
    vf.write_text("VSVersionInfo(ffi=FixedFileInfo(filevers=%r, prodvers=%r), kids=[StringFileInfo([StringTable('040904B0', [%s])]), VarFileInfo([VarStruct('Translation', [1033, 1200])])])"
                  % (num, num, ", ".join("StringStruct(%r, %r)" % c for c in campos)), encoding="utf-8")
    subprocess.run([sys.executable, "-m", "PyInstaller", "--noconfirm", "--clean", "--console", "--onedir", "--name", nome,
                    "--distpath", str(A / "dist"), "--workpath", td, "--specpath", td, "--paths", str(A / "bridge"), "--version-file", str(vf),
                    "--add-data", f"{A / 'bridge'};bridge", "--add-data", f"{A / ('payload_' + alvo) / 'payload'};payload",
                    "--exclude-module", "numpy", "--exclude-module", "PIL", "--exclude-module", "tkinter",
                    *sum((["--hidden-import", m] for m in ("concurrent.futures", "sevenzip", "patcher", "ext4", "ext4_dir", "fitpatch", "xzblocks", "bridgepatch")), []),
                    str(A / "instalar.py")], check=True)
print("pronto", A / "dist" / nome)
