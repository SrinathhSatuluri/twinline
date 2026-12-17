# Microvisor: a KVM-based micro-VMM in C++ that boots a freestanding C++ unikernel

**Why this is niche.** You write both sides of the hardware boundary:

- **The host side** is a virtual machine monitor talking straight to `/dev/kvm` through `ioctl`s, like a tiny Firecracker. It runs no QEMU.
- **The guest side** is a freestanding C++ kernel with no standard library and no OS, booted into 64-bit long mode by code you wrote.

Firecracker (NSDI 2020), Unikraft (EuroSys 2021) and IncludeOS (a C++ unikernel, CppCon 2016/2017 talks ✅) are the reference points. A C++ VMM on KVM is rare (one example is `lvmm` ✅). It also connects to TwinLine: once it works, you can boot the line handler as a single-purpose unikernel and measure it against Linux.

## Architecture

```
 HOST (Linux user space, C++20)                         GUEST (freestanding C++, -ffreestanding -nostdlib)
 ┌──────────────────────────────────────────┐          ┌─────────────────────────────────────────────┐
 │ Vm:   KVM_CREATE_VM, guest RAM via mmap   │          │ boot.S: 32→64-bit, GDT, PML4 identity map   │
 │       (+ huge pages), KVM_SET_USER_MEMORY │          │ crt0: zero .bss, run global ctors           │
 │ Vcpu: one std::jthread per vCPU,          │  VM exit │ kmain(): serial console, IDT, timer (LAPIC) │
 │       KVM_RUN loop, exit dispatcher       │◄────────►│ bump + slab allocator (operator new)        │
 │ Devices (bus abstraction):                │  PIO /   │ virtio-mmio driver: virtqueue rings         │
 │   - 16550 UART  (port I/O)                │  MMIO    │ tiny UDP stack ─► app (echo / feed handler) │
 │   - virtio-mmio block + net               │          └─────────────────────────────────────────────┘
 │   - net backend: TAP, then AF_XDP         │
 │ Snapshot/restore: regs + dirty-page log   │
 │ GDB stub (optional) for guest debugging   │
 └──────────────────────────────────────────┘
```

## Fundamentals checklist

- **CPU architecture:**
  - Real mode → protected mode → long mode.
  - GDT, IDT, 4-level paging, control registers (`CR0`, `CR3`, `CR4`, `EFER`).
  - Interrupts, the LAPIC timer, and `cpuid`/MSRs.
- **Virtualization:** VMX concepts through KVM, VM exits (`KVM_EXIT_IO`, `KVM_EXIT_MMIO`, `KVM_EXIT_HLT`), irqfd/ioeventfd, and dirty-page logging.
- **C++ with no runtime:** freestanding builds, linker scripts, running global constructors by hand, your own `operator new`, `[[gnu::section]]`, `volatile` vs atomics for MMIO, and `std::bit_cast` for register layouts.
- **Concurrency:** multi-vCPU threads in the host, virtqueue producer/consumer rings shared across the VM boundary (a lock-free ring with memory barriers that both a CPU and a "device" observe), and SMP bring-up in the guest (stretch).
- **Networking:** virtio-net, a TAP backend, then an AF_XDP backend, and a minimal ARP/IP/UDP stack inside the guest.
- **Tooling:** `perf kvm stat`, counting exits per second, and boot-time measurement (Firecracker's ~125 ms target is the benchmark to beat).

## Milestones

0. **Harness first.** Exit: the host VMM builds under the sanitizer presets, the guest builds freestanding with UBSan handlers and a stack protector, a libFuzzer target exercises the (still empty) virtqueue parser, and CI can boot a guest or reports clearly that `/dev/kvm` is missing.
1. **"Hello" from real mode.** Create a VM with 1 vCPU, load 16 bytes of machine code, and handle `KVM_EXIT_IO` to print a character.
2. **Long mode.** Set up the GDT, page tables and `EFER.LME` from the host. Jump to a 64-bit entry point. Get a freestanding C++ `kmain` printing over the emulated UART.
3. **Guest runtime.** Add the IDT, exception handlers (page faults print `CR2`), the LAPIC timer interrupt, and a heap with `operator new`. Run global constructors.
4. **virtio.** Build a virtio-mmio transport, a virtio-blk device (host file backend), then virtio-net with a TAP backend. A guest UDP echo server answers from the host.
5. **Performance.** Make vCPU and I/O threads pinned, use irqfd/ioeventfd to avoid exit storms, and swap TAP for AF_XDP. Count exits per packet and drive them down.
6. **Snapshot/restore.** Save registers and memory. Use dirty logging for incremental snapshots. Measure restore-to-first-instruction time.
7. **Crossover.** Run TwinLine's arbiter as the guest app and compare its latency histogram with the Linux process version.

## Other low-level ideas

- **A copy-and-patch JIT** (Xu & Kjolstad, OOPSLA 2021) for a small packet-filter or strategy DSL. Compile stencils with Clang, then patch holes at runtime into `mmap(PROT_EXEC)` memory. CPython adopted this technique (PyCon 2024 talk ✅).
- **A user-space TCP stack on AF_XDP.** It's the mTCP/TAS idea at hobby scale, with a congestion-control state machine and zero-copy buffers.
- **A NUMA-aware, size-class memory allocator** with per-thread caches and huge-page arenas, benchmarked against jemalloc, tcmalloc and mimalloc.
- **A RISC-V (RV64GC) emulator** with an interpreter, then a basic-block JIT, that boots xv6 or Linux.

## Verification

- **Host VMM:** the full build matrix in [plan.md](plan.md#verification-toolchain). The vCPU threads and the device bus are ordinary multithreaded C++.
- **Freestanding guest:** the usual sanitizer runtimes aren't available, but UBSan still works if the guest implements the `__ubsan_handle_*` callbacks itself and prints the report to the serial console, which is how the Linux kernel uses UBSan. Add `-fstack-protector-strong` with your own `__stack_chk_fail`, and unmapped guard pages around guest stacks so overflows fault instead of corrupting memory.
- **Fuzz the device models.** Everything the guest writes into a virtqueue is untrusted input to the host. Fuzz the virtqueue and descriptor parsing in-process with libFuzzer (no KVM needed). Hypervisor fuzzing research shows this is where the bugs are: Hyper-Cube (NDSS 2020) found 54 new bugs and earned 37 CVEs, and Nyx (USENIX Security 2021) added coverage guidance with fast snapshots.
- **Boot tests in CI.** Boot the guest under the VMM and check its serial output. This needs `/dev/kvm` on the CI runner; check that yours exposes it, and fall back to a self-hosted runner if not.
