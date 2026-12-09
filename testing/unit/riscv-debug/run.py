#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Host-only regression of exact current source functions; no adapter access."""
import argparse
import hashlib
import json
import re
import resource
import signal
import subprocess
from pathlib import Path

def function(path, name):
    source = path.read_text()
    # Mask C comments and literals without moving character offsets. This
    # keeps braces in diagnostic strings from changing the function boundary.
    token = r'/\*[\s\S]*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\''
    masked = re.sub(token, lambda m: ' ' * len(m[0]), source)
    pattern = r'^static[\w \t*]*\s+' + re.escape(name) + r'\s*\([^;{}]*\)\s*\{'
    matches = list(re.finditer(pattern, masked, re.M))
    if len(matches) != 1:
        raise RuntimeError('Expected one definition of ' + name + ' in ' + str(path))
    start = matches[0].start()
    opening = masked.index('{', start)
    depth = 1
    end = opening + 1
    while depth:
        depth += (masked[end] == '{') - (masked[end] == '}')
        end += 1
    return source[start:end] + '\n'

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root', type=Path,
                        default=Path(__file__).resolve().parents[3])
    parser.add_argument('--output', type=Path, required=True,
                        help='New evidence directory; retained after execution')
    parser.add_argument('--cc', default='gcc')
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=False)
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    assets = Path(__file__).resolve().parent
    src = args.source_root / 'src'
    definitions = {
        'step': [(src/'target/riscv/riscv-013.c', 'riscv013_step_or_resume_current_hart'),
                 (src/'target/riscv/riscv.c', 'riscv_step_rtos_hart')],
        'busy': [(src/'helper/binarybuffer.h', 'buf_get_u32'),
                 (src/'helper/binarybuffer.h', 'buf_get_u64'),
                 (src/'target/riscv/batch.c', 'riscv_batch_was_scan_busy')],
        'guard': [(src/'helper/binarybuffer.h', 'buf_get_u64')],
    }
    cases = {'step': [(str(n), [str(n)], 0) for n in range(7)],
             'busy': [('all-address-widths', ['32'], 0), ('66-bit-scan', ['wide'], 0)],
             'guard': [('legal-offset-widths', [], 0)] +
                      [('invalid-' + str(n), [str(n)], -signal.SIGABRT) for n in [0, 65, 66]]}
    results = []
    for group, functions in definitions.items():
        code = (assets/(group+'-prefix.c.inc')).read_text()
        code += '\n'.join(function(p, n) for p, n in functions)
        code += (assets/(group+'-main.c.inc')).read_text()
        generated = args.output/(group+'.c')
        generated.write_text(code)
        binary = args.output/group
        command = [args.cc, '-std=c11', '-O2', '-g', '-Wall', '-Wextra', '-Werror',
                   '-fsanitize=undefined', '-fsanitize-undefined-trap-on-error',
                   str(generated), '-o', str(binary)]
        with (args.output/(group+'-compile.log')).open('w') as log:
            compiled = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=60)
        if compiled.returncode:
            raise RuntimeError('Compile failed: ' + group)
        for name, arguments, expected in cases[group]:
            raw = args.output/(group+'-'+name+'.log')
            with raw.open('w') as log:
                run = subprocess.run([str(binary)] + arguments, stdout=log,
                                     stderr=subprocess.STDOUT, timeout=15)
            row = dict(group=group, case=name, exit_code=run.returncode,
                       expected_exit=expected, expectation_met=run.returncode == expected,
                       raw=str(raw), raw_sha256=sha(raw),
                       function_sources=[dict(path=str(p), sha256=sha(p), function=n)
                                         for p, n in functions],
                       compile_argv=command, generated_sha256=sha(generated),
                       binary_sha256=sha(binary))
            results.append(row)
            print(group, name, run.returncode, 'PASS' if row['expectation_met'] else 'FAIL', flush=True)
    summary = dict(scope='Exact extracted source functions with transport/state stubs; no full executable or physical FPGA proof.',
                   all_expected=all(r['expectation_met'] for r in results), rows=results)
    (args.output/'results.json').write_text(json.dumps(summary, indent=2) + '\n')
    return 0 if summary['all_expected'] else 1

if __name__ == '__main__':
    raise SystemExit(main())
