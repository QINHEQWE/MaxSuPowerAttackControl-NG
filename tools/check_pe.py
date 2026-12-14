"""Minimal PE32+ inspector for validating the built SKSE plugin.

Usage: python check_pe.py <path-to-dll>
Reports machine, exports, imports, and (when present) the embedded
SKSEPlugin_Version descriptor bytes.
"""
from __future__ import annotations

import struct
import sys


def cstr(data: bytes, off: int) -> str:
    end = data.index(b"\x00", off)
    return data[off:end].decode("utf-8", errors="replace")


class PE:
    def __init__(self, path: str):
        self.data = data = open(path, "rb").read()
        if data[:2] != b"MZ":
            raise ValueError("not MZ")
        pe = struct.unpack_from("<I", data, 0x3C)[0]
        if data[pe : pe + 4] != b"PE\0\0":
            raise ValueError("not PE")
        self.pe = pe
        coff = pe + 4
        self.machine, self.nsections, self.timestamp = struct.unpack_from("<HHI", data, coff)
        opt_size = struct.unpack_from("<H", data, coff + 16)[0]
        self.opt = opt = coff + 20
        self.magic = struct.unpack_from("<H", data, opt)[0]
        if self.magic != 0x20B:
            raise ValueError(f"expected PE32+, magic=0x{self.magic:x}")
        self.image_base = struct.unpack_from("<Q", data, opt + 24)[0]
        self.image_size = struct.unpack_from("<I", data, opt + 56)[0]
        self.dd = opt + 112
        self.sections = []
        sec = opt + opt_size
        for i in range(self.nsections):
            name = data[sec : sec + 8].rstrip(b"\0").decode("ascii", errors="replace")
            vsize, vaddr, rsize, rptr = struct.unpack_from("<IIII", data, sec + 8)
            self.sections.append((name, vaddr, vsize, rptr, rsize))
            sec += 40

    def rva2off(self, rva: int) -> int:
        for _, vaddr, vsize, rptr, rsize in self.sections:
            if vaddr <= rva < vaddr + max(vsize, rsize):
                return rptr + (rva - vaddr)
        raise ValueError(f"RVA 0x{rva:x} not in any section")

    def dd_entry(self, index: int):
        rva, size = struct.unpack_from("<II", self.data, self.dd + index * 8)
        return rva, size

    def exports(self):
        rva, size = self.dd_entry(0)
        if not rva:
            return {}
        off = self.rva2off(rva)
        (_, _, _, _, _, _, nfuncs, nnames, addr_funcs, addr_names, addr_ords) = struct.unpack_from("<IIHHIIIIIII", self.data, off)
        funcs_off = self.rva2off(addr_funcs)
        names_off = self.rva2off(addr_names)
        ords_off = self.rva2off(addr_ords)
        result = {}
        for i in range(nnames):
            name_rva = struct.unpack_from("<I", self.data, names_off + i * 4)[0]
            ordinal = struct.unpack_from("<H", self.data, ords_off + i * 2)[0]
            func_rva = struct.unpack_from("<I", self.data, funcs_off + ordinal * 4)[0]
            result[cstr(self.data, self.rva2off(name_rva))] = (ordinal, func_rva)
        return result

    def imports(self):
        rva, size = self.dd_entry(1)
        if not rva:
            return {}
        off = self.rva2off(rva)
        result = {}
        while True:
            oft, ts, fwd, name_rva, ft = struct.unpack_from("<IIIII", self.data, off)
            if name_rva == 0:
                break
            dll = cstr(self.data, self.rva2off(name_rva))
            names = []
            thunk_rva = oft or ft
            if thunk_rva:
                toff = self.rva2off(thunk_rva)
                while True:
                    val = struct.unpack_from("<Q", self.data, toff)[0]
                    if val == 0:
                        break
                    if val & (1 << 63):
                        names.append(f"ordinal#{val & 0xFFFF}")
                    else:
                        names.append(cstr(self.data, self.rva2off(val & 0x7FFFFFFF) + 2))
                    toff += 8
            result[dll] = names
            off += 20
        return result


def decode_version(packed: int) -> str:
    return f"{(packed >> 24) & 0xFF}.{(packed >> 16) & 0xFF}.{(packed >> 4) & 0xFFF}.{packed & 0xF}"


def main(path: str) -> int:
    pe = PE(path)
    print(f"file: {path}")
    print(f"machine: 0x{pe.machine:x} ({'x64' if pe.machine == 0x8664 else '?'}), image base 0x{pe.image_base:x}, image size 0x{pe.image_size:x}")
    exports = pe.exports()
    print(f"exports ({len(exports)}):")
    for name, (ordinal, rva) in sorted(exports.items()):
        print(f"  {name} (ord {ordinal}) RVA 0x{rva:x}")
    imports = pe.imports()
    print(f"imported DLLs ({len(imports)}):")
    for dll in sorted(imports):
        funcs = imports[dll]
        print(f"  {dll}: {len(funcs)} functions")
    if "SKSEPlugin_Version" in exports:
        rva = exports["SKSEPlugin_Version"][1]
        off = pe.rva2off(rva)
        blob = pe.data[off : off + 0x350]
        (data_ver, plugin_ver) = struct.unpack_from("<II", blob, 0)
        name = blob[8:264].split(b"\0", 1)[0].decode("utf-8", errors="replace")
        author = blob[264:520].split(b"\0", 1)[0].decode("utf-8", errors="replace")
        email = blob[520:772].split(b"\0", 1)[0].decode("utf-8", errors="replace")
        (indep_ex, indep, xse_min) = struct.unpack_from("<II", blob, 0x304)[0], struct.unpack_from("<II", blob, 0x304)[1], struct.unpack_from("<I", blob, 0x34C)[0]
        print("SKSEPlugin_Version:")
        print(f"  dataVersion={data_ver}, pluginVersion=0x{plugin_ver:08x} ({decode_version(plugin_ver)})")
        print(f"  pluginName={name!r}, author={author!r}, supportEmail={email!r}")
        print(f"  versionIndependenceEx=0x{indep_ex:x}, versionIndependence=0x{indep:x}, xseMinimum=0x{xse_min:x} ({decode_version(xse_min)})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1]))
