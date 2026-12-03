"""Reproducible structural benchmark; wall times include process startup and parsing."""
import json
import pathlib
import statistics
import subprocess
import tempfile
import time
root = pathlib.Path(__file__).resolve().parents[1]
exe = root / 'build/logicforge'
rows = []
with tempfile.TemporaryDirectory() as tmp:
    path = pathlib.Path(tmp) / 'generated.f'
    for size in (16, 64, 256):
        path.write_text('\n'.join(f'y{i} <= ((a and b) or (a and b)) and \'1\';' for i in range(size)))
        samples = []
        for _ in range(9):
            start = time.perf_counter()
            output = subprocess.check_output([str(exe), 'stats', str(path), '--formula'], text=True)
            samples.append((time.perf_counter() - start) * 1000)
        stats = dict(line.split('=') for line in output.strip().splitlines())
        rows.append({'outputs': size, **{k: int(v) for k, v in stats.items()}, 'median_cli_ms': round(statistics.median(samples), 3)})
print(json.dumps({'workload': 'synthetic repeated Boolean expressions', 'runs': 9, 'results': rows}, indent=2))
