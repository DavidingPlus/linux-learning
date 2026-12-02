import hashlib
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


build = Path(sys.argv[1]).resolve()


def run(directory, *args, success=True):
    result = subprocess.run(
        [f"./school-course-exp4-{directory.name}", *args],
        cwd=directory, text=True, capture_output=True,
    )
    assert (result.returncode == 0) == success, (result.args, result.stderr)
    return result.stdout


with tempfile.TemporaryDirectory() as temporary:
    root = Path(temporary) / "exp4"
    shutil.copytree(build, root)
    assert run(root / "01") == "f()\n"

    step = root / "02"
    executable = step / "school-course-exp4-02"
    original = hashlib.sha256(executable.read_bytes()).digest()
    shutil.copyfile(step / "libworld.so", step / "libfunc.so")
    assert run(step) == "Hello World!\n"
    shutil.copyfile(step / "libchina.so", step / "libfunc.so")
    assert run(step) == "Hello China!\n"
    assert hashlib.sha256(executable.read_bytes()).digest() == original

    assert set(run(root / "03").splitlines()) == {"Hello World!", "Hello China!"}
    for number in ("04", "05", "06"):
        step = root / number
        help_text = run(step, "help")
        assert "Function ID 1" in help_text and "Function ID 2" in help_text
        if number != "04":
            assert run(step, "1") == "Hello World!\n"
            assert run(step, "2") == "Hello China!\n"
            run(step, "999", success=False)
        run(step, success=False)

    shutil.rmtree(root / "03" / "plugin")
    run(root / "03", success=False)

print("实验四六步验证通过")
