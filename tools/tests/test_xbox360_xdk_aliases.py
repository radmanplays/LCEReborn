#!/usr/bin/env python3
import importlib.util
from pathlib import Path
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location(
    "prepare_xdk_aliases", ROOT / "tools/xbox360/prepare_xdk_aliases.py"
)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class XdkAliasTests(unittest.TestCase):
    def test_adds_mixed_case_aliases(self) -> None:
        with tempfile.TemporaryDirectory() as temporary:
            sdk = Path(temporary)
            include = sdk / "include" / "xbox"
            include.mkdir(parents=True)
            (include / "d3d9.h").write_text("#include <PPCIntrinsics.h>\n")
            (include / "ppcintrinsics.h").write_text("#include <VectorIntrinsics.h>\n")
            (include / "vectorintrinsics.h").write_text("// empty\n")
            (sdk / "unused.h").write_text("#include <MissingHeader.h>\n")

            self.assertEqual(MODULE.add_aliases(sdk), 2)
            self.assertTrue((include / "PPCIntrinsics.h").is_symlink())
            self.assertTrue((include / "VectorIntrinsics.h").is_symlink())
            self.assertFalse((sdk / "MissingHeader.h").exists())
            self.assertEqual(MODULE.add_aliases(sdk), 0)


if __name__ == "__main__":
    unittest.main()
