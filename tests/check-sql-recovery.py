"""Terminate an isolated app probe after periodic checkpointing, then restore it."""
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def main():
    executable = str(Path(sys.argv[1]).resolve())
    with tempfile.TemporaryDirectory(prefix="penthario-sql-recovery-") as temporary:
        directory = Path(temporary)
        with (directory / "writer.log").open("w", encoding="utf-8") as log:
            child = subprocess.Popen([executable, "--recovery-probe", temporary, "write"],
                                     stdout=log, stderr=subprocess.STDOUT)
            try:
                deadline = time.monotonic() + 25
                while not (directory / "ready").exists():
                    if child.poll() is not None:
                        raise AssertionError((directory / "writer.log").read_text(encoding="utf-8"))
                    if time.monotonic() > deadline:
                        raise AssertionError("Periodic application checkpoint did not appear")
                    time.sleep(.05)
                child.kill()  # Only this parent-owned fixture; bypass exit/save/destructors.
                child.wait(timeout=10)
            finally:
                if child.poll() is None:
                    child.kill()
                    child.wait(timeout=10)
        assert not (directory / "workspace.json").exists(), "Crash fixture unexpectedly saved normally"
        assert not (directory / "verified").exists()
        subprocess.run([executable, "--recovery-probe", temporary, "read"], check=True,
                       capture_output=True, text=True, timeout=20)
        assert (directory / "verified").read_text() == "restored without SQL execution"
    print("Periodic SQL checkpoint survives forced termination and restart")


if __name__ == "__main__":
    main()
