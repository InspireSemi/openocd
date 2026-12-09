# Building InspireSemi OpenOCD

`master` tracks upstream OpenOCD. The InspireSemi (Thunderbird) changes are on
the branches listed below, so check one of those out before building.

## InspireSemi branches

| Branch | What it contains |
|---|---|
| `InspireSemi_A0_Hacked` | Thunderbird A0 bring-up: loader driven by `loader.txt`, halt/resume and register dump, flash utility fixes, and A0 addresses and SIM config. |
| `InspireSemi_B0E_Bringup` | `InspireSemi_A0_Hacked` plus the B0E VCD simulation changes: Hart0 DM halt, HSIO base addresses and `bitbang_openocd.cfg` updates. |
| `InspireSemi_ATE_sim` | A0 bring-up series (through the flash utility fixes) plus code that generates `.vcd` files in simulation for ATE testing. |
| `InspireSemi_B0` | Upstream OpenOCD plus Thunderbird SOC support: SIM, XVC and PCIe `.cfg` files, Xilinx XVC driver offset, DMI busy delays, virtual address sign extension and a DM dummy read. |
| `THUNDERSW-120-riscv-debug-fixes` | `InspireSemi_B0` plus RISC-V debug fixes (DMI busy check, failed single-step reporting, register alias write echo) and host regression tests. |

Every InspireSemi branch adds the current git branch name to the version
string, so `openocd --version` shows which branch a binary was built from:

```
Open On-Chip Debugger 0.12.0+dev-g5c06e574e InspireSemi_B0 (2026-12-08-17:59)
```

## Build steps

1. Clone the repository and check out a branch:

   ```sh
   git clone git@github.com:InspireSemi/openocd.git
   cd openocd
   git checkout InspireSemi_B0
   ```

2. Fetch the `jimtcl` and `libjaylink` submodules. The configure options below
   build both from these submodules, and a plain `./bootstrap` does not fetch
   them:

   ```sh
   git submodule init
   git submodule update
   ```

3. Generate the build system:

   ```sh
   ./bootstrap
   ```

4. Configure:

   ```sh
   ./configure --prefix=/opt/openocd/ --enable-internal-jimtcl --enable-internal-libjaylink --enable-jlink --enable-ftdi --enable-cmsis-dap --enable-remote-bitbang
   ```

5. Build, and install to `/opt/openocd/` if needed:

   ```sh
   make -j"$(nproc)"
   sudo make install
   ```

   Without installing, the binary is `src/openocd`.

## Switching branches

After checking out a different branch, update the submodules and repeat steps
3 to 5. `bootstrap` and `configure` need to run again because each branch can
change the build files.

```sh
git checkout <branch>
git submodule update
./bootstrap
./configure --prefix=/opt/openocd/ --enable-internal-jimtcl --enable-internal-libjaylink --enable-jlink --enable-ftdi --enable-cmsis-dap --enable-remote-bitbang
make -j"$(nproc)"
```

## Regression tests (THUNDERSW-120-riscv-debug-fixes only)

These run on the host and need Python 3.6 or later and GCC. Each output
directory must not exist yet.

```sh
python3 testing/unit/riscv-debug/run.py --output /tmp/openocd-debug-unit-evidence
python3 testing/unit/riscv-debug/alias_write_echo.py --output /tmp/openocd-alias-echo-evidence
```
