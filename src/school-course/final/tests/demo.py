#!/usr/bin/env python3
"""在临时目录验证中心、双节点、插件更新和任务迁移。"""

import contextlib
from pathlib import Path
import queue
import re
import shutil
import subprocess
import sys
import tempfile
import threading
import time


build = Path(sys.argv[1]).resolve()
processes = []
events = queue.Queue()
history = []
deadline = time.monotonic() + 90


def collect(process):
    for line in process.stdout:
        events.put(line.rstrip())
    events.put("CENTER_EXIT")


def wait_for(text):
    for line in history:
        if text in line:
            return line
    while True:
        remaining = deadline - time.monotonic()
        assert remaining > 0, f"timed out waiting for {text}"
        line = events.get(timeout=remaining)
        print(line, flush=True)
        history.append(line)
        assert not line.startswith(
            ("ERROR", "DISCONNECTED", "RULE_FAILED", "CENTER_EXIT")), line
        if text in line:
            return line


def command(center, text):
    print(f"> {text}", flush=True)
    center.stdin.write(text + "\n")
    center.stdin.flush()


def counts(line):
    return tuple(int(re.search(rf"\b{name}=(\d+)", line)[1])
                 for name in ("processed", "info", "warn", "error", "anomaly", "next"))


with tempfile.TemporaryDirectory() as directory, contextlib.ExitStack() as stack:
    root = Path(directory)
    shutil.copytree(build / "data", root / "data")
    shutil.copytree(build / "plugins", root / "plugins")
    try:
        center = subprocess.Popen(
            [build / "school-course-final-center", "0"], cwd=root,
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            text=True, bufsize=1,
        )
        processes.append(center)
        reader = threading.Thread(target=collect, args=(center,), daemon=True)
        reader.start()
        listening = wait_for("LISTENING port=")
        port = listening.split("port=")[1]
        for node in ("A", "B"):
            output = stack.enter_context((root / f"node-{node}.log").open("w"))
            processes.append(subprocess.Popen(
                [build / "school-course-final-node", node, port], cwd=root,
                stdout=output, stderr=subprocess.STDOUT,
            ))
        wait_for("READY commands:")

        command(center, "update v1")
        wait_for("RULE_READY A v1")
        wait_for("RULE_READY B v1")
        command(center, "run auth-v1 A auth 0 1000")
        command(center, "run http-v1 B http 0 1000")
        wait_for("PROGRESS task=auth-v1")
        wait_for("PROGRESS task=http-v1")
        assert counts(wait_for("REPORT task=auth-v1")
                      ) == (1000, 600, 300, 100, 400, 1000)
        assert counts(wait_for("REPORT task=http-v1")
                      ) == (1000, 700, 100, 200, 300, 1000)
        assert max(i for i, line in enumerate(history) if line.startswith("START ")) < min(
            i for i, line in enumerate(history) if line.startswith("REPORT "))

        command(center, "update v2")
        wait_for("RULE_READY A v2")
        wait_for("RULE_READY B v2")
        command(center, "run http-v2 A http 0 1000")
        baseline = counts(wait_for("REPORT task=http-v2"))
        assert baseline == (1000, 700, 100, 200, 600, 1000)
        assert all(
            process.poll() is None for process in processes), "process restarted or exited"

        command(center, "run migrated A http 0 1000")
        wait_for("PROGRESS task=migrated")
        command(center, "migrate migrated B")
        checkpoint = wait_for("CHECKPOINT task=migrated")
        assert 0 < counts(checkpoint)[0] < 1000
        resumed = wait_for("RESUME task=migrated node=B")
        assert counts(checkpoint) == counts(resumed)
        assert counts(wait_for("REPORT task=migrated node=B")) == baseline
        checkpoint_path = root / "runtime/checkpoints/migrated.checkpoint"
        assert checkpoint_path.is_file()
        assert (root / "runtime/A/migrated.checkpoint").is_file()

        command(center, "save runtime/state.txt")
        wait_for("SAVED runtime/state.txt")
        before = (root / "runtime/state.txt").read_text()
        command(center, "load runtime/state.txt")
        wait_for("LOADED runtime/state.txt objects=10")
        command(center, "save runtime/restored.txt")
        wait_for("SAVED runtime/restored.txt")
        after = (root / "runtime/restored.txt").read_text()
        # 心跳时间是在线状态，恢复时保留当前连接；其余任务和报告必须相同。
        assert [line for line in before.splitlines() if not line.startswith("2 ")] == [
            line for line in after.splitlines() if not line.startswith("2 ")]
        for node in ("A", "B"):
            assert (root / f"runtime/{node}/v2/http.so").read_bytes() == (
                build / "plugins/libhttp_rule_v2.so").read_bytes()

        command(center, "quit")
        for process in processes:
            assert process.wait(
                timeout=10) == 0, f"process {process.args} failed"
        reader.join(timeout=2)
        print("综合实验验证通过：双任务并发、规则在线更新、任务迁移、对象保存恢复。", flush=True)
    except BaseException:
        for path in root.glob("node-*.log"):
            print(f"{path.name}:\n{path.read_text()}", file=sys.stderr)
        raise
    finally:
        for process in processes:
            if process.poll() is None:
                process.terminate()
        for process in processes:
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait()
