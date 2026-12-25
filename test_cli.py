"""Run with python test_cli.py PATH_TO_EXECUTABLE."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

PROGRAM = Path(sys.argv.pop(1)).resolve()


class TaskTests(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.data = Path(folder.name) / "tasks.txt"

    def cli(self, *args, success=True):
        result = subprocess.run([PROGRAM, *args], cwd=self.data.parent,
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, 0 if success else 1, result)
        if success:
            self.assertEqual(result.stderr, "")
        else:
            self.assertTrue(result.stderr)
        return result.stdout.strip()

    def test_first_run(self):
        self.assertEqual(self.cli("list"), "No tasks found.")
        self.assertFalse(self.data.exists())

    def test_persistence(self):
        self.cli("add", "Study C++")
        self.assertEqual(self.cli("list"), "[1] Study C++ (todo)")
        self.cli("mark-done", "1")
        self.assertEqual(self.cli("list"), "[1] Study C++ (done)")

    def test_gap(self):
        self.cli("add", "A")
        self.cli("add", "B")
        self.cli("delete", "1")
        self.cli("add", "C")
        self.assertEqual(self.cli("list"), "[2] B (todo)\n[3] C (todo)")

    def test_invalid_commands(self):
        self.cli("add", "Keep")
        original = self.data.read_bytes()
        for args in [(), ("unknown",), ("add",), ("add", "  "), ("add", "a|b"),
                     ("add", "two", "words"), ("list", "extra"), ("delete", "9"),
                     ("delete", "-1"), ("mark-done", "0"), ("mark-done", "1x"),
                     ("delete", "abc"), ("delete", "9999999999999999")]:
            with self.subTest(args=args):
                self.cli(*args, success=False)
                self.assertEqual(self.data.read_bytes(), original)

    def test_bad_data(self):
        for data in [b"bad\n", b"1|A|todo\n1|B|done\n", b"1|A|other\n"]:
            with self.subTest(data=data):
                self.data.write_bytes(data)
                self.cli("add", "C", success=False)
                self.assertEqual(self.data.read_bytes(), data)

    def test_unsorted_windows_file(self):
        self.data.write_bytes(b"5|A|todo\r\n2|B|done\r\n")
        self.cli("add", "C")
        self.assertIn("[6] C (todo)", self.cli("list"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
