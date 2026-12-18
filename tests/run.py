"""Black-box regression suite; no third-party dependencies."""
import pathlib, subprocess, sys, tempfile
exe = pathlib.Path(sys.argv[1]).resolve()
cases = [
    ('arithmetic', 'moan(2 + 3 * 4);', 0, '14', ''),
    ('array', 'insert_into a = [1,2]; a[0] = 3; moan(a[0]);', 0, '3', ''),
    ('map', 'insert_into m = {"a": 2}; moan(m["a"]);', 0, '2', ''),
    ('exception', 'try_me { throw_me "oops"; } catch_me (e) { moan(e); }', 0, 'oops', ''),
    ('division', 'moan(1 / 0);', 7, None, ''),
    ('bounds', 'insert_into a = [1]; moan(a[9]);', 7, None, ''),
    ('huge index', 'insert_into a = [1]; moan(a[999999999999]);', 7, None, ''),
    ('fractional index', 'insert_into a = [1]; moan(a[0.5]);', 7, None, ''),
    ('huge substring', 'moan(substr("a", 999999999999, 1));', 7, None, ''),
    ('types', 'moan(type(1)); moan(toNumber("12") + 1); moan(toString(42));', 0, 'number\n13\n42', ''),
    ('invalid conversion', 'moan(toNumber("12x"));', 7, None, ''),
    ('math', 'moan(sin(0)); moan(cos(0));', 0, '0\n1', ''),
    ('input', 'moan(input());', 0, 'hello', 'hello\n'),
]
with tempfile.TemporaryDirectory() as tmp:
    path = pathlib.Path(tmp) / 'test.fmb'
    for name, source, code, output, stdin in cases:
        path.write_text(source, encoding='utf-8')
        r = subprocess.run([str(exe), str(path)], input=stdin, text=True, capture_output=True, timeout=10)
        assert r.returncode == code and (output is None or r.stdout.strip() == output), (name, r.returncode, r.stdout, r.stderr)
        print('PASS', name)
for name, expected in [('hello', 'Hello, Femboy!'), ('test_ok', '55'), ('test_gc_references', '1')]:
    r = subprocess.run([str(exe), str(pathlib.Path(__file__).resolve().parents[1] / 'examples' / (name+'.fmb'))], text=True, capture_output=True, timeout=10)
    assert r.returncode == 0 and r.stdout.strip() == expected, (name, r.returncode, r.stdout, r.stderr)
    print('PASS', name)
