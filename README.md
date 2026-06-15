# FPConv — Floating-Point Format Converter for FloPoCo

A FloPoCo operator that converts a floating-point number from one custom format `(wEIn, wFIn)` to another `(wEOut, wFOut)`, handling exponent re-biasing, mantissa resizing, and exception propagation entirely in combinatorial VHDL.

---

## Repository Structure

You only need to add **two folders**:

```
flopoco/code/VHDLOperators/
├── src/
│   └── FPConv/                  ← ADD THIS FOLDER
│       ├── FPConv.cpp
│       └── CMakeLists.txt
└── include/
    └── flopoco/
        └── FPConv/              ← ADD THIS FOLDER
            └── FPConv.hpp
```

---

## Installation

### 1. Copy the folders

```bash
cp -r src/FPConv   /path/to/flopoco/code/VHDLOperators/src/
cp -r include/FPConv  /path/to/flopoco/code/VHDLOperators/include/flopoco/
```

### 2. Register the subdirectory in CMake

Edit `/path/to/flopoco/code/VHDLOperators/src/CMakeLists.txt` and add:

```cmake
add_subdirectory(FPConv)
```

### 3. Register the operator in UserInterface.cpp

Edit `/path/to/flopoco/code/VHDLOperators/src/UserInterface.cpp`:

Add the include at the top:
```cpp
#include "FPConv/FPConv.hpp"
```

Add the factory registration inside the registration function:
```cpp
FPConv::registerFactory();
```

### 4. Build

```bash
cd /path/to/flopoco/build
cmake ..
make -j$(nproc)
```

### 5. Run

```bash
./flopoco FPConv wEIn=5 wFIn=10 wEOut=8 wFOut=23
```

---

## FloPoCo Floating-Point Format

FloPoCo represents a floating-point number on `wE + wF + 3` bits:

```
[ exn(2) | sign(1) | exp(wE) | frac(wF) ]
```

| Field  | Bits | Meaning |
|--------|------|---------|
| `exn`  | 2    | `00`=zero, `01`=normal, `10`=infinity, `11`=NaN |
| `sign` | 1    | `0`=positive, `1`=negative |
| `exp`  | wE   | Biased exponent |
| `frac` | wF   | Mantissa (implicit leading `1.` not stored) |

---

## How it works — Simple Explanation

A floating-point number is stored as three parts: **sign**, **exponent**, **mantissa**.

When changing format, each part is handled differently:

---

### Exponent — Re-biasing

Each format stores the exponent with a different **bias** (an offset added so the exponent is always positive):

```
bias = 2^(wE-1) - 1
```

| Format | wE | bias |
|--------|-----|------|
| Small  | 5   | 15   |
| Medium | 8   | 127  |
| Large  | 11  | 1023 |

To convert, we just shift the exponent by the difference between the two biases:

```
new_exponent = old_exponent + (biasOut - biasIn)
```

**Increasing** (wEIn=5 → wEOut=8):
```
diffBias = 127 - 15 = +112
new_exp  = old_exp + 112       ← exponent gets bigger
```

**Decreasing** (wEIn=8 → wEOut=5):
```
diffBias = 15 - 127 = -112
new_exp  = old_exp - 112       ← exponent gets smaller
```

If the result is **too small** (negative) → **underflow** → output becomes zero.
If the result is **too large** → **overflow** → output becomes infinity.

---

### Mantissa — Padding or Truncation

The mantissa stores the fractional bits after the implicit `1.`

**Increasing precision** (wFIn=10 → wFOut=23, need 13 more bits):
```
Y_frac = X_frac & "0000000000000"    ← append zeros on the right
```
Adding zeros on the right does not change the value — it just gives more room for future precision.

**Decreasing precision** (wFIn=23 → wFOut=10, keep only 10 bits):
```
Y_frac = X_frac(22 downto 13)       ← keep the most significant bits
```
We keep the **left** (most significant) bits because they carry the most information. The right bits (least significant) are discarded — this is a truncation, not rounding.

**Same size** (wFIn=10 → wFOut=10):
```
Y_frac = X_frac                     ← direct copy
```

---

### Exceptions — Sign and Special Values

- **Sign** is always copied unchanged — converting format never changes the sign.
- **Zero, Infinity, NaN** are always copied unchanged — they are special values that do not depend on the format.
- Only a **normal number** can become zero (underflow) or infinity (overflow) after conversion.

---

## Full Data Flow

```
Input X  [wEIn + wFIn + 3 bits]
        │
        ├─ exn  [2b] ──────────────────────► Y_exn  (zero/inf if ov/uf)
        ├─ sign [1b] ──────────────────────► X_sign (always unchanged)
        ├─ exp  [wEIn b] ─── + diffBias ───► Y_exp  [wEOut b]
        └─ frac [wFIn b] ─── pad/truncate ─► Y_frac [wFOut b]
                                                     │
                                         R [wEOut + wFOut + 3 bits]
```

---

## Mathematical Formulas

### Bias

```
biasIn  = 2^(wEIn-1)  - 1
biasOut = 2^(wEOut-1) - 1
diffBias = biasOut - biasIn
```

### Exponent re-biasing

```
Y_exp = X_exp + diffBias
```

Computed on `expExtW = max(wEIn, wEOut) + 2` bits to detect overflow and underflow.

### Underflow and overflow

```
underflow = 1  if Y_exp < 0               (sign bit = 1)
overflow  = 1  if Y_exp > 2^wEOut - 1    (exceeds max)
```

### Mantissa

```
deltaF = wFOut - wFIn

if deltaF = 0 : Y_frac = X_frac
if deltaF > 0 : Y_frac = X_frac shifted left by deltaF  (zero-pad right)
if deltaF < 0 : Y_frac = X_frac shifted right by -deltaF (truncate right)
```

### Output reconstruction

```
R = Y_exn & X_sign & Y_exp & Y_frac
|R| = wEOut + wFOut + 3 bits
```

---

## Dependencies

The generated VHDL uses `ieee.numeric_std` for signed arithmetic.
`useNumericStd()` is called in the constructor to instruct FloPoCo to emit the correct library headers.

```vhdl
library ieee;
use ieee.std_logic_1164.all;
use ieee.numeric_std.all;
```

---

## Parameters

| Parameter | Type | Description                     |
|-----------|------|---------------------------------|
| `wEIn`    | int  | Input exponent width in bits    |
| `wFIn`    | int  | Input mantissa width in bits    |
| `wEOut`   | int  | Output exponent width in bits   |
| `wFOut`   | int  | Output mantissa width in bits   |

---

## Example

Convert from a 5-bit exponent / 10-bit mantissa format to an 8-bit exponent / 23-bit mantissa format:

```bash
./flopoco FPConv wEIn=5 wFIn=10 wEOut=8 wFOut=23
```

|               | Input   | Output  |
|---------------|---------|---------|
| Bus width     | 18 bits | 34 bits |
| Exponent bias | 15      | 127     |
| diffBias      | +112    |         |

---

## References

- FloPoCo: https://flopoco.org
- IEEE 754 floating-point standard
