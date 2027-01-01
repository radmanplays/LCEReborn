#!/usr/bin/env python3
"""Host tests for the Xbox 360 source-plan preflight and staging tool."""

import contextlib
import importlib.util
import io
import os
from pathlib import Path
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[2]


def load_builder():
    path = ROOT / "tools/xbox360/game_build.py"
    spec = importlib.util.spec_from_file_location("xbox360_game_build", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


BUILDER = load_builder()


class GameBuildTest(unittest.TestCase):
    def setUp(self):
        self.temporary = tempfile.TemporaryDirectory(prefix="lce-xbox360-plan-")
        self.addCleanup(self.temporary.cleanup)
        self.repo = Path(self.temporary.name)
        for required in BUILDER.REQUIRED_PLATFORM_FILES:
            self.write(required, "")
        for vendor in BUILDER.VENDOR_SOURCES:
            self.write("source/" + vendor, "")
        self.write("source/game/Example.cpp", "")
        self.write("source/net/NetLink.cpp", "")
        self.write("source/platform/xbox360/System.cpp", "")
        self.write("source/platform/xbox360/game/Makefile", "# test makefile\n")
        self.third_party = self.repo / "build/third_party"
        for directory in BUILDER.THIRD_PARTY_DIRS:
            (self.third_party / directory).mkdir(parents=True, exist_ok=True)
        self.sources = self.repo / "sources.txt"
        BUILDER.write_source_list(self.repo, self.sources)

    def write(self, relative, content):
        path = self.repo / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content)
        return path

    def run_preflight(self):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            code = BUILDER.preflight(self.repo, self.sources, self.third_party)
        return code, output.getvalue()

    def test_xbox_entrypoint_supports_clean_exit(self):
        app_source = (ROOT / "source/game/core/CConsoleMinecraftApp.cpp").read_text()
        exit_body = app_source.split("void CConsoleMinecraftApp::ExitGame()", 1)[1].split("\\n}", 1)[0]
        self.assertIn("#elif LCE_PLATFORM_XBOX360", exit_body)
        self.assertIn("ShutdownAndExit();", exit_body)

    def test_xbox_identity_uses_offline_profiles_not_live_signin(self):
        app = (ROOT / "source/game/core/CMinecraftApp.cpp").read_text()
        header = (ROOT / "source/game/core/CMinecraftApp.hpp").read_text()
        self.assertIn("LCE_SIGNIN_INFO mSignInInfo[4]", header)
        self.assertTrue((ROOT / "source/vendor/_XUSER_SIGNIN_INFO.hpp").is_file())
        self.assertIn("struct LCE_SIGNIN_INFO : PlayerUID", (ROOT / "source/vendor/_XUSER_SIGNIN_INFO.hpp").read_text())
        self.assertIn("#if LCE_PLATFORM_XBOX360", app)
        self.assertIn("gProfile->GetXUID(pad, &localUID, false)", app)
        self.assertIn("#if !LCE_PLATFORM_XBOX360", app)
        live_setter = app.split("void CMinecraftApp::SetLiveLinkRequired", 1)[1].split("\\n}", 1)[0]
        self.assertIn("mLiveLinkRequired = false;", live_setter)
        self.assertIn("if (!network.IsInSession())", app)
        self.assertIn("#if !LCE_PLATFORM_XBOX360\\n                    if (app->GetLiveLinkRequired()", app)

    def test_list_includes_all_source_trees(self):
        sources = BUILDER.read_source_list(self.sources)
        self.assertIn("source/game/Example.cpp", sources)
        self.assertIn("source/net/NetLink.cpp", sources)
        self.assertIn("source/vendor/_Polygon.cpp", sources)
        self.assertIn("source/platform/xbox360/Main.cpp", sources)
        self.assertIn("source/platform/xbox360/System.cpp", sources)
        self.assertEqual(len(sources), len(set(sources)))

    def test_preflight_passes_for_complete_fixture(self):
        code, output = self.run_preflight()
        self.assertEqual(code, 0, output)
        self.assertIn("Xbox 360 game preflight passed.", output)

    def test_preflight_reports_missing_platform_module(self):
        (self.repo / "source/platform/xbox360/Renderer.hpp").unlink()
        code, output = self.run_preflight()
        self.assertEqual(code, 1)
        self.assertIn("Missing Xbox platform module: source/platform/xbox360/Renderer.hpp", output)

    def test_preflight_reports_missing_third_party_directory(self):
        (self.third_party / "rapidxml").rmdir()
        code, output = self.run_preflight()
        self.assertEqual(code, 1)
        self.assertIn("Missing Xbox third-party directory", output)

    def test_preflight_reports_forbidden_platform_include(self):
        self.write("source/game/Example.cpp", '#include "platform/pc/PcLiveBridge.hpp"\n')
        code, output = self.run_preflight()
        self.assertEqual(code, 1)
        self.assertIn("Forbidden platform include in source/game/Example.cpp:1", output)

    def test_preflight_follows_local_includes(self):
        self.write("source/game/Example.cpp", '#include "game/Shared.hpp"\n')
        self.write("source/game/Shared.hpp", '#include "platform/wiiu/UIComponent_WiiUDRC.hpp"\n')
        code, output = self.run_preflight()
        self.assertEqual(code, 1)
        self.assertIn("Forbidden platform include in source/game/Shared.hpp:1", output)

    def test_stage_links_sources_and_writes_makefile(self):
        destination = self.repo / "stage"
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            self.assertEqual(BUILDER.stage(self.repo, self.sources, destination), 0)
        self.assertTrue((destination / ".xbox360-game-stage").is_file())
        self.assertEqual((destination / "Makefile").read_text(), "# test makefile\n")
        self.assertIn("source/game/Example.cpp", (destination / "game-sources.mk").read_text())
        staged = destination / "source/game/Example.cpp"
        self.assertTrue(os.path.islink(staged))
        self.assertEqual(staged.resolve(), (self.repo / "source/game/Example.cpp").resolve())
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(BUILDER.stage(self.repo, self.sources, destination), 0)

    def test_stage_refuses_existing_non_stage_directory(self):
        destination = self.repo / "not-a-stage"
        destination.mkdir()
        (destination / "keep.txt").write_text("keep\n")
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(BUILDER.stage(self.repo, self.sources, destination), 1)
        self.assertTrue((destination / "keep.txt").is_file())

    def test_stage_rejects_source_outside_allowed_trees(self):
        outside = self.write("outside/Evil.cpp", "")
        self.assertTrue(outside.is_file())
        bad_sources = self.repo / "bad-sources.txt"
        bad_sources.write_text("outside/Evil.cpp\n")
        with contextlib.redirect_stderr(io.StringIO()):
            self.assertEqual(BUILDER.stage(self.repo, bad_sources, self.repo / "stage-bad"), 1)


if __name__ == "__main__":
    unittest.main()
