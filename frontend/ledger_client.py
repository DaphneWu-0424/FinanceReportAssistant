import subprocess
import threading
from dataclasses import dataclass
from typing import Optional

@dataclass
class RpcConfig:
    exe_path: str = r".\build\cpp_core\finance_app.exe"
    workdir: str = "."          # project root (so ./data works)
    encoding: str = "utf-8"

class LedgerClient:
    """
    Keeps a persistent --rpc process:
      - write one line command to stdin
      - read one line JSON from stdout
    Thread-safe via a lock (Streamlit can re-run).
    """

    def __init__(self, cfg: RpcConfig):
        self.cfg = cfg
        self._proc: Optional[subprocess.Popen] = None
        self._lock = threading.Lock()

    def start(self) -> None:
        if self._proc and self._proc.poll() is None:
            return

        self._proc = subprocess.Popen(
            [self.cfg.exe_path, "--rpc"],
            cwd=self.cfg.workdir,
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,  # keep, in case you want to debug later
            text=True,
            encoding=self.cfg.encoding,
            bufsize=1,               # line-buffer
        )

        def _drain_err(p):
            if not p.stderr:
                return
            for line in p.stderr:
                print("[cpp]", line.rstrip())  # 先打印出来定位

        threading.Thread(target=_drain_err, args=(self._proc,), daemon=True).start()

    def close(self) -> None:
        if not self._proc:
            return
        try:
            if self._proc.stdin:
                self._proc.stdin.close()
        except Exception:
            pass
        try:
            self._proc.terminate()
        except Exception:
            pass
        self._proc = None

    def request(self, line: str, timeout_sec: float = 3.0) -> str:
        """
        Sends a single-line request, returns a single-line response.
        """
        self.start()
        assert self._proc is not None
        assert self._proc.stdin is not None
        assert self._proc.stdout is not None

        # Ensure one line
        line = line.strip("\r\n")

        with self._lock:
            self._proc.stdin.write(line + "\n")
            self._proc.stdin.flush()

            # Read one response line
            resp = self._proc.stdout.readline()
            if resp == "":
                # process likely exited
                raise RuntimeError("RPC process closed unexpectedly.")
            return resp.strip("\r\n")