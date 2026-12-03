import itertools
import pathlib
import subprocess
import tempfile

root = pathlib.Path(__file__).resolve().parents[1]
exe = root / 'build/logicforge'
def run(*args):
    return subprocess.check_output([str(exe), *map(str, args)], text=True)
source = root / 'examples/selector.vhd'
assert 'selected: 0 0 0 1 1 0 1 1;' in run('simulate', source, root / 'examples/selector.w')
assert 'digraph circuit' in run('dot', source)
with tempfile.TemporaryDirectory() as tmp:
    tmp = pathlib.Path(tmp)
    for opt in ([], ['--no-opt']):
        cpp = tmp / 'sim.cpp'
        cpp.write_text(run('cpp', source, *opt))
        binary = tmp / 'sim'
        subprocess.run(['clang++', '-std=c++17', '-Wall', '-Wextra', str(cpp), '-o', str(binary)], check=True)
        for a, b, s in itertools.product((0, 1), repeat=3):
            value = b if s else a
            actual = subprocess.check_output([str(binary), f'{a}{b}{s}'], text=True)
            assert f'selected={value}\n' in actual
            assert f'inverted={1-value}\n' in actual
        assert subprocess.run([str(binary), 'xyz']).returncode != 0
# Exercise CSE across equations and internal dependency ordering in generated code.
    formula = tmp / 'shared.f'
    formula.write_text("gate <= b and a; first <= a and b; last <= gate xor c;")
    cpp.write_text(run('cpp', formula, '--formula'))
    subprocess.run(['clang++', '-std=c++17', str(cpp), '-o', str(binary)], check=True)
    for a, b, c in itertools.product((0, 1), repeat=3):
        actual = subprocess.check_output([str(binary), f'{a}{b}{c}'], text=True)
        assert f'gate={a & b}\n' in actual
        assert f'first={a & b}\n' in actual
        assert f'last={(a & b) ^ c}\n' in actual
print('Generated C++ simulators: all 24 truth-table comparisons passed')
