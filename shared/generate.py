"""Generate matching Amiga library vectors, data accessors and client imports."""

import argparse
import hashlib
from pathlib import Path
import re
import subprocess

CONTROL = ("_clib3_open", "_clib3_close", "_clib3_expunge", "_clib3_reserved", "_clib3_run")
EXCLUDED = {
    "__start", "__main", "_main", "_init", "_fini",
    "___CTOR_LIST__", "___DTOR_LIST__", "___INIT_LIST__", "___EXIT_LIST__",
    "___get_a4", "___set_a4", "_geta4", "___ctype_table",
}
SYMBOL = re.compile(r"^[A-Za-z_][A-Za-z_0-9]*$")


def scan(nm, objects):
    output = subprocess.check_output([nm, "-g", "--defined-only", *objects], text=True)
    symbols = {}
    for line in output.splitlines():
        fields = line.split()
        if len(fields) == 3 and SYMBOL.fullmatch(fields[2]):
            symbols.setdefault(fields[2], fields[1])
    return symbols


def data_declarations(include):
    declarations = []
    for path in sorted(include.rglob("*.h")):
        for declaration in re.finditer(r"^extern ([^;\n()]+);", path.read_text(errors="surrogateescape"), re.M):
            match = re.fullmatch(r"(.*?)(\w+)(\[\])?", declaration.group(1))
            if match:
                c_type, name, array = match.groups()
                declarations.append((path, declaration.group(), c_type.strip(), name, bool(array), None))
        for match in re.finditer(r"^extern ([^;\n()]+?)\(\s*\*\s*(\w+)\s*\)(\([^;\n]*\));", path.read_text(errors="surrogateescape"), re.M):
            c_type, name, arguments = match.groups()
            declarations.append((path, match.group(), c_type.strip(), name, False, arguments))
    return declarations


def generate(nm, source, output, objects, profile, libgcc):
    symbols = scan(nm, objects)
    compiler_helpers = scan(nm, [libgcc])
    data = [
        item for item in data_declarations(source)
        if "_" + item[3] in symbols
        and (symbols["_" + item[3]] in "DBRSGC" or item[4])
    ]
    functions = sorted(
        symbol for symbol, kind in symbols.items()
        if kind in "TW" and symbol.startswith("_")
        and symbol not in EXCLUDED and symbol not in compiler_helpers
    )
    exports = functions + ["___clib3_addr_" + item[3] for item in data]
    fingerprint = hashlib.sha256()
    for path in sorted(source.rglob("*.h")):
        fingerprint.update(str(path.relative_to(source)).encode() + b"\0" + path.read_bytes())
    fingerprint.update(Path(__file__).with_name("interface.h").read_bytes())
    fingerprint.update(Path(__file__).read_bytes())
    fingerprint.update("\n".join(CONTROL).encode() + b"\0")
    fingerprint.update(profile.encode() + b"\0" + "\n".join(exports).encode())
    abi = int.from_bytes(fingerprint.digest()[:4], "big")
    vectors = [
        ".text", ".even", ".globl _clib3_abi", "_clib3_abi:", f".long {abi}",
        ".globl _clib3_vectors", "_clib3_vectors:",
        *[f".long {symbol}" for symbol in (*CONTROL, *exports)], ".long -1",
    ]
    imports = [
        ".text", ".even", ".globl _clib3_client_abi", "_clib3_client_abi:", f".long {abi}",
    ]
    for index, symbol in enumerate(exports, len(CONTROL) + 1):
        imports.extend(
            (f".globl {symbol}", f"{symbol}:", "move.l _Clib3Base,-(%sp)",
             f"sub.l #{index * 6},(%sp)", "rts")
        )
    for path, declaration, c_type, name, array, arguments in data:
        getter = "__clib3_addr_" + name
        address = f"_{name}" if array else f"%a4@(_{name}:W)"
        vectors.extend(
            (f"_{getter}:", f"lea {address},%a0",
             "move.l %a0,%d0", "rts")
        )
        header = output / "include" / path.relative_to(source)
        contents = header.read_text(errors="surrogateescape")
        value = f"{getter}()" if array else f"(*{getter}())"
        prototype = f"extern {c_type} (**{getter}(void)){arguments};" if arguments else f"extern {c_type} *{getter}(void);"
        header.write_text(contents.replace(declaration, f"{prototype}\n#define {name} {value}", 1),
                          errors="surrogateescape")

    (output / "vectors.S").write_text("\n".join(vectors) + "\n")
    (output / "imports.S").write_text("\n".join(imports) + "\n")
    (output / "exports.txt").write_text("\n".join(exports) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", required=True)
    parser.add_argument("--nm", required=True)
    parser.add_argument("--libgcc", required=True)
    parser.add_argument("--include", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("objects", nargs="+")
    args = parser.parse_args()
    generate(args.nm, args.include, args.output, args.objects, args.profile, args.libgcc)
