"""
Configure VS Code IntelliSense for Verilator C++ testbenches.

Generates separate DUT models and compile_commands.json to resolve
header paths and prevent mismatched Vdut.h errors.

Run manually this file mannually from tb/

Only rerun when testbenches, RTL module interfaces, or toolchain
configurations change. Not required for normal builds or tests.

The is tool was developed with AI assistance (OpenAI GPT-6.1 Sol).
"""

import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess


def main():
    root = Path(__file__).resolve().parent.parent
    gtest_flags = os.environ.get("GTEST_CFLAGS", "")
    if not gtest_flags and shutil.which("pkg-config"):
        result = subprocess.run(
            ["pkg-config", "--cflags", "gtest"],
            stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True,
        )
        if result.returncode == 0:
            gtest_flags = result.stdout.strip()

    entries = []
    for source in sorted((root / "tb/tests").glob("*.cpp")):
        module = source.stem[:-3] if source.stem.endswith("_tb") else source.stem

        if source.name in {"verify.cpp", "f1_tb.cpp", "pdf_tb.cpp", "pipe_tb.cpp"}:
            module = "top"
        else:
            module = module.split("-")[0]
        
        build_dir = root / "tb/build/intellisense" / module
        build_dir.mkdir(parents=True, exist_ok=True)

        subprocess.run(
            [
                "verilator", "-Wall", "-Wno-fatal", "--trace", "--cc",
                str(root / "rtl" / f"{module}.sv"), "--exe", str(source),
                "-y", str(root / "rtl"), "--prefix", "Vdut",
                "--Mdir", str(build_dir), "-CFLAGS",
                f"-std=c++17 {gtest_flags} -DTB_FULL_RV32I=1 -DTB_WAIT=0ULL -DTB_PIPELINED=1 -DTB_ENABLE_CACHE=1",
            ],
            check=True,
        )

        result = subprocess.run(
            [
                "make", "--no-print-directory", "-n", "-B", "-C", str(build_dir),
                "-f", "Vdut.mk", "OBJCACHE=", f"{source.stem}.o",
            ],
            check=True, stdout=subprocess.PIPE, text=True,
        )
        for line in result.stdout.splitlines():
            arguments = shlex.split(line)
            if "-c" in arguments and str(source) in arguments:
                arguments[0] = shutil.which(arguments[0]) or arguments[0]
                break
        else:
            raise RuntimeError(f"No compile command found for {source}")

        files = [source]
        if source.name == "f1_tb.cpp":
            files.extend(sorted((source.parent / "vbuddy").glob("*_vbuddy.cpp")))
        if source.name == "verify.cpp":
            files += [source.parent / "base_testbench.h", source.parent / "testbench.h"]
        for file in files:
            command = arguments.copy()
            command[command.index(str(source))] = str(file)
            if file.suffix == ".h":
                command[1:1] = ["-x", "c++"]
            entries.append({"directory": str(build_dir), "file": str(file), "arguments": command})

    database = root / "compile_commands.json"
    temporary = database.with_suffix(".tmp")
    temporary.write_text(json.dumps(entries, indent=2) + "\n")
    temporary.replace(database)
    print(f"IntelliSense configured: {database}")


if __name__ == "__main__":
    main()
