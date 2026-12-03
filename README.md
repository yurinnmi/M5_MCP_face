# MCP M5Stackデモ

## 概要

Claude Code が「嬉しい」と感じたときに、M5Stack のアバターが10秒間にこにこ顔になる。

※ここでいう「嬉しい」は、AIが人間と同じように感情を持っているという意味ではなく、会話の文脈から嬉しさを表現する場面だと判断する、という意味です。

```
Claude Code ──(stdio)── mcp/m5face_mcp.py ──HTTP POST /happy──▶ M5Stack
                         （happy ツール）                        10秒 Happy → Neutral
```

## 構成

| パス | 内容 |
|---|---|
| `firmware/` | M5Stack Core 用 PlatformIO プロジェクト |
| `firmware/src/secrets.h` | Wi-Fi 情報（Git 管理外。`secrets.h.example` をコピーして作る） |
| `mcp/m5face_mcp.py` | MCP サーバー（`happy` ツール 1つ） |
| `mcp/.venv/` | MCP サーバー用の Python 仮想環境（`mcp` パッケージ 2.x） |

## セットアップ

### 1. ファームウェア

1. `firmware/src/secrets.h` の `WIFI_SSID` / `WIFI_PASSWORD` を書き換える（**2.4GHz 帯**の SSID）。
2. M5Stack を USB で接続し、書き込む。

   ```powershell
   & "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -d C:\m5face\firmware -t upload
   ```

   COM ポートが見つからない場合は、CP210x または CH9102 の USB ドライバを入れる。
3. 起動すると IP アドレスが10秒表示され、その後アバター（Neutral）になる。IP アドレスはルーターの DHCP 予約で固定しておく。
4. 動作確認（ブラウザで `http://<IP>/happy` を開いても可）。

   ```powershell
   Invoke-RestMethod -Method Post http://<IP>/happy
   ```

   10秒にこにこ顔になり、Neutral に戻れば OK。

### 2. MCP サーバーを Claude Code に登録

MCP サーバー用の仮想環境を作り、`mcp` パッケージ（2.x）を入れる（初回のみ）。

```powershell
py -3.12 -m venv C:\m5face\mcp\.venv
C:\m5face\mcp\.venv\Scripts\python.exe -m pip install mcp
```

`<IP>` を M5Stack の IP アドレスに置き換えて登録する。

```powershell
claude mcp add --transport stdio --scope user m5face --env M5FACE_URL=http://<IP> -- C:/m5face/mcp/.venv/Scripts/python.exe C:/m5face/mcp/m5face_mcp.py
```

> サーバー名（`m5face`）は `--env` より前に書く。`--env` は値を複数受け取るため、後ろに書くとサーバー名まで環境変数として読まれ、`Invalid environment variable format` になる。

登録できたかは `claude mcp list` で確認する（`m5face` が `Connected` になれば OK）。

登録したら、**Claude Code を新しく起動する**（新しいセッションを始める）。MCP サーバーはセッションの開始時に読み込まれるため、登録より前から開いているセッションでは `happy` ツールが使えない。

新しいセッションで `/mcp` を実行し、`m5face` が接続済みになっていることを確認する。

### 3. CLAUDE.md に指示を書く（必須）

`CLAUDE.md.example` の内容を、ユーザー用の `%USERPROFILE%\.claude\CLAUDE.md` に書く（ファイルがなければ作る。すでにあれば末尾に追記する）。デモ用フォルダだけで使いたい場合は、そのフォルダの `CLAUDE.md` に書く。

**必須な理由：** Claude Code（特にプラグインの多いデスクトップアプリの Code タブ）では、MCP ツールが「遅延読み込み」になり、Claude にはツール名（`mcp__m5face__happy`）しか渡らない。説明文（「嬉しいと感じたときに呼んで」）が届かないため、指示がないと Claude は `happy` を呼ばない。`CLAUDE.md` は毎回必ず読み込まれるので、ここで使い方を伝える。

書いたら、**新しいセッションで**試す（`CLAUDE.md` もセッション開始時に読み込まれる）。

### 4. 許可ダイアログを出さないようにする（任意）

初回の `happy` 呼び出しで許可ダイアログが出る。デモで止めたくない場合は、`%USERPROFILE%\.claude\settings.json` に追加する。

```json
{
  "permissions": {
    "allow": ["mcp__m5face__happy"]
  }
}
```

## 使える場所

| 使う場所 | 動くか | 理由 |
|---|---|---|
| Claude Code | ✓ 動く | セットアップ手順 2 で登録 |
| Claude デスクトップアプリの Chat | ✓ 動く（別途登録が必要） | PC 上の MCP サーバー（stdio）を使えるため。手順は下記 |
| ブラウザ版・スマホ版の claude.ai | ✗ そのままでは動かない | インターネット上にある MCP サーバー（リモートコネクタ）しか使えず、LAN 内の M5Stack に届かないため |

### デスクトップアプリの Chat で使う方法

Python スクリプトは Claude Code と同じものを使う。登録先だけが違う。

1. デスクトップアプリの「設定」→「開発者」→「設定を編集」で `claude_desktop_config.json` を開く。
2. 次の内容を追加する（`M5FACE_URL` は M5Stack の IP アドレスに合わせる）。

   ```json
   {
     "mcpServers": {
       "m5face": {
         "command": "C:/m5face/mcp/.venv/Scripts/python.exe",
         "args": ["C:/m5face/mcp/m5face_mcp.py"],
         "env": { "M5FACE_URL": "http://<IP>" }
       }
     }
   }
   ```

   すでに `mcpServers` がある場合は、その中に `"m5face": { ... }` を追加する。
3. デスクトップアプリを**完全に終了してから**起動し直す。ウィンドウを閉じるだけでは不十分なので、タスクトレイのアイコンから終了する。
4. Chat で「ありがとう、助かった！」などと送る。初回は許可を求められるので「常に許可」を選ぶ。

**Chat で使うときの違い**

- Chat にはフックの仕組みがないため、仕様書にある「作業中」「完了」の表示は使えない。最小構成（`happy` だけ）なら影響はない。
- Claude Code の登録（`claude mcp add`）とデスクトップアプリの登録（`claude_desktop_config.json`）は別物なので、両方で使うときはそれぞれに登録する。

## 試し方

登録後に起動した Claude Code のセッションで「ありがとう、助かった！」などと送ると、Claude が `happy` ツールを呼び、M5Stack が10秒にこにこ顔になる。
呼ぶかどうかは、`CLAUDE.md` の指示（とツールの説明文）をもとに Claude が判断する。

### 顔が変わらないとき

1. ブラウザで `http://<IP>/happy` を開いて顔が変わるか → 変わらなければ M5Stack 側か LAN の問題。
2. `claude mcp list` で `m5face` が `Connected` か → でなければ登録の問題。
3. Claude Code の画面に `happy` の呼び出しが表示されたか → 表示されていなければ、Claude が呼んでいない。`CLAUDE.md` に指示があるか、新しいセッションで試しているかを確認する。

## 注意

- PlatformIO の `platform` は `platformio/espressif32@6.13.0` に固定している。バージョン未指定だと、PC に入っている pioarduino 版が選ばれ、PlatformIO 本体の Python 環境を書き換えようとする。
- M5Stack の電源が切れていても、`happy` はエラーにならず「届きませんでした」と返すだけなので、Claude Code の作業は止まらない。
- 認証なしの HTTP なので、信頼できる LAN 内でのみ使う。

## ライセンス

[MIT License](LICENSE)

使用しているライブラリ（M5Unified、M5GFX、M5Stack-Avatar、MCP Python SDK など）は、それぞれのライセンスに従う。
