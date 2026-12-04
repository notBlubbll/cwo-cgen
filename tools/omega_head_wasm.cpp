// Freestanding WebAssembly build of the real Omega playable head painter
// (0..15 playable races + Mermaid/Merman via race 3/2).
//
// STATUS (audit 2026-12-03): SUPERSEDED AND CURRENTLY UNBUILDABLE.
//   - This translator needs `generated/OmegaHeadProgram.inc`, which was never committed and
//     no extractor in the repo produces it.  Building it fails with
//     `fatal error: 'generated/OmegaHeadProgram.inc' file not found` (verified).
//   - Its artifact `web/wasm/omega-head.wasm` was deleted in commit 49f64d9, when
//     omega-025.wasm (tools/omega_025_wasm.cpp) took over every painter, including heads.
//   - Nothing in web/ references it any more; docs/CHAR_TGEN_RULES.md still claims heads
//     are "Live in web/wasm/omega-head.wasm" -- that statement is stale.
//   - The head-variant feature it provided (paint_head(race, body, detail, variant)) is
//     covered by omega-025.wasm's paint_part(race, 0, body, detail, variant); variants
//     1,2,3,4,255 were verified byte-identical to the real 0.2.5 DLL (240/240 jobs).
//   Keep for reference, or delete together with the stale doc line.  Do NOT use it as a
//   source of truth for 0.2.5 behaviour -- it has no program to interpret.
//
// Compiles with:
//   clang++ --target=wasm32 -O2 -nostdlib -fno-exceptions -fno-rtti
//     -I"C:\Users\User\Desktop\EXPERIMENTS\CWO-BUILD\Infinite-Cubes\cubeworld3\src\game"
//     -Wl,--no-entry -Wl,--export=paint_head -Wl,--export=get_out_ptr -Wl,--export=memory
//     tools/omega_head_wasm.cpp -o web/wasm/omega-head.wasm

#include <stdint.h>
#include <stddef.h>

extern "C" {
void* memcpy(void* dst, const void* src, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (size_t i = 0; i < n; ++i) d[i] = s[i];
    return dst;
}
void* memset(void* dst, int v, size_t n) {
    uint8_t* d = (uint8_t*)dst;
    for (size_t i = 0; i < n; ++i) d[i] = (uint8_t)v;
    return dst;
}
}

using U64 = uint64_t;
using U32 = uint32_t;
using U16 = uint16_t;
using U8  = uint8_t;

namespace std {
using uint16_t = ::uint16_t;
using uint32_t = ::uint32_t;
using uint64_t = ::uint64_t;
using int32_t  = ::int32_t;
using int64_t  = ::int64_t;
}

struct Operand { U64 value; U8 kind, size, base, index, scale; };
enum class Operation : unsigned char;
struct Recipe { Operation op; uint16_t a, b, c, d; };
struct Target { unsigned address, pc; };
struct Constant { unsigned address; U8 value; };

#include "generated/OmegaHeadProgram.inc"

static constexpr unsigned SPRITE_OFF = 0x1000;
static constexpr unsigned CONST_BASE = 0x4e0000;
static constexpr unsigned SCRATCH_SZ = 0x74000;
static constexpr unsigned CONST_SZ   = 0x60000;

static U8 g_scratch[SCRATCH_SZ];
static U8 g_constants[CONST_SZ];
static bool g_const_init = false;
static U32 g_out_header[4]; // [width, depth, height, byteLen]

template<class T>
static inline T load_val(const void* p) {
    T v;
    memcpy(&v, p, sizeof(T));
    return v;
}
template<class T>
static inline void store_val(void* p, T v) {
    memcpy(p, &v, sizeof(T));
}

static inline U64 byte_mask(unsigned bytes) {
    return bytes >= 8 ? ~U64(0) : ((U64(1) << (8 * bytes)) - 1);
}
static inline int64_t signed_val(U64 value, unsigned bytes) {
    const U64 sign = U64(1) << (bytes * 8 - 1);
    return (int64_t)(((value & byte_mask(bytes)) ^ sign) - sign);
}
static inline int clamp_i(int v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

struct Vector {
    U8 raw[16];
    template<class T> T get(unsigned i) const { return load_val<T>(raw + i * sizeof(T)); }
    template<class T> void set(unsigned i, T v) { store_val(raw + i * sizeof(T), v); }
};

struct Arithmetic {
    bool zero = false, sign = false, overflow = false, carry = false;
    void result(U64 value, unsigned size) {
        zero = (value & byte_mask(size)) == 0;
        sign = signed_val(value, size) < 0;
    }
    void addSub(U64 a, U64 b, U64 value, unsigned size, bool subtract) {
        result(value, size);
        a &= byte_mask(size); b &= byte_mask(size);
        carry = subtract ? (a < b) : ((value & byte_mask(size)) < a);
        const U64 bits = subtract ? ((a ^ b) & (a ^ value)) : (~(a ^ b) & (a ^ value));
        overflow = signed_val(bits, size) < 0;
    }
};

using Op = Operation;

class HeadPainter {
    U64 reg[17];
    Vector vectorReg[16];
    Arithmetic flags;
    unsigned pc;
    bool fault;

    U64 address(const Operand& o) const {
        return reg[o.base] + reg[o.index] * o.scale + o.value;
    }
    const U8* readAt(U64 addr, unsigned size) {
        if (addr <= SCRATCH_SZ - size) return g_scratch + addr;
        if (addr >= CONST_BASE && (addr - CONST_BASE) <= CONST_SZ - size) return g_constants + (addr - CONST_BASE);
        fault = true;
        return g_scratch;
    }
    U8* writeAt(U64 addr, unsigned size) {
        if (size <= SCRATCH_SZ && addr <= SCRATCH_SZ - size) return g_scratch + addr;
        fault = true;
        return g_scratch;
    }
    U64 read(const Operand& o) {
        if (o.kind == 0) return o.value;
        if (o.kind == 1) return reg[o.base] & byte_mask(o.size);
        if (o.kind == 2) return vectorReg[o.base].get<U64>(0);
        U64 v = 0;
        memcpy(&v, readAt(address(o), o.size), o.size);
        return v;
    }
    void write(const Operand& o, U64 value) {
        if (o.kind == 1) {
            const U64 old = o.size < 4 ? (reg[o.base] & ~byte_mask(o.size)) : 0;
            reg[o.base] = old | (value & byte_mask(o.size));
        } else {
            memcpy(writeAt(address(o), o.size), &value, o.size);
        }
    }
    Vector readVector(const Operand& o) {
        if (o.kind == 2) return vectorReg[o.base];
        Vector v;
        memset(v.raw, 0, 16);
        if (o.kind == 3) memcpy(v.raw, readAt(address(o), o.size), o.size);
        else v.set<U64>(0, read(o));
        return v;
    }
    void writeVector(const Operand& o, const Vector& v) {
        if (o.kind == 2) vectorReg[o.base] = v;
        else if (o.kind == 3) memcpy(writeAt(address(o), o.size), v.raw, o.size);
        else write(o, v.get<U64>(0));
    }
    void push(U64 v) { reg[4] -= 8; store_val(writeAt(reg[4], 8), v); }
    U64 pop() { U64 v = load_val<U64>(readAt(reg[4], 8)); reg[4] += 8; return v; }

    bool condition(Op op) {
        switch (op) {
        case Op::je: case Op::sete: case Op::cmove: return flags.zero;
        case Op::jne: case Op::setne: case Op::cmovne: return !flags.zero;
        case Op::jg: case Op::setg: case Op::cmovg: return !flags.zero && flags.sign == flags.overflow;
        case Op::jge: case Op::setge: case Op::cmovge: return flags.sign == flags.overflow;
        case Op::jl: case Op::setl: return flags.sign != flags.overflow;
        case Op::jle: case Op::setle: case Op::cmovle: return flags.zero || flags.sign != flags.overflow;
        case Op::jb: case Op::setb: case Op::cmovb: return flags.carry;
        case Op::jbe: case Op::setbe: return flags.carry || flags.zero;
        case Op::ja: case Op::cmova: return !flags.carry && !flags.zero;
        case Op::jae: case Op::setae: return !flags.carry;
        case Op::js: case Op::sets: return flags.sign;
        case Op::jns: case Op::setns: return !flags.sign;
        case Op::jo: return flags.overflow;
        default: fault = true; return false;
        }
    }

    void simd(const Recipe& ins) {
        const auto op = ins.op;
        const auto &a = operands[ins.a], &b = operands[ins.b], &c = operands[ins.c];
        const auto imm = operands[ins.d].value;
        const Vector left = readVector(b), right = readVector(c);
        Vector out = left;
        auto truncated = [](float x) -> int32_t {
            if (!(x >= -2147483648.0f && x < 2147483648.0f)) return (int32_t)0x80000000u;
            return (int32_t)x;
        };
        switch (op) {
        case Op::vmovaps: case Op::vmovd: case Op::vmovdqa: case Op::vmovlps:
        case Op::vmovsd: case Op::vmovss: case Op::vmovups: break;
        case Op::vaddss: out.set(0, left.get<float>(0) + right.get<float>(0)); break;
        case Op::vsubss: out.set(0, left.get<float>(0) - right.get<float>(0)); break;
        case Op::vmulss: out.set(0, left.get<float>(0) * right.get<float>(0)); break;
        case Op::vdivss: out.set(0, left.get<float>(0) / right.get<float>(0)); break;
        case Op::vcvtsi2ss: out.set(0, (float)signed_val(read(c), c.size)); break;
        case Op::vcvttss2si: write(a, (U64)(int64_t)truncated(left.get<float>(0))); return;
        case Op::vpextrb: write(a, left.raw[c.value & 15]); return;
        case Op::vpextrd: write(a, left.get<U32>((unsigned)c.value & 3)); return;
        case Op::vpinsrd: out.set((unsigned)imm & 3, right.get<U32>(0)); break;
        case Op::vmovddup: out.set(1, left.get<U64>(0)); break;
        case Op::vpunpcklqdq: out.set(1, right.get<U64>(0)); break;
        case Op::vshufpd: out.set(0, left.get<U64>(imm & 1)); out.set(1, right.get<U64>((imm >> 1) & 1)); break;
        case Op::vpmuludq:
            for (unsigned i = 0; i < 2; ++i) out.set(i, U64(left.get<U32>(2*i)) * right.get<U32>(2*i));
            break;
        case Op::vpackusdw:
            for (unsigned i = 0; i < 8; ++i) {
                int32_t v = (i < 4 ? left : right).get<int32_t>(i % 4);
                out.set(i, (uint16_t)clamp_i(v, 0, 65535));
            }
            break;
        case Op::vpackuswb:
            for (unsigned i = 0; i < 16; ++i) {
                int16_t v = (i < 8 ? left : right).get<int16_t>(i % 8);
                out.raw[i] = (U8)clamp_i((int)v, 0, 255);
            }
            break;
        case Op::vucomiss: {
            float x = readVector(a).get<float>(0), y = left.get<float>(0);
            flags.zero = !(x < y || x > y); flags.carry = !(x >= y);
            flags.sign = flags.overflow = false; return;
        }
        default:
            for (unsigned i = 0; i < 4; ++i) {
                U32 x = left.get<U32>(i), y = right.get<U32>(i);
                switch (op) {
                case Op::vaddps: out.set(i, left.get<float>(i) + right.get<float>(i)); break;
                case Op::vsubps: out.set(i, left.get<float>(i) - right.get<float>(i)); break;
                case Op::vmulps: out.set(i, left.get<float>(i) * right.get<float>(i)); break;
                case Op::vcvtdq2ps: out.set(i, (float)left.get<int32_t>(i)); break;
                case Op::vcvttps2dq: out.set(i, truncated(left.get<float>(i))); break;
                case Op::vpaddd: out.set(i, x + y); break;
                case Op::vpsubd: out.set(i, x - y); break;
                case Op::vpmulld: out.set(i, x * y); break;
                case Op::vpslld: out.set(i, c.value < 32 ? x << c.value : 0); break;
                case Op::vpsrld: out.set(i, c.value < 32 ? x >> c.value : 0); break;
                case Op::vpsrlvd: out.set(i, y < 32 ? x >> y : 0); break;
                case Op::vpxor: case Op::vxorps: out.set(i, x ^ y); break;
                case Op::vblendps: case Op::vpblendd: out.set(i, (imm & (1U << i)) ? y : x); break;
                case Op::vbroadcastss: case Op::vpbroadcastd: out.set(i, left.get<U32>(0)); break;
                case Op::vmovshdup: out.set(i, left.get<U32>(i | 1)); break;
                case Op::vpmovzxbd: out.set(i, U32(left.raw[i])); break;
                case Op::vpshufd: out.set(i, left.get<U32>((c.value >> (2*i)) & 3)); break;
                case Op::vshufps: out.set(i, (i < 2 ? left : right).get<U32>((imm >> (2*i)) & 3)); break;
                default: fault = true; return;
                }
            }
        }
        writeVector(a, out);
    }

    void step(const Recipe& ins) {
        const auto op = ins.op;
        const auto &a = operands[ins.a], &b = operands[ins.b], &c = operands[ins.c];
        U64 x, y, n;
        switch (op) {
        case Op::mov: case Op::movabs: case Op::movzx: write(a, read(b)); return;
        case Op::movsxd: write(a, (U64)signed_val(read(b), b.size)); return;
        case Op::lea: write(a, address(b)); return;
        case Op::push: push(read(a)); return;
        case Op::pop: write(a, pop()); return;
        case Op::call: push(pc); pc = (unsigned)a.value; return;
        case Op::ret: pc = (unsigned)pop(); return;
        case Op::jmp: pc = (unsigned)a.value; return;
        case Op::jumpTable: {
            const U64 target = read(a);
            size_t lo = 0, hi = sizeof(targets) / sizeof(targets[0]);
            while (lo < hi) {
                size_t mid = (lo + hi) >> 1;
                if (targets[mid].address < target) lo = mid + 1;
                else hi = mid;
            }
            if (lo >= sizeof(targets) / sizeof(targets[0]) || targets[lo].address != target) { fault = true; return; }
            pc = targets[lo].pc; return;
        }
        case Op::ja: case Op::jae: case Op::jb: case Op::jbe: case Op::je: case Op::jg: case Op::jge:
        case Op::jl: case Op::jle: case Op::jne: case Op::jns: case Op::jo: case Op::js:
            if (condition(op)) pc = (unsigned)a.value;
            return;
        case Op::cmova: case Op::cmovb: case Op::cmove: case Op::cmovg: case Op::cmovge:
        case Op::cmovle: case Op::cmovne:
            if (condition(op)) write(a, read(b));
            return;
        case Op::setae: case Op::setb: case Op::setbe: case Op::sete: case Op::setg: case Op::setge:
        case Op::setl: case Op::setle: case Op::setne: case Op::setns: case Op::sets:
            write(a, condition(op)); return;
        case Op::xor_: case Op::or_: case Op::and_: case Op::test:
            x = read(a); y = read(b);
            n = op == Op::xor_ ? x ^ y : op == Op::or_ ? x | y : x & y;
            flags.carry = flags.overflow = false; flags.result(n, a.size);
            if (op != Op::test) write(a, n);
            return;
        case Op::neg: x = read(a); flags.addSub(0, x, 0 - x, a.size, true); write(a, 0 - x); return;
        case Op::not_: write(a, ~read(a)); return;
        case Op::bt: flags.carry = (read(a) >> (read(b) % (8 * a.size))) & 1; return;
        case Op::inc: case Op::dec: {
            bool carry = flags.carry;
            x = read(a); n = op == Op::inc ? x + 1 : x - 1;
            flags.addSub(x, 1, n, a.size, op == Op::dec); flags.carry = carry;
            write(a, n); return;
        }
        case Op::add: case Op::sub: case Op::cmp: case Op::adc: case Op::sbb: {
            x = read(a); y = read(b);
            bool borrow = (op == Op::adc || op == Op::sbb) && flags.carry;
            bool subtract = op == Op::sub || op == Op::cmp || op == Op::sbb;
            n = subtract ? x - y - borrow : x + y + borrow;
            flags.addSub(x, y, n, a.size, subtract);
            if (borrow && (subtract ? x == (y & byte_mask(a.size)) : (n & byte_mask(a.size)) == x)) flags.carry = true;
            if (op != Op::cmp) write(a, n);
            return;
        }
        case Op::imul: write(a, ins.c ? read(b) * read(c) : read(a) * read(b)); return;
        case Op::rol: case Op::ror: case Op::sar: case Op::shl: case Op::shr: {
            x = read(a); unsigned bits = a.size * 8, shift = (unsigned)read(b) & (bits == 64 ? 63 : 31);
            if (shift == 0) return;
            if (op == Op::rol || op == Op::ror) {
                shift %= bits;
                if (!shift) return;
                n = op == Op::rol ? (x << shift) | (x >> (bits - shift)) : (x >> shift) | (x << (bits - shift));
                flags.carry = (n >> (op == Op::rol ? 0 : bits - 1)) & 1;
            } else {
                n = op == Op::sar ? (U64)(signed_val(x, a.size) >> shift) : op == Op::shl ? x << shift : x >> shift;
                flags.carry = shift <= bits && ((x >> (op == Op::shl ? bits - shift : shift - 1)) & 1);
                flags.result(n, a.size);
            }
            write(a, n); return;
        }
        case Op::cdqe: reg[0] = (U64)signed_val(reg[0], 4); return;
        case Op::cdq: reg[2] = signed_val(reg[0], 4) < 0 ? 0xffffffffu : 0; return;
        case Op::div: case Op::idiv:
            if (op == Op::idiv) {
                int64_t dividend = (int64_t)((reg[2] << 32) | (U32)reg[0]);
                int64_t divisor = signed_val(read(a), a.size);
                if (!divisor) { fault = true; return; }
                reg[0] = (U32)(dividend / divisor); reg[2] = (U32)(dividend % divisor);
            } else {
                x = (reg[2] << 32) | (U32)reg[0]; y = read(a);
                if (!y) { fault = true; return; }
                reg[0] = (U32)(x / y); reg[2] = (U32)(x % y);
            }
            return;
        case Op::clearBytes:
            memset(writeAt(reg[1], (unsigned)reg[8]), (int)(reg[2] & 255), (unsigned)reg[8]);
            reg[0] = reg[1]; return;
        case Op::nop: case Op::finishMesh: return;
        case Op::invalidGrid: case Op::int3: fault = true; return;
        default: simd(ins); return;
        }
    }

public:
    int run(unsigned race, U32 body, U32 detail, U8 variant) {
        static constexpr unsigned family[] = {0, 0, 1, 2, 3, 4, 5, 6};
        if (race >= 16) return -1;
        if (!g_const_init) {
            memset(g_constants, 0, CONST_SZ);
            for (size_t i = 0; i < sizeof(constants) / sizeof(constants[0]); ++i) {
                g_constants[constants[i].address - CONST_BASE] = constants[i].value;
            }
            g_const_init = true;
        }
        memset(g_scratch, 0, SCRATCH_SZ);
        memset(reg, 0, sizeof(reg));
        memset(vectorReg, 0, sizeof(vectorReg));
        flags = Arithmetic{};
        fault = false;

        reg[1] = 0x100;
        reg[2] = SPRITE_OFF;
        reg[4] = 0x73010;
        store_val(g_scratch + 0x108, race);
        store_val(g_scratch + 0x110, body);
        store_val(g_scratch + 0x114, detail);
        g_scratch[0x118] = variant;
        push(0xffffffffu);
        pc = headEntry[family[race / 2]];
        const size_t progLen = sizeof(program) / sizeof(program[0]);
        while (!fault && pc < progLen) step(recipes[program[pc++]]);
        if (fault || pc != 0xffffffffu) return -2;

        const U8* grid = g_scratch + SPRITE_OFF;
        U32 w = load_val<U32>(grid + 4);
        U32 d = load_val<U32>(grid + 8);
        U32 h = load_val<U32>(grid + 12);
        if (w > 32 || d > 32 || h > 32) return -3;
        g_out_header[0] = w;
        g_out_header[1] = d;
        g_out_header[2] = h;
        g_out_header[3] = w * d * h * 3;
        return 0;
    }
};

static HeadPainter g_painter;

extern "C" {
int paint_head(uint32_t race, uint32_t body, uint32_t detail, uint32_t variant) {
    return g_painter.run(race, body, detail, (uint8_t)variant);
}
const uint32_t* get_header_ptr() { return g_out_header; }
const uint8_t* get_rgb_ptr() { return g_scratch + SPRITE_OFF + 16; }
}
