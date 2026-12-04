#!/usr/bin/env python3
"""
Extract ALL 74 procedural creature closures (138 functions, 39 species: #0..#35, #130..#131, #202)
directly from Cube World Omega 0.2.5 cubeworld-avx2.dll (file SHA256 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17;
the c5c08b24... string in DLL_PATH below is only the legacy release folder name, not a file hash) into a portable
bytecode table for WebAssembly (web/wasm/omega-025.wasm).

Zero approximations: executes the exact 0.2.5 machine instructions in a sandboxed WASM VM.
"""

import ctypes as ct
import hashlib
import os
import re
import struct
from pathlib import Path
import pefile
import capstone as cs
from capstone.x86 import X86_OP_IMM, X86_OP_REG, X86_OP_MEM

ROOT = Path(__file__).resolve().parents[1]
DLL_PATH = Path(
    r"C:\Users\User\Downloads\CWOE\releases"
    r"\c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2"
    r"\cubeworld-avx2.dll"
)
EXPECTED_SHA = "574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17"

# Known boundary stubs in 0.2.5 cubeworld-avx2.dll
ENDPOINTS = {
    0x3a62b0: "finishMesh",
    0x13ae60: "invalidGrid",
    0x4f34c0: "copyBytes",   # VCRUNTIME140!memcpy
    0x4f34e0: "clearBytes",  # VCRUNTIME140!memset
    0x4eec14: "initHeader",  # _Init_thread_header (single-threaded no-op)
    0x4eecc8: "initFooter",  # _Init_thread_footer (single-threaded no-op)
}

REGISTER = {}
for i, names in enumerate((
    "al ax eax rax", "cl cx ecx rcx", "dl dx edx rdx", "bl bx ebx rbx",
    "spl sp esp rsp", "bpl bp ebp rbp", "sil si esi rsi", "dil di edi rdi",
)):
    REGISTER.update(dict.fromkeys(names.split(), i))
for i in range(8, 16):
    REGISTER.update(dict.fromkeys((f"r{i}{s}" for s in ("b", "w", "d", "")), i))


def lines(values, width=16):
    return "\n".join("    " + ",".join(values[i:i + width]) + "," for i in range(0, len(values), width))


def main():
    if hashlib.sha256(DLL_PATH.read_bytes()).hexdigest() != EXPECTED_SHA:
        raise ValueError("Expected 0.2.5 AVX2 DLL (c5c08b24...)")

    pe = pefile.PE(str(DLL_PATH))
    bounds = {e.struct.BeginAddress: e.struct.EndAddress for e in pe.DIRECTORY_ENTRY_EXCEPTION}
    iat = {}
    for entry in pe.DIRECTORY_ENTRY_IMPORT:
        for imp in entry.imports:
            name = imp.name.decode() if imp.name else str(imp.ordinal)
            iat[imp.address - pe.OPTIONAL_HEADER.ImageBase] = name

    # Discover all (race, part) -> invoke_rva from 0x145690
    os.add_dll_directory(str(DLL_PATH.parent))
    lib = ct.WinDLL(str(DLL_PATH))
    base = lib._handle
    fn_type = ct.WINFUNCTYPE(None, ct.c_void_p, ct.c_void_p)
    make_closure = fn_type(base + 0x145690)

    dispatch_map = []  # (race, part, rva, tmpl32, bodyOff, detailOff, varOff)
    roots = set()
    MAGIC_B = struct.pack("<I", 0x11223344)
    MAGIC_D = struct.pack("<I", 0x55667788)
    for race in range(203):
        for part in range(13):
            params = struct.pack("<IB3xIIB3x", race, part, 0x11223344, 0x55667788, 0xAA)
            cl = ct.create_string_buffer(64)
            make_closure(cl, params)
            ptr = ct.c_void_p.from_buffer(cl, 56).value
            if not ptr:
                continue
            vt = ct.c_void_p.from_address(ptr).value
            inv = ct.c_void_p.from_address(vt + 16).value - base
            tmpl = ct.string_at(ptr + 8, 36)
            b_off = tmpl.find(MAGIC_B)
            d_off = tmpl.find(MAGIC_D)
            # Check variant byte offset by re-running with variant=0x55
            params2 = struct.pack("<IB3xIIB3x", race, part, 0x11223344, 0x55667788, 0x55)
            cl2 = ct.create_string_buffer(64)
            make_closure(cl2, params2)
            ptr2 = ct.c_void_p.from_buffer(cl2, 56).value
            tmpl2 = ct.string_at(ptr2 + 8, 36)
            v_off = next((idx for idx in range(36) if tmpl[idx] != tmpl2[idx]), -1)
            dispatch_map.append((race, part, inv, tmpl, b_off, d_off, v_off))
            roots.add(inv)

    dis = cs.Cs(cs.CS_ARCH_X86, cs.CS_MODE_64)
    dis.detail = True

    def disasm_func(r):
        if r in bounds:
            end = bounds[r]
            return end, list(dis.disasm(pe.get_data(r, end - r), r))
        insns = []
        for ins in dis.disasm(pe.get_data(r, 0x400), r):
            if ins.mnemonic == "int3":
                break
            insns.append(ins)
            if ins.mnemonic == "ret":
                break
            if ins.mnemonic == "jmp" and ins.operands and ins.operands[0].type == X86_OP_IMM:
                break
        end = insns[-1].address + insns[-1].size if insns else r
        return end, insns

    pending = list(roots)
    functions = {}
    while pending:
        r = pending.pop()
        if r in functions or r in ENDPOINTS:
            continue
        end, insns = disasm_func(r)
        functions[r] = insns
        for ins in insns:
            if ins.mnemonic in ("call", "jmp") and ins.operands and ins.operands[0].type == X86_OP_IMM:
                t = ins.operands[0].imm
                if not (r <= t < end) and t not in ENDPOINTS:
                    pending.append(t)

    instructions = [i for r in sorted(functions) for i in functions[r]]
    pc = {i.address: n for n, i in enumerate(instructions)}

    operands = {(0, 0, 0, 16, 16, 1): 0}
    recipes = {}
    program = []
    constants = {}
    labels = {}
    ops = set()
    ymm_count = 0
    rip_data_min = 0xffffffff
    rip_data_max = 0

    for i in instructions:
        op = i.mnemonic
        args = []
        control = op == "call" or op.startswith("j")

        # Handle IAT indirect calls: call qword ptr [rip + disp]
        if op == "call" and len(i.operands) == 1 and i.operands[0].type == X86_OP_MEM:
            m = i.operands[0].mem
            if m.base and i.reg_name(m.base) == "rip":
                slot = i.address + i.size + m.disp
                imp_name = iat.get(slot)
                if imp_name == "sinf":
                    op = "callSinf"
                    ops.add(op)
                    program.append(recipes.setdefault((op, 0, 0, 0, 0), len(recipes)))
                    continue
                elif imp_name == "rand":
                    op = "callRand"
                    ops.add(op)
                    program.append(recipes.setdefault((op, 0, 0, 0, 0), len(recipes)))
                    continue
                else:
                    raise ValueError(f"Unexpected IAT call at 0x{i.address:x}: {imp_name} (slot 0x{slot:x})")

        for arg in i.operands:
            kind, size, base_r, index_r, scale, value = 0, arg.size, 16, 16, 1, 0
            if arg.type == X86_OP_IMM:
                value = arg.imm
                if control:
                    if value in ENDPOINTS:
                        op = ENDPOINTS[value] + ("Return" if op == "jmp" else "")
                        continue
                    value = pc[value]
            elif arg.type == X86_OP_REG:
                name = i.reg_name(arg.reg)
                if name.startswith("ymm"):
                    ymm_count += 1
                    kind, base_r = 2, int(name[3:])
                elif name.startswith("xmm"):
                    kind, base_r = 2, int(name[3:])
                else:
                    kind, base_r = 1, REGISTER[name]
            elif arg.type == X86_OP_MEM:
                kind, value = 3, arg.mem.disp
                if arg.mem.base and i.reg_name(arg.mem.base) == "rip":
                    value += i.address + i.size
                    if value < 0x600000:
                        # .rdata constant or jump table
                        count = 128 if op == "lea" else max(size, 16)
                        blob = pe.get_data(value, count)
                        for j, b in enumerate(blob):
                            constants[value + j] = b
                        rip_data_min = min(rip_data_min, value)
                        rip_data_max = max(rip_data_max, value + len(blob))
                        if op == "lea":
                            for rel, in struct.iter_unpack("<i", blob):
                                if value + rel in pc:
                                    labels[value + rel] = pc[value + rel]
                    else:
                        # .data / .bss global (e.g. static init guard / cached table) -> zero-initialized in VM data
                        pass
                else:
                    if arg.mem.base:
                        base_r = REGISTER[i.reg_name(arg.mem.base)]
                    if arg.mem.index:
                        index_r = REGISTER[i.reg_name(arg.mem.index)]
                    scale = arg.mem.scale
            else:
                raise ValueError(f"Unsupported operand: {i.mnemonic} {i.op_str}")
            key = (value & 0xffffffffffffffff, kind, size, base_r, index_r, scale)
            args.append(operands.setdefault(key, len(operands)))

        if op == "jmp" and i.operands and i.operands[0].type != X86_OP_IMM:
            op = "jumpTable"
        ops.add(op)
        args += [0] * (4 - len(args))
        program.append(recipes.setdefault((op, *args), len(recipes)))

    print(f"Extracted {len(functions)} functions, {len(program)} instructions, {len(recipes)} recipes, {len(operands)} operands")
    print(f"Constants: {len(constants)} bytes (0x{rip_data_min:x}..0x{rip_data_max:x}), labels: {len(labels)}, ymm refs: {ymm_count}")
    print(f"Unique ops ({len(ops)}): {sorted(ops)}")

    # --- Import audit (added 2026-12-03) -------------------------------------------------
    # The interpreter models THREE imported functions with sentinel pointers planted at
    # hard-coded IAT RVAs (omega_025_wasm.cpp: 0x54ca18 cosf, 0x54ca88 sinf, 0x54cb50 rand).
    # Painters reach them two ways: `call qword ptr [rip+disp]` (handled above) AND
    # `mov reg, qword ptr [rip+disp]` + `call reg` (10 stubs do this for rand(), 1 for
    # sinf/cosf).  The register form is NOT translated -- it only works because the sentinel
    # is read from the copied IAT slot.  Assert every IAT slot touched by ANY lifted
    # instruction is one of the three, so a new/changed import fails loudly at extract time
    # instead of becoming an interpreter fault 18 ("call to unknown target") at runtime.
    modelled = {0x54CA18: "cosf", 0x54CA88: "sinf", 0x54CB50: "rand"}
    iat_refs = {}  # slot rva -> list of (func_rva, insn_addr, how)
    for r in sorted(functions):
        for ins in functions[r]:
            for arg in ins.operands:
                if arg.type == X86_OP_MEM and arg.mem.base and ins.reg_name(arg.mem.base) == "rip":
                    slot = ins.address + ins.size + arg.mem.disp
                    if slot in iat:
                        how = "direct-call" if ins.mnemonic == "call" else "reg-load"
                        iat_refs.setdefault(slot, []).append((r, ins.address, how))
    bad = {s: v for s, v in iat_refs.items() if s not in modelled}
    if bad:
        raise ValueError(f"Unmodelled IAT imports reached by lifted code: "
                         + "; ".join(f"{iat[s]} (slot 0x{s:x}) via {v[0][2]} at 0x{v[0][1]:x}" for s, v in sorted(bad.items())))
    for s, name in modelled.items():
        if s not in iat_refs:
            raise ValueError(f"Modelled import {name} (IAT 0x{s:x}) is never referenced by the lifted code -- "
                             f"the interpreter sentinel at that RVA is stale")
    reg_rand = sum(1 for s, v in iat_refs.items() if iat[s] == "rand" for e in v if e[2] == "reg-load")
    print(f"IAT audit OK: {len(iat_refs)} import slots referenced "
          f"({', '.join(f'{iat[s]}=0x{s:x}' for s in sorted(iat_refs))}); "
          f"rand() via register-indirect load sites: {reg_rand}")

    out_dir = ROOT / "tools" / "generated"
    out_dir.mkdir(parents=True, exist_ok=True)
    out_path = out_dir / "Omega025Program.inc"

    # Capture .rdata Simplex noise tables copied via memcpy (0x52e6c8..0x52ec00)
    for addr in range(0x52e6c8, 0x52ec00):
        constants[addr] = pe.get_data(addr, 1)[0]

    # Compress constants into contiguous ranges or raw pairs
    const_items = sorted(constants.items())
    parts = [
        "// Auto-generated by tools/extract_omega025_wasm.py from 0.2.5 cubeworld-avx2.dll (c5c08b24).",
        "enum class Operation : unsigned char { " + ", ".join(sorted(ops)) + " };",
        "static constexpr Operand operands[] = {",
        lines(["{0x%xULL,%d,%d,%d,%d,%d}" % k for k in operands], 3),
        "};",
        "static constexpr Recipe recipes[] = {",
        lines(["{Operation::%s,%d,%d,%d,%d}" % k for k in recipes], 3),
        "};",
        "static constexpr uint16_t program[] = {",
        lines(list(map(str, program)), 24),
        "};",
        "struct DispatchEntry { uint16_t race; uint8_t part; int8_t bOff, dOff, vOff; uint32_t pc; uint8_t tmpl[36]; };",
        "static constexpr DispatchEntry dispatchTable[] = {",
        "\n".join(
            f"    {{{r},{p},{bo},{do},{vo},{pc[rva]},{{{','.join(str(b) for b in tmpl)}}}}},"
            for r, p, rva, tmpl, bo, do, vo in dispatch_map
        ),
        "};",
        "static constexpr Target targets[] = {",
        lines(["{0x%x,%d}" % k for k in sorted(labels.items())], 8),
        "};",
        "static constexpr Constant constants[] = {",
        lines(["{0x%x,%d}" % k for k in const_items], 10),
        "};",
    ]
    text = "\n".join(parts) + "\n"
    for word in ("and", "or", "not", "xor"):
        text = re.sub(r"\b" + word + r"\b", word + "_", text)
    out_path.write_text(text, encoding="utf-8", newline="\n")
    print(f"Wrote {out_path} ({out_path.stat().st_size / (1024*1024):.2f} MB)")


if __name__ == "__main__":
    main()
