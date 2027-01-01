#!/usr/bin/env python3
"""Tests for selecting only the pinned dependencies needed by a platform."""

import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
from unittest import mock


ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location("lce_build_deps", ROOT / "tools/build/deps.py")
DEPS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(DEPS)


class DependencySelectionTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="lce-deps-test-")
        self.addCleanup(self.temporary.cleanup)
        self.root = Path(self.temporary.name)
        self.pins_path = self.root / "deps.json"
        self.destination = self.root / "deps"
        self.cache = self.root / "cache"

        payload = b"selected dependency"
        file_hash = DEPS.tree_hash({"alpha.bin": payload})
        self.pins_path.write_text(json.dumps({
            "alpha": {
                "url": "https://example.invalid/alpha.bin",
                "kind": "file",
                "dest": "alpha",
                "tree_sha256": file_hash,
            },
            "wiiu_only": {
                "url": "https://example.invalid/wiiu.bin",
                "kind": "file",
                "dest": "wiiu",
                "tree_sha256": file_hash,
            },
        }))
        self.original_pins = DEPS.PINS
        DEPS.PINS = str(self.pins_path)
        self.addCleanup(setattr, DEPS, "PINS", self.original_pins)

    def test_only_fetches_requested_dependencies(self):
        payload = b"selected dependency"
        with mock.patch.object(DEPS, "download", return_value=payload) as download:
            selected = DEPS.fetch(self.destination, cache=self.cache, only=["alpha"])

        self.assertEqual(list(selected), ["alpha"])
        self.assertTrue((self.destination / "alpha/alpha.bin").is_file())
        self.assertFalse((self.destination / "wiiu").exists())
        download.assert_called_once()

    def test_unknown_dependency_name_is_rejected(self):
        with mock.patch.object(DEPS, "download") as download:
            with self.assertRaises(DEPS.DependencyError):
                DEPS.fetch(self.destination, cache=self.cache, only=["not-pinned"])
        download.assert_not_called()


if __name__ == "__main__":
    unittest.main()
