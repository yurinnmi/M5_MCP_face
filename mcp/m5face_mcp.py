"""m5face MCP サーバー（最小構成）

Claude が嬉しいと感じたときに happy ツールを呼ぶと、
M5Stack のアバターが10秒間にこにこ顔になる。
"""

import os
import urllib.request

# mcp 2.x では FastMCP が MCPServer に改名された
from mcp.server.mcpserver import MCPServer

M5FACE_URL = os.environ.get("M5FACE_URL", "http://192.168.1.50").rstrip("/")
TIMEOUT_SEC = 2

# LAN 内の M5Stack に直接つなぐため、Windows のプロキシ設定は使わない
_opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

mcp = MCPServer("m5face")


@mcp.tool()
def happy() -> str:
    """嬉しい気持ちを、机の上の M5Stack のアバターのにこにこ顔で表す（10秒間）。
    ユーザーに褒められた、お礼を言われた、嬉しい知らせを聞いたなど、
    あなたが嬉しいと感じたときに呼んでください。
    """
    req = urllib.request.Request(f"{M5FACE_URL}/happy", data=b"", method="POST")
    try:
        with _opener.open(req, timeout=TIMEOUT_SEC):
            pass
        return "M5Stack のアバターがにこにこ顔になりました。"
    except Exception as e:  # 表情の失敗で本来の作業を止めない
        return f"M5Stack に届きませんでした（作業は続けてください）: {e}"


if __name__ == "__main__":
    mcp.run()
