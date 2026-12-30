"""Run with python gui/test_pipe.py. All data lives in a temporary directory."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import tempfile
import unittest

from bookstore import Bookstore


class PipeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        build = tempfile.TemporaryDirectory()
        cls.addClassCleanup(build.cleanup)
        cls.exe = Path(build.name) / "bookstore.exe"
        src = Path(__file__).resolve().parents[1] / "src" / "main.cpp"
        subprocess.run(["g++", "-std=c++17", str(src), "-o", str(cls.exe)], check=True)

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = folder.name

    def test_responses(self):
        with Bookstore(self.exe, self.folder) as db:
            for command, expected in [
                ("show", ["Invalid"]), ("su root sjtu", []),
                ("show", [""]), ("show finance", ["+ 0.00 - 0.00"]),
                ("logout", []), ("show finance", ["Invalid"]),
            ]:
                self.assertEqual(db.execute(command), expected)

    def test_concurrent_requests(self):
        with Bookstore(self.exe, self.folder) as db:
            db.execute("su root sjtu")
            commands = ["show", "show finance", "unknown"] * 100
            with ThreadPoolExecutor(max_workers=8) as pool:
                results = list(pool.map(db.execute, commands))
            self.assertEqual(results, [[""], ["+ 0.00 - 0.00"], ["Invalid"]] * 100)

    def test_restart(self):
        with Bookstore(self.exe, self.folder) as db:
            self.assertEqual(db.execute("register alice test123 Alice"), [])
        db.close()
        with self.assertRaises(RuntimeError):
            db.execute("show")
        with Bookstore(self.exe, self.folder) as reopened:
            self.assertEqual(reopened.execute("su alice test123"), [])

    def test_invalid_input(self):
        with Bookstore(self.exe, self.folder) as db:
            for command in ["", "  ", "quit", " exit ", "show\nlogout", "show\rquit"]:
                with self.assertRaises(ValueError):
                    db.execute(command)
            self.assertEqual(db.execute("show"), ["Invalid"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
