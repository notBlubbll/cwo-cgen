# Cube World Creature Generation PRNG System

## Summary

Reverse-engineered the hash/PRNG system used in Cube World's creature generation from the creaturegen region (0x13A5A0..0x144D93) of `cubeworld-avx2.dll`.

**Output files:**
- `creaturegen/prng.h` - Header with all hash functions and constants
- `creaturegen/prng.cpp` - Implementation with test vectors

---

## Core Hash Function (MurmurHash3-style finalizer)

The game uses a MurmurHash3-inspired finalizer for deterministic procedural generation:

```cpp
// appearance.log:123-126 (FUN_18044ed00)
inline constexpr uint32_t appearance_hash(uint32_t x) noexcept {
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}
```

**Key constants:**
- `0x3d` (61): XOR constant in first mix step
- `9`: Multiply constant in first mix
- `0x27d4eb2d`: MurmurHash3 finalizer constant

---

## Salted Hash Pattern

Most creature generation uses a salted variant that adds an offset before hashing:

```cpp
// creaturegen-invokes.txt:2-5 (lambda[00] at 18013f350)
inline constexpr uint32_t appearance_hash_salted(uint32_t seed, uint32_t salt) noexcept {
    uint32_t x = seed + salt;
    x = ((x >> 16) ^ x ^ 0x3d) * 9;
    x = ((x >> 4) ^ x) * 0x27d4eb2d;
    x = (x >> 15) ^ x;
    return x;
}
```

**Usage pattern:**
```cpp
// From lambda[05], lambda[09], lambda[10] etc.
uint32_t h = appearance_hash_salted(combined_seed, part_salt);
uint32_t result = h % modulo;  // e.g., % 50 for rotation
```

---

## Position Hash (Terrain/Zone)

Different hash for world position-based generation:

```cpp
// batch54.c:568-569 (FUN_1800fc2a0)
inline constexpr uint32_t position_hash(uint32_t x, uint32_t y) noexcept {
    uint32_t h = (y >> 6) * 0x27d4eb2f + (x >> 6) * 0x165667b1;
    h = ((h >> 13) ^ h) * 0x4bf19f61;
    return h;
}
```

**Additional constants:**
- `0x165667b1`: X coordinate multiplier
- `0x27d4eb2f`: Y coordinate multiplier
- `0x4bf19f61`: Secondary mixer

---

## Seed Flow

```
Body Seed + Detail Seed
         │
         ▼
   combined_seed
         │
    ┌────┴────┐
    │         │
    ▼         ▼
 + salt_0  + salt_N   (part-specific salts)
    │         │
    ▼         ▼
   hash      hash
    │         │
    ▼         ▼
 % modulo  % modulo   (range reduction)
    │         │
    ▼         ▼
 result_0  result_N   (dimension, color, etc.)
```

---

## Part Salt Constants

### Sequential Salts (0-11)
| Salt | Purpose | Example Usage |
|------|---------|---------------|
| 0 | Base variation | dimension type |
| 1 | Secondary variation | alternate dimension |
| 2 | **Very common** | dimensions, main color |
| 3 | Colors, features | saturation |
| 4 | Colors | hue |
| 5 | Colors | lightness A |
| 6 | Size | lightness B, scale |
| 7-10 | Noise seeds | 4 octaves of noise |
| 11 | Ring count | (hash & 3) + 3 |

### Magic Salts (larger values)
| Salt | Hex | Purpose |
|------|-----|---------|
| 0xea | 234 | Sprite/icon selection |
| 0xc823 | 51235 | Variant selection A |
| 0x13af | 5039 | Variant selection B |
| 0x2668 | 9832 | Variant selection C |
| 0x26d2 | 9938 | Decoration selection |
| 0xdf | 223 | Feature toggle A |
| 0x2c4 | 708 | Feature toggle B |
| 0x20b3 | 8371 | Feature toggle C |
| 0x15 | 21 | Extended part |
| 0x15a | 346 | Ring generation base |
| 0x19 | 25 | Ring generation step |
| 0x18014 | 98324 | Voxel color A |
| 0x82806 | 534534 | Voxel color B |

---

## Hash Call Sites in Creaturegen Region

### Lambda Functions (Painter Callbacks)
Found 72+ lambda functions using the hash pattern:

| Lambda | Address | Salt Pattern | Modulo | Purpose |
|--------|---------|--------------|--------|---------|
| [00] | 18013f350 | +2 | % 5 | Dimension index |
| [05] | 18013f990 | +1, +0 | dual | Two-stage variation |
| [13] | 180140310 | +2 | % varies | General variation |
| [39-44] | 180142790+ | +2 | % 50 | Rotation/offset |
| [56-57] | 180143ab0+ | +0x18014, +0x82806 | | Voxel colors |
| [58, 60] | 180143e70+ | +2 | % 10 | Scale factor |
| [62-72] | 1801442b0+ | rand() | | Random visual effects |

### Standard rand() Usage
Some lambdas (62-72) use the C `rand()` function instead of the hash:
```cpp
// lambda[62] at 1801442b0
iVar1 = rand();
result = (float)(iVar1 % 0x32 + 0x32);  // [50, 100)
```

---

## Dimension Generation

```cpp
// From FUN_18044ed00 (appearance.log:123-174)
void get_dimensions(uint32_t seed, int& w, int& h, int& d) {
    uint32_t hash = appearance_hash_salted(seed, 2);
    uint32_t dim_index = hash % 5;  // 0-4
    int dim_base = dim_index * 2 + 13;  // 13, 15, 17, 19, 21
    w = h = d = dim_base;
}
```

---

## Color Generation

```cpp
// appearance.log:178-191
void get_color_params(uint32_t seed, bool is_pet,
                      float& hue, float& sat, float& light_a, float& light_b) {
    if (!is_pet) {
        hue      = (float)(appearance_hash_salted(seed, 4) % 0x50);        // [0, 80)
        sat      = (float)((appearance_hash_salted(seed, 3) % 0x46) + 90); // [90, 160)
        light_a  = (float)((appearance_hash_salted(seed, 5) % 100) + 80);  // [80, 180)
        light_b  = (float)((appearance_hash_salted(seed, 6) % 0x32) + 200);// [200, 250)
    } else {
        // Pets use fixed color values
    }
}
```

---

## Ring Count

```cpp
// appearance.log:229-231
inline uint32_t get_ring_count(uint32_t seed) noexcept {
    uint32_t h = appearance_hash_salted(seed, 11);
    return (h & 3) + 3;  // Range: [3, 6]
}
```

---

## Noise Seeds (4 octaves)

```cpp
// appearance.log:217-228
inline uint32_t get_noise_seed(uint32_t seed, uint32_t index) noexcept {
    uint32_t h = appearance_hash_salted(seed, 7 + index);  // salts 7, 8, 9, 10
    return h % 100000;  // Range: [0, 99999]
}
```

---

## Test Vectors (Verified)

```cpp
appearance_hash(0)          = 0xc0a9496a
appearance_hash(1)          = 0x27922c9d
appearance_hash(0x12345678) = 0x45adcdd4
appearance_hash(0x3d)       = 0x00000000  // XOR constant → 0 input

appearance_hash_salted(0, 2)       = 0xc6793575
appearance_hash_salted(0, 11)      = 0x6b2fd6c6
appearance_hash_salted(0x1000, 234)= 0xd7950142

position_hash(0, 0)   = 0x00000000
position_hash(64, 64) = 0xa9f28f7a
```

---

## References

- **Binary**: `cubeworld-avx2.dll`, SHA256 `574fe21baa2bce757832de126ed57941c45433ee96fced25ee6d7023b75c8f17` (`c5c08b24…` is only the legacy `game-lib\releases\` folder label, not a file hash)
- **Region**: 0x13A5A0..0x144D93 (creaturegen lambdas and painters)
- **Decompiled sources**: `re/v021/appearance.log`, `re/v021/creaturegen-invokes.txt`, `re/v021/batch54.c`
- **Output**: `creaturegen/prng.h`, `creaturegen/prng.cpp`
