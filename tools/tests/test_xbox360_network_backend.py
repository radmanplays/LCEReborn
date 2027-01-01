#!/usr/bin/env python3
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def main() -> int:
    socket = (ROOT / "source/net/NetSocket.cpp").read_text()
    manager = (ROOT / "source/net/CPlatformNetworkManagerLan.cpp").read_text()
    game_makefile = (ROOT / "source/platform/xbox360/game/Makefile").read_text()
    module_makefile = (ROOT / "source/platform/xbox360/modules_test/Makefile").read_text()
    oxdk_workflow = (ROOT / ".github/workflows/oxdk-xbox360.yml").read_text()

    assert "#elif LCE_PLATFORM_XBOX360\n#include <xtl.h>\n#include <winsockx.h>\n#include <xnet.h>" in socket
    assert "XNetStartup(&parameters)" in socket
    assert "XNET_STARTUP_BYPASS_SECURITY" in socket
    assert "WSAStartup(MAKEWORD(2, 2), &data)" in socket
    assert "XNetCleanup();" in socket
    assert "XNetGetTitleXnAddr(&titleAddress)" in socket
    assert "XNET_GET_XNADDR_STATIC | XNET_GET_XNADDR_DHCP | XNET_GET_XNADDR_PPPOE" in socket
    assert "XNetDnsLookup(host.c_str(), event, &result)" in socket
    assert "XNetDnsRelease(result)" in socket
    assert "WSACreateEvent()" in socket
    assert "const int kSoError = 0x1007;" in socket
    assert "#elif defined(_WIN32) && !LCE_PLATFORM_XBOX360" in socket
    assert "#if !LCE_PLATFORM_WIIU && !LCE_PLATFORM_XBOX360" in socket

    assert "#if LCE_PLATFORM_XBOX360\n    (void)onlineGame;\n    SetLocalGame(true);" in manager
    assert "return lcenet::LocalAddress(address);" in manager
    assert "const std::vector<lcenet::LanSession> sessions = m_scanner.Sessions();" in manager
    assert "lcenet::Startup();\n#if LCE_PLATFORM_XBOX360\n    m_scanner.Start();" in manager
    assert "#if !LCE_PLATFORM_XBOX360\n    else\n        m_scanner.Stop();" in manager
    assert "if (attributeCount != 0)" in manager
    game_manager = (ROOT / "source/game/network/CGameNetworkManager.cpp").read_text()
    assert "#if !LCE_PLATFORM_XBOX360\n    if (!gProfile->IsSignedInLive" in game_manager
    assert "XDK_LIBS ?= xapilib,xnet,d3d9,libcMT" in game_makefile
    assert "XDK_LIBS ?= xapilib,xnet,d3d9,libcMT" in module_makefile
    assert "../../../net/NetSocket.cpp" in module_makefile
    assert "XDK_LIBS=xapilib,xnet,d3d9,libcMT" in oxdk_workflow

    print("Xbox 360 direct-network source checks passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
