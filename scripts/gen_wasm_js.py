#!/usr/bin/env python3
"""Convert web/game.wasm into a CSP-safe static ES module (web/game.wasm.js)
using Binaryen's wasm2js. Zero eval(), zero new Function(), zero WebAssembly.*."""

import re
import subprocess
import sys
from pathlib import Path

wasm_path = Path(sys.argv[1]) if len(sys.argv) > 1 else Path("web/game.wasm")
out_path = Path(sys.argv[2]) if len(sys.argv) > 2 else Path("web/game.wasm.js")
raw_path = Path("build/game.raw.js")
raw_path.parent.mkdir(parents=True, exist_ok=True)

subprocess.run(["wasm2js", "-O", str(wasm_path), "-o", str(raw_path)], check=True)
raw = raw_path.read_text(encoding="utf-8")

# Extract all `import { name } from 'env';` imports
import_re = re.compile(r"^import\s*\{\s*([^}]+?)\s*\}\s*from\s*'env';\s*$", re.MULTILINE)
imports = [m.group(1).strip() for m in import_re.finditer(raw)]
body = import_re.sub("", raw)

# Replace the trailing `export var ... = retasmFunc....;` block with a return
ret_idx = body.rfind("var retasmFunc = asmFunc(")
if ret_idx < 0:
    raise RuntimeError("Could not find `var retasmFunc = asmFunc(` in wasm2js output")

export_start = body.find("\nexport var ", ret_idx)
if export_start < 0:
    raise RuntimeError("Could not find export lines in wasm2js output")

call_block = body[ret_idx:export_start]
inner_body = body[:ret_idx]

destructure = ",\n    ".join(imports)
wrapped = (
    "// Auto-generated from web/game.wasm via wasm2js (CSP-safe static JS fallback).\n"
    "// Contains no dynamic code evaluation or WebAssembly runtime instantiation.\n"
    "export function instantiateWasmJs(imports) {\n"
    "  const {\n"
    f"    {destructure}\n"
    "  } = imports.env;\n"
    f"{inner_body}\n"
    f"{call_block}\n"
    "  return { exports: retasmFunc };\n"
    "}\n"
)

# Strict CSP safety verification on generated code
for forbidden in ("eval(", "new Function", "WebAssembly."):
    if forbidden in wrapped:
        raise RuntimeError(f"CSP safety check failed: found `{forbidden}` in {out_path}")

out_path.write_text(wrapped, encoding="utf-8")
print(f"Generated {out_path} ({out_path.stat().st_size // 1024} KB, {len(imports)} imports, CSP-safe)")
