"""One shared Bookstore session. Use a separate data directory for each process."""
from pathlib import Path
import subprocess
import threading


class Bookstore:
    def __init__(self, executable, data_dir):
        folder = Path(data_dir).resolve()
        folder.mkdir(parents=True, exist_ok=True)
        self.lock = threading.Lock()
        self.process = subprocess.Popen(
            [str(Path(executable).resolve()), "--gui"],
            cwd=folder, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
            text=True, encoding="utf-8",
        )

    def execute(self, command):
        """Return output lines, preserving blank lines and ordinary Invalid responses."""
        if not command.isascii() or not command.isprintable() or not command.strip():
            raise ValueError("Expected one nonempty printable ASCII command")
        if command.split()[0] in ("quit", "exit"):
            raise ValueError("Use close() to end the session")

        # No other request may read this command's response.
        with self.lock:
            p = self.process
            if p is None or p.poll() is not None:
                raise RuntimeError("Bookstore is not running")
            try:
                p.stdin.write(command + "\n")
                p.stdin.flush()
                lines = []
                while True:
                    line = p.stdout.readline()
                    if line == "":
                        raise RuntimeError("Bookstore exited before the response marker")
                    if line == "__END__\n":
                        return lines
                    lines.append(line.removesuffix("\n"))
            except (OSError, UnicodeError) as error:
                self._shutdown()
                raise RuntimeError("Bookstore communication failed") from error

    def close(self):
        with self.lock:
            self._shutdown()

    def _shutdown(self):
        """Caller holds the lock. quit has no response marker."""
        p = self.process
        if p is None:
            return
        self.process = None
        try:
            p.communicate("quit\n" if p.poll() is None else None, timeout=10)
        except subprocess.TimeoutExpired as error:
            p.kill()
            p.communicate()
            raise RuntimeError("Forced shutdown: data may not have been saved") from error
        if p.returncode:
            raise RuntimeError(f"Bookstore exited with status {p.returncode}")

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()
