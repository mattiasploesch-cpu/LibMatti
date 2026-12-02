#!/usr/bin/env python3
"""Generate LibMatti's public Java API surface from the pinned vendor sources.

The generator is deliberately deterministic: it reads Java declarations from
MCP-Reborn (vanilla Minecraft) and NeoForge, maps every exported class/method
to the LIBMATTI_ naming scheme and writes one C prototype plus one stub.  It
never rewrites method bodies and it never asks an LLM for anything.

    python3 tools/generate_libmatti_api.py

Outputs:
    library/src/libmatti/matti/api_generated.h
    library/src/libmatti/matti/api_generated.c

Existing implementations are left alone: a generated symbol is skipped when
the same LIBMATTI_ identifier is already declared or defined anywhere under
library/src.
"""

from __future__ import annotations

import argparse
import re
import sys
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MCP_ROOT = ROOT / "vendor/MCP-Reborn/src/main/java"
NEOFORGE_ROOT = ROOT / "vendor/NeoForge/src/main/java"
FML_ROOT = ROOT / "vendor/FancyModLoader/loader/src/main/java"
OUT_H = ROOT / "library/src/libmatti/matti/api_generated.h"
OUT_C = ROOT / "library/src/libmatti/matti/api_generated.c"
OUT_EXPORTS = ROOT / "library/src/libmatti/matti/api_exports.h"

PACKAGE_RE = re.compile(r"(?m)^\s*package\s+([\w.]+)\s*;")
IMPORT_RE = re.compile(r"(?m)^\s*import\s+(?:static\s+)?([\w.]+?)(\.\*)?\s*;")
TOKEN_RE = re.compile(r"\bLIBMATTI_[A-Za-z0-9_]+\b")

METHOD_RE = re.compile(
    r"(?P<mods>\b(?:public|protected)\b"
    r"(?:\s+(?:static|final|abstract|synchronized|native|default|strictfp))*)"
    r"\s+(?:<[^<>{};()]+>\s*)?"
    r"(?P<ret>[A-Za-z_$][\w$.]*(?:\s*<[^;{}()]*>)?(?:\s*\[\s*\])*)\s+"
    r"(?P<name>[A-Za-z_$]\w*)\s*"
    r"\((?P<params>[^()]*)\)\s*"
    r"(?:throws\s+[^{;]+)?\s*(?:\{|;)",
    re.S,
)

PRIMITIVES = {
    "void": "void",
    "boolean": "int",
    "byte": "int",
    "short": "int",
    "char": "int",
    "int": "int",
    "long": "long long",
    "float": "float",
    "double": "double",
}

WRAPPERS = {
    "Boolean": "int",
    "Byte": "int",
    "Short": "int",
    "Character": "int",
    "Integer": "int",
    "Long": "long long",
    "Float": "float",
    "Double": "double",
}

JAVA_COLLECTIONS = {
    "List",
    "Set",
    "Map",
    "Collection",
    "Iterable",
    "Iterator",
    "Optional",
    "Stream",
    "Supplier",
    "Consumer",
    "Function",
    "Predicate",
    "BiFunction",
    "BiConsumer",
    "CompletableFuture",
    "Future",
}

TYPE_VARIABLE_RE = re.compile(r"^[A-Z][0-9]?$")


@dataclass
class Method:
    fqn: str
    prefix: str
    name: str
    ret: str
    params: list[tuple[str, str]]
    package: str
    imports: dict[str, str]
    wildcards: list[str]
    source: str
    static: bool
    protected: bool
    c_name: str = ""


@dataclass
class FileInfo:
    path: Path
    root: Path
    package: str
    fqn: str
    stem: str
    text: str
    imports: dict[str, str] = field(default_factory=dict)
    wildcards: list[str] = field(default_factory=list)


def strip_java(text: str) -> str:
    """Remove comments and literal contents while preserving code structure."""
    out: list[str] = []
    i = 0
    n = len(text)
    state = "code"
    while i < n:
        c = text[i]
        if state == "code":
            if c == "/" and i + 1 < n and text[i + 1] == "/":
                out.append(" ")
                state = "line"
                i += 2
            elif c == "/" and i + 1 < n and text[i + 1] == "*":
                out.append(" ")
                state = "block"
                i += 2
            elif text.startswith('"""', i):
                out.append(" ")
                state = "textblock"
                i += 3
            elif c == '"':
                out.append(" ")
                state = "string"
                i += 1
            elif c == "'":
                out.append(" ")
                state = "char"
                i += 1
            else:
                out.append(c)
                i += 1
        elif state == "line":
            if c == "\n":
                out.append("\n")
                state = "code"
            i += 1
        elif state == "block":
            if c == "*" and i + 1 < n and text[i + 1] == "/":
                out.append(" ")
                state = "code"
                i += 2
            else:
                if c == "\n":
                    out.append("\n")
                i += 1
        elif state == "string":
            if c == "\\" and i + 1 < n:
                i += 2
            elif c == '"':
                out.append(" ")
                state = "code"
                i += 1
            else:
                i += 1
        elif state == "char":
            if c == "\\" and i + 1 < n:
                i += 2
            elif c == "'":
                out.append(" ")
                state = "code"
                i += 1
            else:
                i += 1
        elif state == "textblock":
            if text.startswith('"""', i):
                out.append(" ")
                state = "code"
                i += 3
            else:
                i += 1
    return "".join(out)


def strip_annotations(text: str) -> str:
    return re.sub(r"@[A-Za-z_$][\w$.]*(?:\s*\([^)]*\))?", " ", text)


def erase_generics(text: str) -> str:
    out: list[str] = []
    depth = 0
    for ch in text:
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth = max(0, depth - 1)
        elif depth == 0:
            out.append(ch)
    return "".join(out).strip()


def cap_segment(segment: str) -> str:
    if not segment:
        return segment
    return segment[:1].upper() + segment[1:]


def sanitize(name: str) -> str:
    name = name.replace("$", "_").replace(".", "_")
    return re.sub(r"[^A-Za-z0-9_]", "_", name)


def c_method_name(name: str) -> str:
    """Match the existing LibMatti convention: parse -> Parse, getX -> GetX."""
    name = sanitize(name)
    if not name:
        return name
    return name[:1].upper() + name[1:]


def raw_prefix(fqn: str) -> str:
    if fqn.startswith("net.minecraft."):
        rest = fqn[len("net.minecraft."):]
        return "LIBMATTI_MC_" + sanitize(rest.split(".")[-1])
    if fqn.startswith("net.neoforged.neoforge."):
        rest = fqn[len("net.neoforged.neoforge."):]
        parts = rest.split(".")
        package_parts = [cap_segment(p) for p in parts[:-1]]
        return "LIBMATTI_NEOFORGE_" + "_".join(package_parts + [sanitize(parts[-1])])
    if fqn.startswith("net.neoforged.fml."):
        rest = fqn[len("net.neoforged.fml."):]
        parts = rest.split(".")
        # FML classes below fml.event use the full package path in the C port
        # (e.g. LIBMATTI_FML_Event_Lifecycle_FMLClientSetupEvent).  The other
        # FML packages keep the established short names (LIBMATTI_FML_ModContainer).
        if parts and parts[0] == "event":
            package_parts = [cap_segment(p) for p in parts[:-1]]
            return "LIBMATTI_FML_" + "_".join(package_parts + [sanitize(parts[-1])])
        return "LIBMATTI_FML_" + sanitize(parts[-1])
    if fqn.startswith("net.neoforged.bus."):
        return "LIBMATTI_BUS_" + sanitize(fqn.split(".")[-1])
    if fqn.startswith("net.neoforged."):
        return "LIBMATTI_NEOFORGE_" + sanitize(fqn[len("net.neoforged."):])
    return "LIBMATTI_RELINK_" + sanitize(fqn)


def strip_c_comments(text: str) -> str:
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"//[^\n]*", " ", text)
    return text


def collect_existing() -> tuple[set[str], dict[str, str], dict[str, str]]:
    """Collect existing symbols, C type kinds and the header that declares them."""
    functions: set[str] = set()
    kinds: dict[str, str] = {}
    headers: dict[str, str] = {}
    library_root = ROOT / "library/src"
    for path in sorted(library_root.rglob("*")):
        if path.suffix not in (".h", ".c"):
            continue
        if path.name in ("api_generated.h", "api_generated.c"):
            continue
        try:
            text = path.read_text(errors="replace")
        except OSError:
            continue
        clean = strip_c_comments(text)
        functions.update(TOKEN_RE.findall(clean))
        relative = str(path.relative_to(library_root))
        for m in re.finditer(r"\btypedef\s+(struct|enum|union)\s+(LIBMATTI_[A-Za-z0-9_]+)", clean):
            kinds.setdefault(m.group(2), m.group(1))
            if path.suffix == ".h":
                headers.setdefault(m.group(2), relative)
        for m in re.finditer(r"\b(struct|enum|union)\s+(LIBMATTI_[A-Za-z0-9_]+)\s*\{", clean):
            kinds.setdefault(m.group(2), m.group(1))
            if path.suffix == ".h":
                headers.setdefault(m.group(2), relative)
        # Anonymous "typedef enum { ... } Name;" / "typedef struct { ... } Name;"
        # cannot be forward-declared at all. Include their real header instead.
        for m in re.finditer(
            r"\btypedef\s+(?:struct|enum|union)\s*\{.*?\}\s*(LIBMATTI_[A-Za-z0-9_]+)\s*;",
            clean,
            re.S,
        ):
            kinds.setdefault(m.group(1), "other")
            if path.suffix == ".h":
                headers.setdefault(m.group(1), relative)
        for m in re.finditer(r"\btypedef\s+([^;{}\n]+?)\s*(LIBMATTI_[A-Za-z0-9_]+)\s*;", clean):
            body = m.group(1).strip()
            if body.startswith("struct ") or body.startswith("enum ") or body.startswith("union "):
                continue
            # A real C alias (primitive, pointer, function pointer, ...) wins
            # over any forward struct declaration: it cannot be a struct tag.
            kinds[m.group(2)] = "other"
            if path.suffix == ".h":
                headers[m.group(2)] = relative
        for m in re.finditer(
            r"\btypedef\s+[^;{}\n]*?\(\s*\*\s*(LIBMATTI_[A-Za-z0-9_]+)\s*\)",
            clean,
        ):
            kinds[m.group(1)] = "other"
            if path.suffix == ".h":
                headers[m.group(1)] = relative
    return functions, kinds, headers


def split_top(text: str, separator: str = ",") -> list[str]:
    parts: list[str] = []
    depth = 0
    start = 0
    for i, ch in enumerate(text):
        if ch in "<[(":
            depth += 1
        elif ch in ">])":
            depth = max(0, depth - 1)
        elif ch == separator and depth == 0:
            parts.append(text[start:i])
            start = i + 1
    parts.append(text[start:])
    return parts


def parse_params(text: str) -> list[tuple[str, str]] | None:
    params: list[tuple[str, str]] = []
    for raw in split_top(text):
        raw = raw.strip()
        if not raw:
            continue
        raw = re.sub(r"\bfinal\b", " ", raw)
        raw = strip_annotations(raw).strip()
        raw = raw.replace("...", "[]")
        if not raw:
            continue
        fields = raw.rsplit(None, 1)
        if len(fields) != 2:
            return None
        type_part, name = fields
        name = name.strip()
        if name.endswith("[]"):
            name = name[:-2].strip()
            type_part += "[]"
        name = re.sub(r"[^A-Za-z0-9_$]", "_", name)
        if not name or not type_part:
            return None
        params.append((type_part, name))
    return params


def resolve_fqn_type(
    fqn: str,
    prefix_map: dict[str, str],
    type_kinds: dict[str, str],
    type_headers: dict[str, str],
) -> tuple[str, str] | None:
    prefix = prefix_map.get(fqn)
    if prefix is None:
        if fqn.startswith("net.minecraft.") or fqn.startswith("net.neoforged."):
            prefix = raw_prefix(fqn)
        else:
            return None
    kind = type_kinds.get(prefix)
    if kind == "other" and prefix not in type_headers:
        return None
    return prefix + " *", prefix


def map_type(
    raw: str,
    package: str,
    imports: dict[str, str],
    wildcards: list[str],
    class_index: dict[str, str],
    simple_index: dict[str, list[str]],
    prefix_map: dict[str, str],
    type_kinds: dict[str, str],
    type_headers: dict[str, str],
) -> tuple[str, str | None]:
    raw = raw.strip()
    raw = re.sub(r"\s+", " ", raw)
    raw = strip_annotations(raw).strip()
    raw = raw.replace("...", "[]")
    if raw.endswith("[]"):
        return "void *", None
    if raw.startswith("?"):
        return "void *", None

    base = erase_generics(raw).strip()
    if base in PRIMITIVES:
        return PRIMITIVES[base], None
    if base in ("String", "CharSequence"):
        return "const char *", None
    if base in ("Object", "Class", "Throwable"):
        return "void *", None
    if base in WRAPPERS:
        return WRAPPERS[base], None
    if base in JAVA_COLLECTIONS:
        return "void *", None
    if not base or TYPE_VARIABLE_RE.match(base):
        return "void *", None

    simple = base.split(".")[-1]
    if simple in WRAPPERS:
        return WRAPPERS[simple], None
    if simple in ("String", "CharSequence"):
        return "const char *", None
    if simple in ("Object", "Class", "Throwable") or simple in JAVA_COLLECTIONS:
        return "void *", None

    target: str | None = None
    if "." in base and not base.startswith("net."):
        if base.startswith("java."):
            return "void *", None
        target = base
    elif simple in imports:
        target = imports[simple]
    elif f"{package}.{simple}" in class_index:
        target = f"{package}.{simple}"
    elif simple in class_index:
        target = simple
    elif len(simple_index.get(simple, [])) == 1:
        target = simple_index[simple][0]
    elif simple in prefix_map:
        target = simple

    if target is None:
        # An unresolved type is kept as an opaque pointer rather than guessing
        # a package. The method name is what matters for relinking.
        return "void *", None
    resolved = resolve_fqn_type(target, prefix_map, type_kinds, type_headers)
    if resolved is None:
        return "void *", None
    return resolved


def public_type_name(text: str, stem: str) -> bool:
    pattern = (
        r"\bpublic\s+(?:(?:final|abstract|sealed|non-sealed|static|strictfp)\s+)*"
        r"(?:class|interface|enum|record|@interface)\s+" + re.escape(stem) + r"\b"
    )
    return re.search(pattern, text) is not None


def read_files() -> list[FileInfo]:
    files: list[FileInfo] = []
    roots = [MCP_ROOT, NEOFORGE_ROOT, FML_ROOT]
    for root in roots:
        if not root.is_dir():
            continue
        for path in sorted(root.rglob("*.java")):
            if path.name in ("package-info.java", "module-info.java"):
                continue
            try:
                text = path.read_text(errors="replace")
            except OSError:
                continue
            stripped = strip_java(text)
            package_match = PACKAGE_RE.search(stripped)
            if not package_match:
                continue
            package = package_match.group(1)
            if not (package.startswith("net.minecraft") or package.startswith("net.neoforged")):
                continue
            stem = path.stem
            if not public_type_name(stripped, stem):
                continue
            fqn = f"{package}.{stem}"
            imports: dict[str, str] = {}
            wildcards: list[str] = []
            for m in IMPORT_RE.finditer(stripped):
                imported = m.group(1)
                if m.group(2):
                    wildcards.append(imported)
                else:
                    imports[imported.rsplit(".", 1)[-1]] = imported
            files.append(FileInfo(path, root, package, fqn, stem, stripped, imports, wildcards))
    return files


def build_prefix_map(files: list[FileInfo]) -> dict[str, str]:
    owners: dict[str, list[str]] = defaultdict(list)
    for info in files:
        owners[raw_prefix(info.fqn)].append(info.fqn)
    prefix_map: dict[str, str] = {}
    for prefix, fqns in owners.items():
        if len(fqns) == 1:
            prefix_map[fqns[0]] = prefix
        else:
            for fqn in fqns:
                prefix_map[fqn] = "LIBMATTI_" + sanitize(fqn).upper()
    return prefix_map


def parse_file_methods(
    info: FileInfo,
    class_index: dict[str, str],
    simple_index: dict[str, list[str]],
    prefix_map: dict[str, str],
    type_kinds: dict[str, str],
    type_headers: dict[str, str],
) -> list[Method]:
    method_text = strip_annotations(info.text)
    methods: list[Method] = []
    seen: set[tuple[str, str, tuple[tuple[str, str], ...]]] = set()
    for match in METHOD_RE.finditer(method_text):
        mods = match.group("mods")
        if "private" in mods:
            continue
        name = match.group("name")
        if name == info.stem or name.startswith("<"):
            continue
        raw_ret = match.group("ret").strip()
        if raw_ret in ("return", "new", "throw", "case", "assert", "else"):
            continue
        params = parse_params(match.group("params"))
        if params is None:
            continue
        c_params: list[tuple[str, str]] = []
        for raw_type, pname in params:
            ctype, _ = map_type(
                raw_type,
                info.package,
                info.imports,
                info.wildcards,
                class_index,
                simple_index,
                prefix_map,
                type_kinds,
                type_headers,
            )
            c_params.append((ctype, pname))
        c_ret, _ = map_type(
            raw_ret,
            info.package,
            info.imports,
            info.wildcards,
            class_index,
            simple_index,
            prefix_map,
            type_kinds,
            type_headers,
        )
        key = (name, c_ret, tuple(c_params))
        if key in seen:
            continue
        seen.add(key)
        methods.append(
            Method(
                fqn=info.fqn,
                prefix=prefix_map[info.fqn],
                name=name,
                ret=c_ret,
                params=c_params,
                package=info.package,
                imports=info.imports,
                wildcards=info.wildcards,
                source=str(info.path.relative_to(ROOT)),
                static="static" in mods.split(),
                protected="protected" in mods.split(),
            )
        )
    return methods


def assign_names(methods: list[Method], existing: set[str]) -> list[Method]:
    by_base: dict[str, list[Method]] = defaultdict(list)
    for method in methods:
        by_base[f"{method.prefix}_{c_method_name(method.name)}"].append(method)

    kept: list[Method] = []
    for base in sorted(by_base):
        group = by_base[base]
        group.sort(key=lambda m: (tuple(t for t, _ in m.params), m.ret))
        for index, method in enumerate(group):
            candidate = base if index == 0 else f"{base}_{index + 1}"
            while candidate in existing:
                candidate += "_x"
            method.c_name = candidate
            existing.add(candidate)
            kept.append(method)
    return kept


def default_return(ret: str) -> str:
    if ret == "void":
        return ""
    if ret.endswith("*"):
        return "return NULL;"
    if ret == "float":
        return "return 0.0f;"
    if ret == "double":
        return "return 0.0;"
    return "return 0;"


def unique_names(params: list[tuple[str, str]], receiver: str | None) -> list[str]:
    used: set[str] = set()
    if receiver:
        used.add(receiver)
    names: list[str] = []
    for _, name in params:
        candidate = name
        while candidate in used:
            candidate += "_"
        used.add(candidate)
        names.append(candidate)
    return names


def emit_header(
    methods: list[Method],
    prefix_map: dict[str, str],
    type_kinds: dict[str, str],
    type_headers: dict[str, str],
) -> str:
    lines: list[str] = [
        "/* Generated by tools/generate_libmatti_api.py - DO NOT EDIT. */",
        "/* One declaration per exported vanilla/NeoForge Java method. */",
        "#ifndef LIBMATTI_MATTI_API_GENERATED_H",
        "#define LIBMATTI_MATTI_API_GENERATED_H",
        "",
        "#include <stddef.h>",
        "#include <stdint.h>",
        "",
        '#include "libmatti/mod.h"',
        "",
    ]
    lines.extend(
        f'#include "{header}"'
        for header in sorted(
            {
                type_headers[type_name]
                for type_name in type_headers
                if type_kinds.get(type_name) in ("enum", "other")
            }
        )
    )
    lines.extend(
        [
            "",
            "#ifndef LIBMATTI_API",
        "#define LIBMATTI_API",
        "#endif",
        "",
        '#ifdef __cplusplus',
        'extern "C" {',
        "#endif",
        "",
        "/* Java object types used by the generated API. */",
        ]
    )
    types: set[str] = set()
    for fqn, prefix in prefix_map.items():
        types.add(prefix)
    # Signatures can also mention a class that was filtered out as non-public.
    for method in methods:
        for ctype, _ in method.params:
            if ctype.startswith("LIBMATTI_") and ctype.endswith(" *"):
                types.add(ctype[:-2].strip())
        if method.ret.startswith("LIBMATTI_") and method.ret.endswith(" *"):
            types.add(method.ret[:-2].strip())
    # Forward-declare the Java object types with their real C kind. Structs use
    # the usual opaque tag; enums need an enum forward declaration because a
    # struct tag would conflict with the ported enum header. `other` typedefs
    # are included from their real header (or are mapped to void * upstream).
    for type_name in sorted(types):
        kind = type_kinds.get(type_name, "struct")
        if kind in ("enum", "other") and type_name in type_headers:
            continue
        if kind == "enum":
            lines.append(f"typedef enum {type_name} {type_name};")
        elif kind == "union":
            lines.append(f"typedef union {type_name} {type_name};")
        elif kind == "other":
            continue
        else:
            lines.append(f"typedef struct {type_name} {type_name};")
    lines.append("")

    by_class: dict[str, list[Method]] = defaultdict(list)
    for method in methods:
        by_class[method.fqn].append(method)
    for fqn in sorted(by_class):
        lines.append(f"/* Java: {fqn} */")
        for method in sorted(by_class[fqn], key=lambda m: m.c_name):
            params = []
            if not method.static:
                params.append(f"{method.prefix} *self")
            params.extend(f"{ctype} {name}" for ctype, name in method.params)
            lines.append(
                f"LIBMATTI_API {method.ret} {method.c_name}({', '.join(params) if params else 'void'});"
            )
        lines.append("")

    lines.extend(
        [
            '#ifdef __cplusplus',
            "}",
            "#endif",
            "",
            "#endif",
            "",
        ]
    )
    return "\n".join(lines)


def emit_exports() -> str:
    """Every hand-written Minecraft/NeoForge port header, for mod.h."""
    library_root = ROOT / "library/src"
    roots = [
        library_root / "libmatti/net/minecraft",
        library_root / "libmatti/net/neoforged",
    ]
    headers: list[str] = []
    for root in roots:
        for path in sorted(root.rglob("*.h")):
            headers.append(str(path.relative_to(library_root)))
    lines = [
        "/* Generated by tools/generate_libmatti_api.py - DO NOT EDIT. */",
        "/* The complete Minecraft + NeoForge port surface. */",
        "#ifndef LIBMATTI_MATTI_API_EXPORTS_H",
        "#define LIBMATTI_MATTI_API_EXPORTS_H",
        "",
    ]
    lines.extend(f'#include "{header}"' for header in headers)
    lines.extend(["", "#endif", ""])
    return "\n".join(lines)


def emit_source(methods: list[Method]) -> str:
    lines: list[str] = [
        "/* Generated by tools/generate_libmatti_api.py - DO NOT EDIT. */",
        '#include "libmatti/matti/api_generated.h"',
        '#include "libmatti/matti/NotImplementedException.h"',
        "",
        "#include <stddef.h>",
        "",
    ]
    by_class: dict[str, list[Method]] = defaultdict(list)
    for method in methods:
        by_class[method.fqn].append(method)
    for fqn in sorted(by_class):
        lines.append(f"/* Java: {fqn} */")
        for method in sorted(by_class[fqn], key=lambda m: m.c_name):
            receiver = None if method.static else "self"
            arg_names = unique_names(method.params, receiver)
            params = []
            if receiver:
                params.append(f"{method.prefix} *self")
            params.extend(f"{ctype} {name}" for (ctype, _), name in zip(method.params, arg_names))
            lines.append(f"{method.ret} {method.c_name}({', '.join(params) if params else 'void'})")
            lines.append("{")
            lines.append(
                f'    LIBMATTI_NotImplementedException("{fqn}#{method.name}");'
            )
            if receiver:
                lines.append("    (void) self;")
            for name in arg_names:
                lines.append(f"    (void) {name};")
            ret = default_return(method.ret)
            if ret:
                lines.append(f"    {ret}")
            lines.append("}")
            lines.append("")
    return "\n".join(lines)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--allow-missing-mcp", action="store_true",
                        help="generate NeoForge-only output when MCP-Reborn has no sources yet")
    parser.add_argument("--check", action="store_true",
                        help="only report counts; do not write files")
    args = parser.parse_args()

    if not MCP_ROOT.is_dir() and not args.allow_missing_mcp:
        print(f"error: {MCP_ROOT} is missing; run MCP-Reborn ':extractMapped' first", file=sys.stderr)
        return 2
    if not NEOFORGE_ROOT.is_dir():
        print(f"error: {NEOFORGE_ROOT} is missing", file=sys.stderr)
        return 2

    files = read_files()
    if not files:
        print("error: no public Java files found", file=sys.stderr)
        return 2
    class_index = {info.fqn: info.fqn for info in files}
    simple_index: dict[str, list[str]] = defaultdict(list)
    for info in files:
        simple_index[info.stem].append(info.fqn)
    prefix_map = build_prefix_map(files)
    existing_functions, type_kinds, type_headers = collect_existing()

    methods: list[Method] = []
    for info in files:
        methods.extend(parse_file_methods(
            info, class_index, simple_index, prefix_map, type_kinds, type_headers
        ))
    methods = assign_names(methods, existing_functions)

    print(f"classes: {len(files)}")
    print(f"methods generated: {len(methods)}")
    print(f"types: {len(prefix_map)}")
    if args.check:
        return 0

    OUT_H.parent.mkdir(parents=True, exist_ok=True)
    OUT_H.write_text(emit_header(methods, prefix_map, type_kinds, type_headers))
    OUT_C.write_text(emit_source(methods))
    OUT_EXPORTS.write_text(emit_exports())
    print(f"wrote {OUT_H.relative_to(ROOT)}")
    print(f"wrote {OUT_C.relative_to(ROOT)}")
    print(f"wrote {OUT_EXPORTS.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
