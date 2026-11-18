# m5face 作業記録・ハマりどころ

最小構成（Claude が嬉しいと感じたら M5Stack が10秒にこにこ顔になる）を作ったときの記録。
仕様書：`C:\Working\新技術調査\MCP\m5face_spec.md`（15章が最小構成）

## 作業の流れ（2026-11-18）

| # | 作業 | 結果 |
|---|---|---|
| 1 | 仕様書（v0.1）をレビュー | 実現可能。Windows 向けの記述・許可ダイアログ・mDNS・Content-Type などを修正して v0.2 に |
| 2 | 最小構成を決める | MCP ツール `happy` 1つ、M5Stack は `/happy` 1つ。フック・状態管理・日本語フォントは省略 |
| 3 | ファームウェア・MCP サーバーを作成 | `C:\m5face` に配置（日本語を含むパスは避けた） |
| 4 | ファームウェアをビルド | 1回目で PlatformIO が壊れる（ハマりどころ1）→ 復旧してプラットフォームを固定し成功 |
| 5 | MCP サーバーを単体テスト | `FastMCP` が見つからない（ハマりどころ2）→ `MCPServer` に修正して成功 |
| 6 | M5Stack に書き込み、ブラウザで `/happy` を確認 | 成功。背景をピンクにする変更、IP 表示を5秒にする変更を加えた |
| 7 | Claude Code に登録 | `--env` の位置でエラー（ハマりどころ3）→ 修正して `Connected` |
| 8 | 同じセッションで「ありがとう」 | 反応なし（ハマりどころ4） |
| 9 | 新しいセッションで「ありがとう」 | 反応なし（ハマりどころ5）→ `CLAUDE.md` を追加 |
| 10 | もう一度、新しいセッションで確認 | **成功** |

## ハマりどころ

### 1. PlatformIO のプラットフォームを固定しないと、PlatformIO 本体が壊れる

- **症状：** `pio run` が `Error: Failed to install Python dependencies into penv` で失敗。以後 `pio` 自体が `ModuleNotFoundError: No module named 'urllib3'` で起動しなくなった。
- **原因：** `platform = espressif32` とバージョンを指定しなかったため、PC に入っていた中で最も新しい pioarduino 版（55.x、開発版）が選ばれた。このプラットフォームはビルドのたびに PlatformIO 本体の Python 環境（`%USERPROFILE%\.platformio\penv`）に依存パッケージを入れ直そうとし（`builder/penv_setup.py`）、その途中で失敗して `urllib3`・`certifi`・`anyio`・`uvicorn` が消えた状態になった。
- **対処：**
  - 消えたパッケージを入れ直す：`%USERPROFILE%\.platformio\penv\Scripts\python.exe -m pip install urllib3 certifi anyio uvicorn`。そのあと `pip check` で `No broken requirements found.` を確認。
  - `platformio.ini` でプラットフォームを固定：`platform = platformio/espressif32@6.13.0`
- **教訓：** `platform` は必ずバージョンを付けて書く。

### 2. MCP SDK 2.x では `FastMCP` が `MCPServer` に改名されている

- **症状：** `ModuleNotFoundError: No module named 'mcp.server.fastmcp'`
- **原因：** `pip install mcp` で 2.x（2.3.0）が入った。2.x では `FastMCP` が `MCPServer` に改名された。
- **対処：** `from mcp.server.mcpserver import MCPServer` に書き換える。デコレーター（`@mcp.tool()`）と `mcp.run()` は同じ書き方で動いた。
- **補足：** クライアント側の `CallToolResult.isError` も `is_error` に変わっている。ネット上の記事や例は 1.x のものが多いので注意。

### 3. `claude mcp add` は、サーバー名を `--env` より前に書く

- **症状：** `Invalid environment variable format: m5face, environment variables should be added as: -e KEY1=value1 -e KEY2=value2`
- **原因：** `--env` は値を複数受け取るため、すぐ後ろに書いたサーバー名まで環境変数として読まれた。
- **対処：**
  ```
  claude mcp add --transport stdio --scope user m5face --env M5FACE_URL=http://<IP> -- <python> <script>
  ```

### 4. MCP サーバーを登録しても、開いているセッションには反映されない

- **症状：** 登録後、同じセッションで「ありがとう」と送っても反応しない。
- **原因：** MCP サーバー・フック・`CLAUDE.md` は、セッションの開始時に読み込まれる。
- **対処：** 登録や設定を変えたら、Claude Code を新しく起動して試す。

### 5. MCP ツールの説明文が Claude に届かないことがある（遅延読み込み）

- **症状：** 新しいセッションで「ありがとう」と送っても `happy` が呼ばれない。PC から MCP サーバー経由で送ると M5Stack には届く。
- **原因：** デスクトップアプリの Code タブのように MCP ツールが多い環境では、Claude Code はツールの定義を最初から全部は読み込まず、ツール名だけを渡す（ツール検索）。そのため「嬉しいと感じたときに呼んで」という説明文が Claude に届かず、`mcp__m5face__happy` という名前だけでは使いどころがわからない。
- **調べ方：** `%USERPROFILE%\.claude\projects\<フォルダ>\<セッションID>.jsonl` を見ると、`deferred_tools_delta` に `mcp__m5face__happy` が入っており、呼び出しの記録がなかった。
- **対処：** `CLAUDE.md` に使い方を書く（毎回必ず読み込まれる）。「読み込まれていなければ ToolSearch で `select:mcp__m5face__happy` を読み込む」ことも書いておく。
- **教訓：** MCP ツールを Claude に自発的に使わせたいときは、ツールの説明文だけに頼らず `CLAUDE.md` にも書く。

### 6. その他の注意

- **PATH 上の `python`：** この PC では Zephyr 用の仮想環境の `python` が先に見つかる。MCP サーバーは専用の仮想環境（`C:\m5face\mcp\.venv`）の `python.exe` をフルパスで指定した。
- **プロキシ：** Python の `urllib` は Windows のプロキシ設定を自動で使う。LAN 内の M5Stack に送るときにプロキシを経由しないよう、`ProxyHandler({})` で無効にした。
- **PowerShell の `curl`：** PowerShell 5.1 では `curl` が `Invoke-WebRequest` の別名。`Invoke-RestMethod` を使うか、`curl.exe` と明記する。
- **コマンドプロンプトでも可：** `claude mcp add` はコマンドプロンプトからでも実行できる。
- **許可ダイアログ：** `happy` の初回呼び出しで許可を求められる。「常に許可」を選ぶか、`settings.json` の `permissions.allow` に `mcp__m5face__happy` を入れる。
- **ユーザー用 `CLAUDE.md` の影響範囲：** `%USERPROFILE%\.claude\CLAUDE.md` は m5face と関係のないセッションにも読み込まれる。気になる場合はデモ用フォルダの `CLAUDE.md` に移す。

## 次のステップ（仕様書の本体）

- `happy` を `react`（emotion 4種 + 吹き出し）に広げる
- フック（`PreToolUse` / `Stop`）で「作業中」「完了」を出す
- 日本語フォント（パーティション変更が必要な見込み）
