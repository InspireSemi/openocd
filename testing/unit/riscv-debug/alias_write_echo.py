#!/usr/bin/env python3
"""Build actual production register setters against an alias/cache contract fixture."""
from pathlib import Path
import argparse, hashlib, json, subprocess

here = Path(__file__).resolve().parent
repo = here.parents[2]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--output', type=Path, required=True)
parser.add_argument('--cc', default='gcc')
args = parser.parse_args()
out = args.output.resolve()
out.mkdir(parents=True, exist_ok=False)

def extract(path, signature):
    text = path.read_text()
    assert text.count(signature) == 1, signature
    start = text.index(signature)
    end = text.index('\n}', text.index('{', start)) + 2
    return text[start:end]

setter = extract(repo / 'src/target/riscv/riscv_reg.c', 'static int riscv_set_or_write_register(')
callback = extract(repo / 'src/target/riscv/riscv-013_reg.c', 'static int riscv013_reg_set(')
bridge = 'static int riscv_reg_set(struct target *target,enum gdb_regno id,uint64_t value) {return riscv_set_or_write_register(target,id,value,false);}\n'
text = '#include "alias_write_fixture.h"\n' + setter + '\n' + bridge + callback + '\n#include "alias_write_checks.c"\n'
unit = out / 'alias_write_unit.c'
unit.write_text(text)
binary = out / 'alias_write_unit'
argv = [args.cc, '-std=c11', '-O1', '-Wall', '-Wextra', '-Werror', '-I', str(here), str(unit), '-o', str(binary)]
compiled = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True)
(out / 'compile.log').write_text(compiled.stdout + compiled.stderr)
if compiled.returncode:
    raise SystemExit(compiled.returncode)
trial = subprocess.run([str(binary)], stdout=subprocess.PIPE, stderr=subprocess.PIPE, universal_newlines=True)
(out / 'trial.log').write_text(trial.stdout + trial.stderr)
passed = trial.returncode == 0 and 'ECHO_UNIT_DONE checks=26 failures=0' in trial.stdout
report = dict(passed=passed, exit_code=trial.returncode, stdout=trial.stdout, stderr=trial.stderr,
              compile_argv=argv, production_function_sha256=hashlib.sha256((setter+callback).encode()).hexdigest(),
              hardware_validation='NOT_RUN', scope='Actual production alias setter/callback with mocked transport/cache infrastructure; not a complete executable or FPGA qualification.')
(out / 'result.json').write_text(json.dumps(report, indent=2) + '\n')
print(json.dumps(report, indent=2))
raise SystemExit(0 if passed else 1)
