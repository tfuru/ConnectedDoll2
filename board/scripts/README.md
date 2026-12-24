# 基板・回路設計支援スクリプト (`board/scripts/`)

## JLCPCB 部品ライブラリ検索・PCB/PCBA 支援 CLI (`jlcpcb.py`)

`https://jlcpcb.com/parts` と同じ JLCPCB 部品ライブラリ（在庫品＋事前調達・在庫 0 登録品）をリアルタイム検索し、**PCB 設計（電気仕様・EasyEDA フットプリント／ピン配列／3D モデル・データシート PDF 保存）** と **JLCPCB PCBA 発注（SMT/THT 判定・DNP/手はんだ除外・ロス予備数＆MOQ 込みの概算コスト試算・公式 4 列 BOM CSV 出力）** まで一貫して支援する Python CLI ツールです。  
**Python 3 標準ライブラリのみ** で動作するため、`pip install` や API キー（`.env`）は不要です。

- **プライマリ API**：JLCPCB リアルタイム SMT 部品 API（`https://jlcpcb.com/parts` 標準互換：在庫品・事前調達品・サーバー側パッケージ／メーカー絞込・Basic / Preferred / Extended 区分・電気パラメータ `attributes`・ロス予備数 `lossNumber`・MOQ・数量別単価・事前確保可能数・`jlcpcb.com/partdetail/...` 直リンク・データシート PDF＋ミラー URL）
- **フォールバック／補助 API**：`jlcsearch.tscircuit.com` オープン JSON API（自動フォールバックおよび EasyEDA シンボル／フットプリント／3D モデル／ピン一覧取得）
- **EasyEDA Pro キャッシュ非破壊共存**：`board/circuit/parts_cache.json` の既存 `libraryUuid` および各部品の EasyEDA Pro 用 `uuid` / `name` / `role` を破壊せず保持したまま、JLCPCB メタデータをマージ保存します。

---

### クイックスタート

リポジトリルート（`ConnectedDoll2/`）からそのまま実行できます。

```bash
# 1. jlcpcb.com/parts 互換の標準検索（在庫品＋事前調達／在庫0登録品もヒット・search 省略可）
./board/scripts/jlcpcb.py "XIAO ESP32C3"
./board/scripts/jlcpcb.py "WS2812B" --smt-only --in-stock

# 2. Economic PCBA 向けの SMT 自動実装限定・Basic Part 限定・サーバー側絞込
./board/scripts/jlcpcb.py "10k 0603" --basic --smt-only
./board/scripts/jlcpcb.py "100nF" --package 0603 --basic --in-stock --sort stock
./board/scripts/jlcpcb.py "74AHCT1G125" --package SOT-353 --smt-only --in-stock --sort stock
./board/scripts/jlcpcb.py "XIAO" --brand Seeed --scope all

# 3. 単一部品の電気仕様・PCBA 条件（ロス数/MOQ/SMT判定）・EasyEDA 設計情報・PDF 保存
./board/scripts/jlcpcb.py info C52145699 --easyeda
./board/scripts/jlcpcb.py info C52145699 --download-datasheet

# 4. PCBA 部品費・拡張手数料 ($3/種) の概算見積 ＆ JLCPCB 発注用 4 列 BOM CSV 出力
#    ※ 手はんだ／モジュール部品 (XIAO ESP32C3, DC-005, PH/NFCピンヘッダ等) は --smt-only や --exclude で除外可能
./board/scripts/jlcpcb.py bom --qty 5 U2:C52145699 R4:C23138 C3,C4:C14663 SW1:C79174 --smt-only --easyeda --csv board/circuit/bom_jlcpcb.csv
./board/scripts/jlcpcb.py bom --qty 5 --from-cache --smt-only --exclude C19189385 C16214 C131337 C27985153

# 5. 複数品番 / 仕様書 (board/circuit/README.md) からの一括在庫チェック
./board/scripts/jlcpcb.py stock C52145699 C14663 C79174
./board/scripts/jlcpcb.py stock --from-readme --table-only

# 6. AGENTS.md 準拠のローカル部品キャッシュ (board/circuit/parts_cache.json) 管理（Pro UUID 非破壊マージ）
./board/scripts/jlcpcb.py cache list
./board/scripts/jlcpcb.py cache save C52145699 C79174
./board/scripts/jlcpcb.py cache save --all
./board/scripts/jlcpcb.py cache save --from-readme --table-only
./board/scripts/jlcpcb.py cache rm C52145699
```

---

### サブコマンド・主要オプション一覧

| コマンド | 用途 | 主なオプション |
| :--- | :--- | :--- |
| **`search <query>`**<br>（コマンド名省略可） | キーワード・型番・LCSC 品番で検索（既定で `jlcpcb.com/parts` 互換） | `--scope <all\|in-stock\|presale>`（既定 `all`）、`--all-stock`（`--scope all` の別名）、`--in-stock`、`--basic`（Basic Part 限定）、`--no-fee`（Basic/Preferred＝拡張手数料 `$0` 限定）、`--smt-only`（SMT 自動実装品のみ）、`--min-stock N`、`--package <PKG>`、`--brand <BRAND>`、`--sort <relevance\|stock\|price>`、`--limit N`、`--page N`、`--backend <auto\|jlcpcb\|jlcsearch>`、`--json`、`--md` |
| **`info <C番号>`** | 電気仕様パラメータ表・PCBA 条件（MOQ/ロス数/SMT/THT/RoHS）・JLCPCB 詳細 URL・データシート表示 | `--easyeda`（シンボル接頭辞・フットプリント・3D モデル名・ピン数／ピン一覧・Std 版 UUID）、`--download-datasheet [DIR]`（PDF 保存・既定 `board/circuit/datasheets/`・`.gitignore` 対象）、`--backend <auto\|jlcpcb\|jlcsearch>`、`--json` |
| **`bom [Desig:C番号 \| C番号:数量 \| C番号...]`** | 基板枚数指定での PCBA 概算コスト試算（`max(要数+ロス, MOQ)×単価 + 拡張手数料`）＆公式 4 列 BOM CSV 出力 | `--qty N`（基板枚数、既定 `5`）、`--csv <PATH>`（`Comment,Designator,Footprint,JLCPCB Part #` 出力）、`--easyeda`（Footprint 列へ EasyEDA 名を反映）、`--smt-only`（THT/Plugin・Pre-order を自動除外）、`--exclude <C番号...>`（手はんだ・DNP 部品を明示除外）、`--from-cache`、`--cache-file <PATH>`（既定 `board/circuit/parts_cache.json`）、`--backend <auto\|jlcpcb\|jlcsearch>`、`--json`、`--md` |
| **`stock [C番号...]`** | 複数品番または仕様書内 LCSC 品番の一括在庫・実装方式確認 | `--from-readme [PATH]`（既定：`board/circuit/README.md`）、`--table-only`（コードブロック外の Markdown 部品表のみから抽出）、`--min-stock N`（低在庫警告閾値、既定 `100`）、`--backend <auto\|jlcpcb\|jlcsearch>`、`--json`、`--md` |
| **`cache <save\|list\|rm>`** | `board/circuit/parts_cache.json` の保存・一覧・削除（既存 EasyEDA Pro 用 `libraryUuid` / `uuid` / `name` / `role` を非破壊保持） | `--all`（`save` 時：既存登録品番をすべて最新化）、`--from-readme [PATH]`、`--table-only`、`--cache-file <PATH>`、`--backend <auto\|jlcpcb\|jlcsearch>`、`--json`（`list` 時） |

---

### EasyEDA Pro / JLCPCB PCBA ワークフロー（`AGENTS.md`）との連携

1. `./board/scripts/jlcpcb.py stock --from-readme --table-only` で `board/circuit/README.md` の BOM 表に載っている全部品の在庫・区分・実装方式を一括確認します。
2. 在庫切れ／低在庫が見つかったら `./board/scripts/jlcpcb.py "<部品名>" --basic --smt-only --in-stock`（該当なしの場合は `--no-fee` または `--smt-only --in-stock`）で代替候補を検索します。
3. `./board/scripts/jlcpcb.py info <C番号> --easyeda --download-datasheet` で電気定格（`attributes`）・フットプリント／ピン配列／3D モデル・PDF データシートを確認します。
   - **※EasyEDA Pro での部品配置**：`--easyeda` が表示する UUID は EasyEDA Standard 形式のため、EasyEDA Pro API（`eda.lib_Device.getByLcscIds()` / `eda.lib_Device.search()`）では **LCSC 品番（`Cxxxxx`）** をキーに検索してください。
4. `./board/scripts/jlcpcb.py cache save <C番号>` で `board/circuit/parts_cache.json` へ JLCPCB メタデータを保存します（既存の EasyEDA Pro `uuid` / `name` / `role` は自動的に保持されます）。
5. 発注前に `./board/scripts/jlcpcb.py bom --qty 5 ... --smt-only --exclude C19189385 C16214 C131337 C27985153 --easyeda --csv board/circuit/bom_jlcpcb.csv` でロス予備数・MOQ・拡張手数料・在庫過不足を一括検証できます（配置座標 CPL とガーバーは EasyEDA Pro 側からエクスポートします）。
