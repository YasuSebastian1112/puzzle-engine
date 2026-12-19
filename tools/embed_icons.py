# ========================================================================= #
# PUZZLE ENGINE - 2D/3D GAME ENGINE
# ------------------------------------------------------------------------- #
# Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
# All rights reserved.
# ========================================================================= #

from pathlib import Path
import re
import sys

# Rutas por defecto relativas a la raiz del repositorio
DEFAULT_INPUT_DIR = Path("editor/assets")
DEFAULT_OUTPUT_DIR = Path("licenses_generated")
BYTES_PER_LINE = 16


def sanitize_symbol(name: str) -> str:
    # Convierte el nombre de archivo en un identificador valido en mayusculas
    clean = re.sub(r"[^a-zA-Z0-9]+", "_", name).strip("_").upper()
    if not clean:
        clean = "ASSET"
    if clean[0].isdigit():
        clean = "_" + clean
    return clean


def generate_header(png_path: Path, output_dir: Path) -> Path:
    data = png_path.read_bytes()
    stem_lower = re.sub(r"[^a-zA-Z0-9]+", "_", png_path.stem).strip("_").lower()
    symbol = f"{sanitize_symbol(png_path.stem)}_ICON_PNG"
    out_path = output_dir / f"{stem_lower}_icon.h"

    # Formatea el arreglo binario en bloques de 16 bytes hexadecimales por linea
    hex_lines = []
    for i in range(0, len(data), BYTES_PER_LINE):
        chunk = data[i : i + BYTES_PER_LINE]
        hex_lines.append("        " + ", ".join(f"0x{b:02X}" for b in chunk))

    array_body = ",\n".join(hex_lines)

    content = (
        "// ========================================================================= //\n"
        "// PUZZLE ENGINE - 2D/3D GAME ENGINE\n"
        "// ------------------------------------------------------------------------- //\n"
        "// Archivo generado automaticamente por tools/embed_icons.py\n"
        "// ========================================================================= //\n\n"
        "#pragma once\n\n"
        "#include <cstddef>\n\n"
        "namespace EmbeddedAssets {\n\n"
        f"    inline constexpr unsigned char {symbol}[] = {{\n"
        f"{array_body}\n"
        "    };\n\n"
        f"    inline constexpr size_t {symbol}_SIZE = {len(data)};\n\n"
        "} // namespace EmbeddedAssets\n"
    )

    output_dir.mkdir(parents=True, exist_ok=True)
    out_path.write_text(content, encoding="utf-8")
    return out_path


def main() -> int:
    # Permite pasar archivos especificos por argumento o procesar toda la carpeta editor/assets
    if len(sys.argv) > 1:
        inputs = [Path(arg) for arg in sys.argv[1:]]
    else:
        if not DEFAULT_INPUT_DIR.exists():
            print(f"No se encontro la carpeta: {DEFAULT_INPUT_DIR}")
            return 1
        inputs = sorted(DEFAULT_INPUT_DIR.glob("*.png"))

    if not inputs:
        print("No se encontraron archivos .png para embeber.")
        return 1

    for png in inputs:
        if not png.is_file():
            print(f"Omitido (no existe): {png}")
            continue
        out = generate_header(png, DEFAULT_OUTPUT_DIR)
        print(f"Generado: {out} ({png.stat().st_size} bytes)")

    return 0


if __name__ == "__main__":
    raise SystemExit(main())