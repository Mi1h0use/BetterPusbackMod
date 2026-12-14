#!/usr/bin/env python3
"""Run the real status_check -> main_intf path with no datarefs found yet."""

import os
from pathlib import Path
import re
import subprocess
import tempfile


repo = Path(__file__).resolve().parent.parent
source = (repo / "src/bp.c").read_text()


def function(name):
    match = re.search(
        r"^(?:static )?(?:void|bool_t)\n" + re.escape(name)
        + r"\([^)]*\) \{\n.*?^\}\n", source, re.MULTILINE | re.DOTALL
    )
    assert match is not None, name
    return match.group()


with tempfile.TemporaryDirectory(prefix="bpb-reload-status-") as temp:
    temp = Path(temp)
    (temp / "reload_status.inc").write_text("\n".join(
        function(name) for name in (
            "status_drs_find", "acf_is_airliner", "acf_on_gnd_stopped",
            "main_intf"
        )
    ))
    binary = temp / "reload-status-test"
    subprocess.run([
        os.environ.get("CC", "cc"), "-std=c99", "-Wall", "-Wextra", "-Werror",
        f"-I{temp}", str(repo / "tests/reload_status_test.c"), "-lm",
        "-o", str(binary)
    ], check=True)
    subprocess.run([str(binary)], check=True)
