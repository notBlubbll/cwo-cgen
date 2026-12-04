// Freestanding WebAssembly build of ALL 74 procedural creature generators
// (39 species: #0..#35, #130..#131, #202) extracted directly from
// Cube World Omega 0.2.5 cubeworld-avx2.dll (file SHA256
// 574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17; "c5c08b24..." is
// only the legacy release folder name, not a file hash).
//
// Build (reproducible toolchain, NOT byte-reproducible across clang versions):
//   python tools/build_omega_wasm.py            -> web/wasm/omega-025.wasm
//   (clang++ --target=wasm32 -nostdlib -Os -Wl,--no-entry -Wl,--strip-all + --export=...)
//
// Exports (the shipped artifact exports the first four; the fault getters are
// debug helpers kept for parity tooling):
//   int  paint_part(uint32_t race, uint32_t part, uint32_t body, uint32_t detail, uint32_t variant)
//   int  has_part(uint32_t race, uint32_t part)
//   const uint32_t* get_header_ptr()  // [width, depth, height, rgbByteLen]
//   const uint8_t*  get_rgb_ptr()     // packed half-range RGB triples (X-major)
//   uint32_t get_fault_lo() / get_fault_hi()  // last interpreter fault address (lo/hi)
//   uint32_t get_fault_pc()                   // last interpreter fault program counter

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

struct Operand { U64 value; U8 kind, size, base, index, scale; };
enum class Operation : unsigned char;
struct Recipe { Operation op; uint16_t a, b, c, d; };
struct Target { unsigned address, pc; };
struct Constant { unsigned address; U8 value; };

#include "generated/Omega025Program.inc"

static constexpr unsigned SPRITE_OFF = 0x1000;
static constexpr unsigned CONST_BASE = 0x4f0000;
static constexpr unsigned CONST_SZ   = 0x0b0000; // covers 0x4f0000..0x5a0000
static constexpr unsigned SCRATCH_SZ = 0x80000;  // 512 KB scratch + stack
static constexpr unsigned BSS_BASE   = 0x73a000;
static constexpr unsigned BSS_SZ     = 0x002000;

static U8 g_scratch[SCRATCH_SZ];
static U8 g_constants[CONST_SZ];
static U8 g_bss[BSS_SZ];
static bool g_const_init = false;
static U32 g_out_header[4];
static U64 g_fault_addr = 0;
static U32 g_fault_pc = 0;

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
static inline float fast_sinf(float x) {
    // APPROXIMATION of ucrtbase!sinf (the only import the lifted painters call; 1 direct +
    // 2 register-indirect sites in FUN_180464c10). Range reduction to [-pi, pi] + a degree-15
    // minimax polynomial.  Measured 2026-12-03 against the real ucrtbase!sinf on 200k random
    // float inputs in [-64, 64]: bitwise-different on 80.7% of inputs, worst ABS error 0.074
    // (near x = -15.708 ~ -5*pi, where the (double) range reduction loses precision).  The
    // old "max err < 1e-6" comment was WRONG for |x| > pi.  It is nevertheless output-exact
    // on every lifted painter: a build using the exact sinf produced byte-identical RGB on
    // all 6760 oracle jobs, because the only sinf/cosf-fed truncations (vcvttss2si at
    // 0x465495 / 0x4654b5, reached only by Bush #27 / Snow Bush #28 bodies) kept a minimum
    // distance of 0.0173 from the nearest integer across that whole sweep.
    constexpr double TWO_PI = 6.28318530717958647692;
    constexpr double PI     = 3.14159265358979323846;
    double d = (double)x;
    long long k = (long long)(d / TWO_PI);
    d -= (double)k * TWO_PI;
    if (d > PI) d -= TWO_PI;
    if (d < -PI) d += TWO_PI;
    double x2 = d * d;
    return (float)(d * (1.0 + x2 * (-1.0/6.0 + x2 * (1.0/120.0 + x2 * (-1.0/5040.0 + x2 * (1.0/362880.0 - x2 / 39916800.0))))));
}

static inline float fast_cosf(float x) {
    return fast_sinf(x + 1.5707963267948966f);
}

static U32 g_rand_state = 1;
static inline U32 msvc_rand() {
    g_rand_state = g_rand_state * 214013u + 2531011u;
    return (g_rand_state >> 16) & 0x7fffu;
}

struct Vector {
    U8 raw[32]; // full 256-bit YMM register
    template<class T> T get(unsigned i) const { return load_val<T>(raw + i * sizeof(T)); }
    template<class T> void set(unsigned i, T v) { store_val(raw + i * sizeof(T), v); }
};

struct Arithmetic {
    bool zero = false, sign = false, overflow = false, carry = false, parity = false;
    void result(U64 value, unsigned size) {
        zero = (value & byte_mask(size)) == 0;
        sign = signed_val(value, size) < 0;
        U8 lo = (U8)(value & 0xff);
        lo ^= lo >> 4; lo ^= lo >> 2; lo ^= lo >> 1;
        parity = (lo & 1) == 0;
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

class Painter025 {
    U64 reg[17];
    Vector vectorReg[16];
    Arithmetic flags;
    unsigned pc;
    int fault;

    U64 address(const Operand& o) const {
        return reg[o.base] + reg[o.index] * o.scale + o.value;
    }
    const U8* readAt(U64 addr, unsigned size) {
        if (size <= SCRATCH_SZ && addr <= SCRATCH_SZ - size) return g_scratch + addr;
        if (addr >= CONST_BASE && size <= CONST_SZ && (addr - CONST_BASE) <= CONST_SZ - size)
            return g_constants + (addr - CONST_BASE);
        if (addr >= BSS_BASE && size <= BSS_SZ && (addr - BSS_BASE) <= BSS_SZ - size)
            return g_bss + (addr - BSS_BASE);
        fault = 10;
        g_fault_addr = addr;
        g_fault_pc = pc;
        return g_scratch;
    }
    U8* writeAt(U64 addr, unsigned size) {
        if (size <= SCRATCH_SZ && addr <= SCRATCH_SZ - size) return g_scratch + addr;
        if (addr >= 0x59b000 && size <= CONST_SZ && (addr - CONST_BASE) <= CONST_SZ - size)
            return g_constants + (addr - CONST_BASE);
        if (addr >= BSS_BASE && size <= BSS_SZ && (addr - BSS_BASE) <= BSS_SZ - size)
            return g_bss + (addr - BSS_BASE);
        fault = 11;
        g_fault_addr = addr;
        g_fault_pc = pc;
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
        memset(v.raw, 0, 32);
        if (o.kind == 3) memcpy(v.raw, readAt(address(o), o.size), o.size);
        else v.set<U64>(0, read(o));
        return v;
    }
    void writeVector(const Operand& o, const Vector& v) {
        if (o.kind == 2) {
            vectorReg[o.base] = v;
            if (o.size <= 16) memset(vectorReg[o.base].raw + 16, 0, 16);
        } else if (o.kind == 3) {
            memcpy(writeAt(address(o), o.size), v.raw, o.size);
        } else {
            write(o, v.get<U64>(0));
        }
    }
    void push(U64 v) { reg[4] -= 8; store_val(writeAt(reg[4], 8), v); }
    U64 pop() { U64 v = load_val<U64>(readAt(reg[4], 8)); reg[4] += 8; return v; }

    bool condition(Op op) {
        switch (op) {
        case Op::je: case Op::sete: case Op::cmove: return flags.zero;
        case Op::jne: case Op::setne: case Op::cmovne: return !flags.zero;
        case Op::jg: case Op::setg: case Op::cmovg: return !flags.zero && flags.sign == flags.overflow;
        case Op::jge: case Op::setge: case Op::cmovge: return flags.sign == flags.overflow;
        case Op::jl: case Op::setl: case Op::cmovl: return flags.sign != flags.overflow;
        case Op::jle: case Op::setle: case Op::cmovle: return flags.zero || flags.sign != flags.overflow;
        case Op::jb: case Op::setb: case Op::cmovb: return flags.carry;
        case Op::jbe: case Op::setbe: case Op::cmovbe: return flags.carry || flags.zero;
        case Op::ja: case Op::seta: case Op::cmova: return !flags.carry && !flags.zero;
        case Op::jae: case Op::setae: case Op::cmovae: return !flags.carry;
        case Op::js: case Op::sets: return flags.sign;
        case Op::jns: case Op::setns: return !flags.sign;
        case Op::jo: return flags.overflow;
        case Op::jp: return flags.parity;
        case Op::jnp: return !flags.parity;
        default: fault = 12; return false;
        }
    }

    void simd(const Recipe& ins) {
        const auto op = ins.op;
        const auto &a = operands[ins.a], &b = operands[ins.b], &c = operands[ins.c];
        const auto imm = operands[ins.d].value;
        const Vector left = readVector(b), right = readVector(c);
        Vector out = left;

        auto trunc32 = [](float x) -> int32_t {
            if (!(x >= -2147483648.0f && x < 2147483648.0f)) return (int32_t)0x80000000u;
            return (int32_t)x;
        };
        auto trunc32d = [](double x) -> int32_t {
            if (!(x >= -2147483648.0 && x < 2147483648.0)) return (int32_t)0x80000000u;
            return (int32_t)x;
        };

        const unsigned lanes32 = (a.size == 32) ? 8 : 4;
        const unsigned lanes64 = (a.size == 32) ? 4 : 2;

        switch (op) {
        case Op::vzeroupper:
            for (int r = 0; r < 16; ++r) memset(vectorReg[r].raw + 16, 0, 16);
            return;
        case Op::vmovaps: case Op::vmovapd: case Op::vmovd: case Op::vmovq:
        case Op::vmovdqa: case Op::vmovlps: case Op::vmovsd: case Op::vmovss:
        case Op::vmovups: case Op::vmovupd:
            if (op == Op::vmovlps && ins.c != 0) {
                // 3-operand form: vmovlps xmm_dst, xmm_src1, m64 -> low64 = m64, high64 = src1[1]
                out.set(0, right.get<U64>(0));
                out.set(1, left.get<U64>(1));
            } else if ((op == Op::vmovss || op == Op::vmovsd) && ins.c != 0) {
                if (op == Op::vmovss) out.set(0, right.get<U32>(0));
                else out.set(0, right.get<U64>(0));
                // Intel: the MEMORY form (VMOVSS xmm,m32 / VMOVSD xmm,m64) ZEROES the upper
                // bits; only the register form (xmm,xmm,xmm) merges them from src1.
                // Audit 2026-12-03: all 1,154 vmovss + 149 vmovsd memory-load sites in the
                // lifted program only ever consume lane 0 (an Intel-exact build was output-
                // identical on 1,956 oracle jobs), but keep the semantics exact so a future
                // packed consumer cannot silently read stale lanes.
                if (c.kind != 2) memset(out.raw + (op == Op::vmovss ? 4 : 8), 0, op == Op::vmovss ? 28 : 24);
            } else if (op == Op::vmovd && ins.c != 0) {
                // VMOVD xmm, r/m32 zeroes bits 127:32 (73 GPR-source + 2 memory sites).
                // Output-neutral on every lifted site (audit 2026-12-03) but Intel-exact.
                out.set(0, right.get<U32>(0));
                memset(out.raw + 4, 0, 28);
            }
            break;
        case Op::vaddss: out.set(0, left.get<float>(0) + right.get<float>(0)); break;
        case Op::vsubss: out.set(0, left.get<float>(0) - right.get<float>(0)); break;
        case Op::vmulss: out.set(0, left.get<float>(0) * right.get<float>(0)); break;
        case Op::vdivss: out.set(0, left.get<float>(0) / right.get<float>(0)); break;
        case Op::vsqrtss: out.set(0, __builtin_sqrtf(right.get<float>(0))); break;
        case Op::vminss: {
            float x = left.get<float>(0), y = right.get<float>(0);
            out.set(0, x < y ? x : y); break;
        }
        case Op::vmaxss: {
            float x = left.get<float>(0), y = right.get<float>(0);
            out.set(0, x > y ? x : y); break;
        }
        case Op::vcmpltss: {
            float x = left.get<float>(0), y = right.get<float>(0);
            out.set(0, (x < y) ? 0xffffffffu : 0u); break;
        }
        case Op::vaddsd: out.set(0, left.get<double>(0) + right.get<double>(0)); break;
        case Op::vsubsd: out.set(0, left.get<double>(0) - right.get<double>(0)); break;
        case Op::vmulsd: out.set(0, left.get<double>(0) * right.get<double>(0)); break;
        case Op::vcvtsi2ss: out.set(0, (float)signed_val(read(c), c.size)); break;
        case Op::vcvtsi2sd: out.set(0, (double)signed_val(read(c), c.size)); break;
        case Op::vcvtss2sd: out.set(0, (double)right.get<float>(0)); break;
        case Op::vcvtsd2ss: out.set(0, (float)right.get<double>(0)); break;
        case Op::vcvttss2si: write(a, (U64)(int64_t)trunc32(left.get<float>(0))); return;
        case Op::vcvtdq2pd:
            memset(out.raw, 0, 32);
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, (double)left.get<int32_t>(i));
            break;
        case Op::vcvttpd2dq:
            memset(out.raw, 0, 32);
            for (unsigned i = 0; i < (b.size == 32 ? 4u : 2u); ++i) out.set(i, trunc32d(left.get<double>(i)));
            break;
        case Op::vmovmskpd: {
            U32 m = 0;
            for (unsigned i = 0; i < (b.size == 32 ? 4u : 2u); ++i)
                if ((left.get<U64>(i) >> 63) & 1) m |= (1u << i);
            write(a, m); return;
        }
        case Op::vaddpd:
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, left.get<double>(i) + right.get<double>(i));
            break;
        case Op::vsubpd:
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, left.get<double>(i) - right.get<double>(i));
            break;
        case Op::vmulpd:
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, left.get<double>(i) * right.get<double>(i));
            break;
        case Op::vandpd:
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, left.get<U64>(i) & right.get<U64>(i));
            break;
        case Op::vxorpd:
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, left.get<U64>(i) ^ right.get<U64>(i));
            break;
        case Op::vcmpltpd:
            for (unsigned i = 0; i < lanes64; ++i)
                out.set(i, (left.get<double>(i) < right.get<double>(i)) ? ~U64(0) : U64(0));
            break;
        case Op::vpextrb: write(a, left.raw[c.value & 15]); return;
        case Op::vpextrd: write(a, left.get<U32>((unsigned)c.value & 3)); return;
        case Op::vpinsrd: out.set((unsigned)imm & 3, right.get<U32>(0)); break;
        case Op::vinsertps: {
            unsigned countS = (c.kind == 2) ? ((unsigned)(imm >> 6) & 3) : 0;
            unsigned countD = (unsigned)(imm >> 4) & 3;
            out.set(countD, right.get<U32>(countS));
            for (unsigned i = 0; i < 4; ++i) if (imm & (1u << i)) out.set(i, 0u);
            break;
        }
        case Op::vblendvps: {
            const Vector maskV = readVector(operands[ins.d]);
            for (unsigned i = 0; i < lanes32; ++i)
                out.set(i, (maskV.get<U32>(i) >> 31) ? right.get<U32>(i) : left.get<U32>(i));
            break;
        }
        case Op::vmovddup:
            for (unsigned i = 0; i < lanes64; i += 2) { out.set(i, left.get<U64>(i)); out.set(i + 1, left.get<U64>(i)); }
            break;
        case Op::vpunpcklqdq: out.set(1, right.get<U64>(0)); break;
        case Op::vshufpd:
            out.set(0, left.get<U64>(imm & 1));
            out.set(1, right.get<U64>((imm >> 1) & 1));
            if (a.size == 32) {
                out.set(2, left.get<U64>(2 + ((imm >> 2) & 1)));
                out.set(3, right.get<U64>(2 + ((imm >> 3) & 1)));
            }
            break;
        case Op::vpmuludq:
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, U64(left.get<U32>(2*i)) * right.get<U32>(2*i));
            break;
        case Op::vpmovsxdq:
            for (unsigned i = 0; i < lanes64; ++i) out.set(i, (U64)(int64_t)left.get<int32_t>(i));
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
            bool unord = (x != x) || (y != y);
            flags.zero = unord || (x == y);
            flags.carry = unord || (x < y);
            flags.parity = unord;
            flags.sign = flags.overflow = false;
            return;
        }
        case Op::vucomisd: {
            double x = readVector(a).get<double>(0), y = left.get<double>(0);
            bool unord = (x != x) || (y != y);
            flags.zero = unord || (x == y);
            flags.carry = unord || (x < y);
            flags.parity = unord;
            flags.sign = flags.overflow = false;
            return;
        }
        default:
            for (unsigned i = 0; i < lanes32; ++i) {
                U32 x = left.get<U32>(i), y = right.get<U32>(i);
                switch (op) {
                case Op::vaddps: out.set(i, left.get<float>(i) + right.get<float>(i)); break;
                case Op::vsubps: out.set(i, left.get<float>(i) - right.get<float>(i)); break;
                case Op::vmulps: out.set(i, left.get<float>(i) * right.get<float>(i)); break;
                case Op::vandps: case Op::vpand: out.set(i, x & y); break;
                case Op::vpor: out.set(i, x | y); break;
                case Op::vpcmpeqd: out.set(i, x == y ? 0xffffffffu : 0u); break;
                case Op::vcvtdq2ps: out.set(i, (float)left.get<int32_t>(i)); break;
                case Op::vcvttps2dq: out.set(i, trunc32(left.get<float>(i))); break;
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
                case Op::vpshufd: out.set(i, left.get<U32>((i & ~3u) | ((c.value >> (2*(i&3))) & 3))); break;
                case Op::vshufps: out.set(i, ((i&3) < 2 ? left : right).get<U32>((i & ~3u) | ((imm >> (2*(i&3))) & 3))); break;
                default: fault = 13; return;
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
        case Op::call:
            if (a.kind == 1) {
                U64 tgt = read(a);
                if (tgt == 0xFFFFFF01ULL) { vectorReg[0].set(0, fast_cosf(vectorReg[0].get<float>(0))); return; }
                if (tgt == 0xFFFFFF02ULL) { vectorReg[0].set(0, fast_sinf(vectorReg[0].get<float>(0))); return; }
                if (tgt == 0xFFFFFF03ULL) { reg[0] = msvc_rand(); return; }
                fault = 18; g_fault_addr = tgt; g_fault_pc = pc; return;
            }
            push(pc); pc = (unsigned)a.value; return;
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
            if (lo >= sizeof(targets) / sizeof(targets[0]) || targets[lo].address != target) { fault = 14; return; }
            pc = targets[lo].pc; return;
        }
        case Op::ja: case Op::jae: case Op::jb: case Op::jbe: case Op::je: case Op::jg: case Op::jge:
        case Op::jl: case Op::jle: case Op::jne: case Op::jnp: case Op::jns: case Op::jo: case Op::jp: case Op::js:
            if (condition(op)) pc = (unsigned)a.value;
            return;
        case Op::cmova: case Op::cmovae: case Op::cmovb: case Op::cmovbe: case Op::cmove:
        case Op::cmovg: case Op::cmovge: case Op::cmovl: case Op::cmovle: case Op::cmovne:
            if (condition(op)) write(a, read(b));
            return;
        case Op::seta: case Op::setae: case Op::setb: case Op::setbe: case Op::sete: case Op::setg: case Op::setge:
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
        case Op::bt: case Op::btr: case Op::bts: {
            x = read(a);
            unsigned bit = (unsigned)(read(b) % (8 * a.size));
            flags.carry = ((x >> bit) & 1) != 0;
            if (op == Op::btr) write(a, x & ~(U64(1) << bit));
            else if (op == Op::bts) write(a, x | (U64(1) << bit));
            return;
        }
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
                if (!divisor) { fault = 15; return; }
                reg[0] = (U32)(dividend / divisor); reg[2] = (U32)(dividend % divisor);
            } else {
                x = (reg[2] << 32) | (U32)reg[0]; y = read(a);
                if (!y) { fault = 16; return; }
                reg[0] = (U32)(x / y); reg[2] = (U32)(x % y);
            }
            return;
        case Op::clearBytes:
            memset(writeAt(reg[1], (unsigned)reg[8]), (int)(reg[2] & 255), (unsigned)reg[8]);
            reg[0] = reg[1]; return;
        case Op::copyBytes:
            memcpy(writeAt(reg[1], (unsigned)reg[8]), readAt(reg[2], (unsigned)reg[8]), (unsigned)reg[8]);
            reg[0] = reg[1]; return;
        case Op::callSinf:
            vectorReg[0].set(0, fast_sinf(vectorReg[0].get<float>(0)));
            return;
        case Op::initHeader: {
            // Single-threaded static local init: mark guard as -1 (initializing) on first visit
            U32 cur = load_val<U32>(readAt(reg[1], 4));
            if (cur == 0) store_val(writeAt(reg[1], 4), 0xffffffffu);
            return;
        }
        case Op::initFooter:
            store_val(writeAt(reg[1], 4), 0x80000000u);
            return;
        case Op::finishMeshReturn:
            pc = (unsigned)pop();
            return;
        case Op::nop: case Op::finishMesh: return;
        case Op::invalidGrid: case Op::int3: fault = 17; return;
        default: simd(ins); return;
        }
    }

public:
    static const DispatchEntry* findEntry(U32 race, U32 part) {
        const size_t n = sizeof(dispatchTable) / sizeof(dispatchTable[0]);
        for (size_t i = 0; i < n; ++i) {
            if (dispatchTable[i].race == race && dispatchTable[i].part == part) return &dispatchTable[i];
        }
        return nullptr;
    }

    int run(U32 race, U32 part, U32 body, U32 detail, U8 variant) {
        const DispatchEntry* entry = findEntry(race, part);
        if (!entry) return -1;
        if (!g_const_init) {
            memset(g_constants, 0, CONST_SZ);
            memset(g_bss, 0, BSS_SZ);
            for (size_t i = 0; i < sizeof(constants) / sizeof(constants[0]); ++i) {
                unsigned off = constants[i].address - CONST_BASE;
                if (off < CONST_SZ) g_constants[off] = constants[i].value;
            }
            // Sentinel pointers for indirect IAT calls (cosf, sinf, rand)
            store_val(g_constants + (0x54ca18 - CONST_BASE), 0xFFFFFF01ULL);
            store_val(g_constants + (0x54ca88 - CONST_BASE), 0xFFFFFF02ULL);
            store_val(g_constants + (0x54cb50 - CONST_BASE), 0xFFFFFF03ULL);
            g_const_init = true;
        }
        memset(g_scratch, 0, SCRATCH_SZ);
        // Minimal Win64 TLS stub: gs:[0x58] -> 0x80 -> TLS[0] = 0x90 -> _Init_thread_epoch at +0x3c = INT_MIN
        store_val(g_scratch + 0x58, U64(0x80));
        store_val(g_scratch + 0x80, U64(0x90));
        store_val(g_scratch + 0xcc, U32(0x80000000u));
        memset(reg, 0, sizeof(reg));
        memset(vectorReg, 0, sizeof(vectorReg));
        flags = Arithmetic{};
        fault = 0;
        // Six painters (slimes #17..20 body, crab #23 all parts, bat #24 head) call the CRT's
        // global rand() for their colour instead of the seeded hash.  rand() is NOT a function of
        // the creature seeds: it is one process-wide MSVC LCG sequence (state*214013+2531011,
        // result (state>>16)&0x7fff) whose position depends on every earlier rand() call in the
        // game process, so the same seeds can legitimately yield different shades in-game.
        // To be exactly reproducible we pin that sequence to the CRT's own default start state,
        // i.e. srand(1) -> state 1, at the start of every paint.  Measured 2026-12-03 against the
        // real DLL driven through the same closure factory with ucrtbase!srand(1) before each
        // call: 1304/1304 (species, slot, seed) raw RGB grids byte-identical, including these six
        // species.  (The previous build derived the state from the seeds, which produced a
        // made-up shade that matched no real rand() draw.)
        g_rand_state = 1u;

        reg[1] = 0x100;       // rcx = closure*
        reg[2] = SPRITE_OFF;  // rdx = sprite*
        reg[4] = 0x7e010;     // rsp = stack top
        memcpy(g_scratch + 0x108, entry->tmpl, 36);
        if (entry->bOff >= 0) store_val(g_scratch + 0x108 + entry->bOff, body);
        if (entry->dOff >= 0) store_val(g_scratch + 0x108 + entry->dOff, detail);
        if (entry->vOff >= 0) g_scratch[0x108 + entry->vOff] = variant;

        // Troll (#25) and Dark Troll (#202): make_closure (0x145690) precomputes skin RGB from body_seed
        if ((race == 25 || race == 202) && part != 1) {
            auto h = [](U32 x) -> U32 {
                x = ((x >> 16) ^ x ^ 0x3du) * 9u;
                x = ((x >> 4) ^ x) * 0x27d4eb2du;
                return (x >> 15) ^ x;
            };
            bool dark = (race == 202);
            float tr = (float)(130u + (h(body) % 40u))     * (dark ? 0.36000001430511475f : 1.0f);
            float tg = (float)(100u + (h(body + 1u) % 40u)) * (dark ? 0.41999998688697815f : 1.0f);
            float tb = (float)(h(body + 2u) % 50u)          * (dark ? 0.5400000214576721f  : 1.0f);
            unsigned off = (part == 0 || part == 6 || part == 8 || part == 9) ? 0x1c : 0x08;
            store_val(g_scratch + 0x100 + off + 0, tr);
            store_val(g_scratch + 0x100 + off + 4, tg);
            store_val(g_scratch + 0x100 + off + 8, tb);
        }

        push(0xffffffffu);
        pc = entry->pc;
        const size_t progLen = sizeof(program) / sizeof(program[0]);
        while (!fault && pc < progLen) step(recipes[program[pc++]]);
        if (fault) return -100 - fault;
        if (pc != 0xffffffffu) return -2;

        const U8* grid = g_scratch + SPRITE_OFF;
        U32 w = load_val<U32>(grid + 4);
        U32 d = load_val<U32>(grid + 8);
        U32 h = load_val<U32>(grid + 12);
        if (w == 0 || d == 0 || h == 0 || (U64)w * d * h > 0x20000) return -3;
        g_out_header[0] = w;
        g_out_header[1] = d;
        g_out_header[2] = h;
        g_out_header[3] = w * d * h * 3;
        return 0;
    }
};

static Painter025 g_painter;

extern "C" {
int has_part(uint32_t race, uint32_t part) {
    return Painter025::findEntry(race, part) != nullptr ? 1 : 0;
}
int paint_part(uint32_t race, uint32_t part, uint32_t body, uint32_t detail, uint32_t variant) {
    return g_painter.run(race, part, body, detail, (uint8_t)variant);
}
const uint32_t* get_header_ptr() { return g_out_header; }
const uint8_t* get_rgb_ptr() { return g_scratch + SPRITE_OFF + 16; }
uint32_t get_fault_lo() { return (uint32_t)g_fault_addr; }
uint32_t get_fault_hi() { return (uint32_t)(g_fault_addr >> 32); }
uint32_t get_fault_pc() { return g_fault_pc; }
}
