# PIE Boot Hang Issue and Resolution

## Issue Summary

MobyDick OS Stage-1 kernel was hanging immediately after "Long mode setup complete" with no output. The root cause was Position Independent Executable (PIE) linking combined with missing ELF relocation processing, resulting in corrupted pointers in the `.kinit` section.

**Date Discovered:** December 2025  
**Severity:** Critical - Complete boot failure  
**Status:** Resolved

---

## Symptoms

1. **Boot Hang:** Stage-1 kernel loaded but produced no output
2. **No Error Messages:** System appeared frozen with no exception information
3. **Silent Failure:** Execution stopped during module initialization

Debug output revealed:
```
kinit_start()...
  Examining kinit pointer at 0x80a19b40
  kinit obj at 0x00219b40
  grp : 0x2e66841f | ord : 0x1f0f2e66 | func: 0x841f0f | data: 0x1f0f2e66
```

Garbage values indicated invalid memory access.

---

## Root Cause Analysis

### The Problem Chain

#### 1. PIE Compilation
Stage-1 kernel was built with `-pie` flag:
```bash
# build-stage1.sh (BEFORE)
LDFLAGS="-T linker-stage1.ld -pie"
```

#### 2. Link-Time Address Assignment
PIE executables expect to load at any address, so the linker assigns relative addresses starting from 0x0:

```
Linker Script (linker-stage1.ld):
. = SIZEOF_HEADERS;  # Start at 0x0 + header size

.kinit Section Content:
0x00219b40  -> Pointer to cpuid_kinit structure
0x00219ba0  -> Pointer to vmem_kinit structure
0x00219c00  -> Pointer to task_kinit structure
```

These are **absolute pointers** expecting base address 0x0.

#### 3. Runtime Load Address Mismatch
Stage-0 loader placed Stage-1 at physical address **0x804000**:
```c
// kernel/kernel-stage0.c
task_load_image(task, (void*)&mem_hole, ELF_PIE);
// Loaded at: 0x804000 (actual runtime address)
```

The `.kinit` section ended up at `0x804000 + 0x219b40 = 0x80a19b40`, but the **values stored** in it were still `0x00219b40`, `0x00219ba0`, etc.

#### 4. Missing Relocation Processing
PIE executables require processing of ELF relocations (R_X86_64_RELATIVE type):
```
Relocation Entry:
  Type: R_X86_64_RELATIVE
  Offset: 0x219b40
  Action: *address = base_address + *address
```

Our ELF loader (`abi/elf64.c`) **did not process relocations**, so pointers remained unrelocated.

#### 5. Invalid Memory Access
When `kinit_start()` executed:
```c
// include/kinit.h
for (kip = &__start_kinit; kip < &__stop_kinit; kip++) {
    kinit_t *kin = *kip;  // Read pointer value: 0x00219b40 (INVALID!)
    
    uint32_t group = kin->group;  // Dereference 0x00219b40 - random data!
    kinit_function_t func = kin->func;  // func = 0x841f0f (garbage)
    
    ret = func(kin->data);  // Call 0x841f0f - PAGE FAULT!
}
```

Dereferencing `0x00219b40` (low memory) returned garbage values. Attempting to call function at `0x841f0f` caused a page fault, triple fault, and system hang.

---

## The Fix

### Solution: Non-PIE with Fixed Base Address

Changed Stage-1 from PIE to non-PIE with a fixed base address of **0x800000**.

#### Changes Made

**1. Build Script** (`build-stage1.sh`):
```bash
# Line 51 - Changed from:
LDFLAGS="-T linker-stage1.ld -pie"

# To:
LDFLAGS="-T linker-stage1.ld -no-pie"
```

**2. Linker Script** (`linker-stage1.ld`):
```ld
/* Lines 12-16 - Changed from: */
. = SIZEOF_HEADERS;

/* To: */
. = 0x800000;
PROVIDE(__BASE__ = .);
. = 0x800000 + SIZEOF_HEADERS;
```

**3. Loader Flags** (`kernel/kernel-stage0.c`):
```c
/* Line 90 - Changed from: */
task_load_image(task, (void*)&mem_hole, ELF_PIE);

/* To: */
task_load_image(task, (void*)&mem_hole, 0);
```

### Why This Works

With non-PIE and fixed base address:

1. **Linker assigns absolute addresses:**
   ```
   Base: 0x800000
   .kinit pointers: 0x80a19b40, 0x80a19ba0, 0x80a19c00
   ```

2. **No relocations needed** - addresses are final at link time

3. **Runtime addresses match link-time addresses:**
   ```c
   kinit_t *kin = *kip;  // Reads 0x80a19b40 (VALID!)
   kin->group;           // Dereferences valid address
   kin->func();          // Calls real function pointer
   ```

4. **All pointers valid** - system boots successfully

---

## Technical Background

### PIE vs Non-PIE

| Aspect | PIE (Position Independent) | Non-PIE (Fixed Address) |
|--------|---------------------------|-------------------------|
| Base Address | Can load anywhere | Fixed at link time |
| Relocation | Required at load time | Not needed |
| Addressing | PC-relative | Absolute |
| Use Case | User apps, shared libs | Kernels, firmware |
| Security | ASLR support | Deterministic layout |
| Loader Complexity | Must process relocations | Simple load-and-go |

### Why PIE Isn't Needed for Kernels

1. **Fixed Memory Layout:** Kernels load at predetermined addresses
2. **No ASLR Benefit:** Address randomization doesn't protect kernel space effectively
3. **Performance:** Absolute addressing is more efficient
4. **Simplicity:** No relocation processing overhead
5. **Standard Practice:** Linux, BSD, and most kernels use fixed addresses

### The `.kinit` Section

The `.kinit` section is a custom linker section that collects module initialization data:

```c
// Example module registration
ADD_KINIT_MODULE(KINIT_GROUP_KSERVICES, KINIT_ORDER_FIRST, 
                 cpuid_init, &cpuid_module);

// Expands to:
static kinit_t cpuid_kinit = {
    .group = KINIT_GROUP_KSERVICES,
    .order = KINIT_ORDER_FIRST,
    .func = cpuid_init,
    .data = &cpuid_module
};
static kinitp_t cpuid_kinitp __section(".kinit") = &cpuid_kinit;
```

The linker collects all `kinitp_t` pointers into `.kinit`:
```
[.kinit section]
0x80a19b40: &cpuid_kinit
0x80a19b48: &vmem_kinit
0x80a19b50: &task_kinit
...
```

At boot, `kinit_start()` walks this array to discover and register modules.

**Critical Requirement:** Pointers must be valid at runtime!

---

## Verification

After applying the fix:

```
Stage-1 Boot Output:
Long mode setup complete
*****************************
MobyDick OS Stage-1 loading
*****************************
[Stage-1] Initializing 8259A PIC controllers
  kinit_start()...
  kinit_sort(KSERVICES)...
  kinit_load_group(KSERVICES)...
Loading module cpuid_module
Loading module vmem_module
Loading module task_module
Loading module syscall_module
Loading module root_module
Loading module i8042_module
  All module groups loaded successfully.
...
[MobyDick Banner Displayed]
[Shell Prompt Appears]
```

System now boots successfully to interactive shell.

---

## Lessons Learned

1. **PIE requires relocation support** - Can't use PIE without implementing ELF relocation processing
2. **Kernel linking differs from user apps** - Standard practices don't always apply
3. **Silent failures are hard to debug** - Extensive debug output was crucial
4. **Link-time vs runtime addresses matter** - Must match for direct pointer storage
5. **Simple is better for kernels** - Non-PIE is standard practice for good reason

---

## References

- ELF Specification: https://refspecs.linuxfoundation.org/elf/elf.pdf
- x86_64 ABI: https://refspecs.linuxbase.org/elf/x86_64-abi-0.99.pdf
- PIE and ASLR: https://en.wikipedia.org/wiki/Address_space_layout_randomization
- Linux Kernel Memory Layout: https://www.kernel.org/doc/Documentation/x86/x86_64/mm.txt

---

## Future Considerations

If PIE support is ever needed:

1. Implement ELF relocation processing in `elf64_load()`
2. Handle R_X86_64_RELATIVE relocation type:
   ```c
   void process_relocations(Elf64_Ehdr *ehdr, void *base) {
       // Find .rela.dyn section
       // For each R_X86_64_RELATIVE:
       //   *((uint64_t*)(base + reloc->offset)) += (uint64_t)base;
   }
   ```
3. Test with modules loaded at various addresses
4. Benchmark performance impact
5. Document use cases that justify the complexity

For now, non-PIE remains the correct choice.
