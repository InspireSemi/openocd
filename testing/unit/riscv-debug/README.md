# RISC-V debug helper regression

Run on a POSIX host with Python 3 and GCC with undefined-behavior sanitizer support:

```sh
python3 testing/unit/riscv-debug/run.py --output /tmp/openocd-debug-unit-evidence
```

The output directory must be new. Evidence and generated test translation units are retained. No hardware, adapter, root permissions, autotools build or network is required. `--source-root` selects an alternative checkout for a before/after comparison.

The runner extracts the actual current function definitions from `src`; it does not carry copies of their implementations. Transport/state dependencies are stubbed explicitly. Assertions are enabled.

Coverage: seven success/preparation/timeout/recovery paths; busy detection over 4,096 combinations of DMI address width, OP and data, including an explicit 66-bit scan; 131,072 legal generic-helper offset/width/pattern checks; and assertion rejection of widths 0, 65 and 66. A recovery halt must never turn a failed single-step into success. The original company fork is expected to fail several cases.

These are host function tests. Full-program serial-JTAG and FPGA evidence remains a separate acceptance layer. The premature address-translation log removal is a source-ordering correction and is not claimed to have a demonstrated FPGA crash.

`alias_write_echo.py` checks that a register write through an alias such as
`pc` or `priv` leaves the written value in the alias's buffer, which `reg`
prints straight after the write (26 checks). Run it the same way, with a new
output directory:

```sh
python3 testing/unit/riscv-debug/alias_write_echo.py --output /tmp/openocd-alias-echo-evidence
```
