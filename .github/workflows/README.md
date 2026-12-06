# CI に入れているもの / 入れていないもの

**入れてよいのは「新規 clone + 公開リリースの資産だけで通るゲート」だけ。**
どれが通るかは推測せず、**素の clone + 依存ゼロの venv で 1 本ずつ実測して決めた。**

⚠️ **かつて「新規 clone *だけ* で通るもの」と書いていたが、もう正確ではない。**
`golden` と `web` はリリースの重みを落とす。線引きは
「**公開されているものだけで足りるか**」（コーパス・ラベルパック・private ckpt・
凍結 sys.dic・ESP-IDF は公開されていないので入らない）。

## 入れてある（[`ci.yml`](ci.yml)。**7 job**）

| job | 中身 | 依存 | 実測 |
|---|---|---|---:|
| `docs` | 索引の M/D/C 番号・**引用アンカー**・件数（`check_doc_counters.py`） / md の相対リンク（`check_doc_links.py`。⚠️ **在るかだけ。中身は見ない**） / **docs が書いたコマンドの実体**（`check_doc_commands.py`。**スクリプト 36 種 / make 24 ターゲット**。陽性対照 5 件。C-040。2026-09-11 追加） / **引用した実機ログの数値と、名指ししたパス**（`check_doc_claims.py`。**G-D1** ログ引用の数値が引用先に実在するか / **G-D2** 名指ししたパスが**追跡されて**いるか（⚠️ `exists()` では手元だけ緑になる）。陽性対照 9 件。C-064 / C-041。2026-09-12 追加） / **帰属義務の成果物**（`check_attribution.py`。**G-A1** 写しが 4 か所で一致 / **G-A2** 同梱した全文が記載どおり。陽性対照 9 件。C-080 / C-081。2026-09-10 追加。**4 か所目 `arduino/NOTICE.txt` は 2026-09-13**） / hook の回帰 105 ケース / 本文検出の自己テスト（`test_sanitize_reports.py`） / blob → .rodata ヘッダ変換 / **`rec5` の往復と畳み込み**（`test_rec5.py`。合成エントリなので辞書が要らない。M-108） / **ゲートが CI で回るか、回らないなら理由が書いてあるか**（`check_ci_coverage.py`。陽性対照 2 件） / **蒸留テキストのライセンス判定**（`test_corpus_license.py`。G-L1a。許可 7 / 拒否 9 / **未知 5**。陽性対照つき。D-054） / **pyproject の制約を uv.lock の固定版が満たしているか**（`check_lock_vs_pyproject.py`。陽性対照 6 / 陰性対照 2。C-071。2026-09-10 追加） | **なし**（stdlib のみ） | **9 s**（⚠️ 2026-09-03 の実測。その後 lock / ライセンス / 帰属の 3 本を足したので**未計測**） |
| **`golden`** | **参照実装との一致**。**fp32**（`make -C csrc test`）と **int8**（`int8-golden` / `int8`）の両方 + `arena`。重みはリリース **`v1.0.0`**（= **v4**）の 4 資産を落とす（2.2 + 0.8 + 0.65 + 0.8 MB）。**陽性対照つき**（重みを壊すと fp32 / int8 の両方で落ちる = C-056） | ネットワーク + cc | **未計測**（int8 レーンは 2026-09-03 追加） |
| `csrc` | `line` `fft` `pad` `g2p` `erf`（GELU の erf 近似 vs libm）**`range`**（S9 の範囲版カーネル vs `[0,T)` 版。2026-09-03 追加）**`qeos`**（疑問 EOS 4 種 + U+301C の正規化。**陽性対照つき**。D-062 / M-127。2026-09-11 追加）**`dur`**（MEM-7 = duration net の窓分割。`K` 不変 / ハロー必要十分 / 陽性対照 3 本 / `arena_peak` == 実測 `a.peak` / **G-DUR6 = D-029 の予算 200 KB**（⚠️ `stream_test` の G1 から移した。あちらはコーパスが要って回らない = C-106）。D-067 / M-144。2026-09-18 追加）**`pullptr`**（MEM-8 = `pull_ptr` がコピー版と同じ列を出すか。陽性対照つき。D-068 / M-145。2026-09-18 追加）**`split`**（長文分割の区切り規則と手順 G-SP1〜3。陽性対照つき。D-070 / M-151。2026-11-15 追加）**`arduino-split`**（G-SP5 = Arduino の `SanoTTS.cpp` をホストでコンパイルし、長文を辞書経路だけで区切るか。D-070 / M-151。2026-12-06 追加）。**どれも重み blob も辞書も要らない** | cc のみ | **163 s**（⚠️ `qeos` / `dur` / `pullptr` を足した後は未計測） |
| `python` | `test_losses`（26 項目）/ `test_labelpack` / **`test_accent_gate`**（アクセントの教師ゲートが生徒に依存しないか。**陽性対照つき** = 旧実装だと 5.196 st → 0.000 st で反転。C-076） | torch（**CPU ビルド**）+ numpy | **15 s**（⚠️ `test_accent_gate` を足した後は未計測） |
| `release-assets` | **ドキュメントが名前を挙げた資産がリリースに在るか**（C-052 の再発防止） | ネットワーク | **10 s** |
| **`arduino`** | **Arduino / PlatformIO ライブラリ**（[D-065](../../docs/decisions.md#d-065) / [M-137](../../docs/measurements.md#m-137)）。**G-AR1** 生成物が `csrc` の逐語か（陽性対照 7 件） / **G-AR2** 3 構成（かな / 漢字+M5 / 非 S3）でビルドできるか / **G-AR6** `saanotts_int8.c.o` の **PIE 命令が 74**（陰性対照は非 S3 で 0）/ **G-AR3・G-AR7** リリース .zip から **PlatformIO と arduino-cli の両方**で引いて、**ELF に重み 654,032 B が `.rodata` で在るか**。⚠️ **どれも「ビルドが通るか」しか言っていない** — 「同じ音が出るか」は G-AR4（下記・CI では回らない） | PlatformIO + arduino-cli + リリースの重み（どちらも**キャッシュする**） | ⚠️ **未計測**（2026-09-13 追加。手元では 3 構成で約 4 分 + toolchain の初回取得） |
| **`web`** | **`bash web/build.sh`** + **wasm ゲート 10 本**（G-W7 / **G-W9** / **G-W9b** / G-W1 / G-W2 / **G-W2b** / G-W3 / G-W4 / G-W5 / **G-W6**。`scripts/check_web_gates.sh`。⚠️ **G-W9b は `web/index.html` 本文の arena を見る** — それまで .c だけ見ていたので html の 180,224 B が**3 回の arena 変更を生き延びていた** = M-145）。emcc を **6.0.9 に固定**して入れ、重みは `golden` と同じ `v1.0.0` の資産。⚠️ **辞書 `k1-dict-438750.bin`（13.7 MB）も同じタグから落とす**（C-095。無いと G-W6 の辞書依存 4 件が `if (haveDict)` ごと飛ぶ） | ネットワーク + emsdk | **未計測**（W トラックで追加） |

実測は run `33718551954`（2026-09-03、ubuntu-latest、uv のキャッシュあり）。
⚠️ **`golden` の int8 レーンと `web` job は、この run より後に足したので時間を測っていない。**
⚠️ `csrc` が 26 → 163 s に伸びたのは **`erf` の全 float 走査**（[-4, 4] の 2,164,260,866 値。T5）と `range` の追加による。
再現: `gh run view <id> --json jobs -q '.jobs[] | "\(.name) \(.startedAt) \(.completedAt)"'`

⚠️ **torch は `--torch-backend cpu` を明示している。** 外すと Linux で
CUDA 版（数 GB）を引いて `python` job が数分になる。

### ⚠️ リリースを切ったら上げるもの（**タグだけではない**）

[C-091](../../docs/decisions.md#c-091) で**読者向け文書 10 箇所が前の版のまま**になった。
**版で動くのはタグだけではなく、その版で測り直したすべての数**である。

| 何 | どこ | 機械で捕まるか |
|---|---|---|
| 重みを引くタグ | `ci.yml`（`golden` / `web`）/ `pages.yml` の `RELEASE_TAG` | ❌ **誰も見ていない** |
| golden の寸法アサート | 同上（`wc -c < csrc/golden*.bin` の行） | ❌ 落ちて初めて分かる |
| 資産名 | `docs/downloads.md` ほか | ✅ `check_release_assets.py`（要トークン） |
| **実測値**（checksum / xRT / arena / 鳴らし始め / SCOREQ / アクセント） | `README*.md` / `MODEL_CARD.md` / `docs/support-matrix*.md` / `esp32/**/README.md` | ⚠️ **引用ログの数値だけ** `check_doc_claims.py` の G-D1 |
| **ckpt のパス** | `CLAUDE.md` / `docs/README.md` / skill | ❌ **`runs/` は git 管理外なので原理的に見えない**（C-094） |
| `pyproject.toml` の `version` | `pyproject.toml` + **`uv.lock` の同名エントリ** | ❌ 誰も見ていない（PyPI 未公開・コードも読まない） |
| 公開ページの本文 | `web/index.html` | ❌ **`pages.yml` は `main` への push でしか走らない** |

⚠️ **最後の 2 行が今日実際にずれていた。** `pages.yml` のタグだけ `main` に入り、
**`web/index.html` は「v3 の重みです」と書いたまま v4 を配っていた。**

### ⚠️ 重みのタグを `v1.0.0` に固定した

`golden` / `web` の `gh release download` はタグ無し（= `latest`）ではなく **`v1.0.0` 固定**（⚠️ **2026-09-12 に `v0.3.0` = v3 から上げた**）。
latest 追従だと **リリースを切った瞬間に、無関係な PR の CI の意味が黙って変わる**。

⚠️ **代償**: 新しいリリースの重みは CI で 1 度も試されない。
**リリースを出したら `ci.yml` のタグを上げること。** latest 側は `release-assets` job が見ている。

⚠️ **`pages.yml` も同じタグに固定されている**（`RELEASE_TAG: v1.0.0`。`ci.yml` とは別ファイル）。
**公開中のデモが動かしている重みと、そこに焼き込まれる `NOTICE.txt` はこれで決まる** —
**上げ忘れると、新しいリリースを出しても公開ページは古い版を配り続ける。**

⚠️ **寸法のアサートも上げること**（`ci.yml` の `golden` job と `web` job、`pages.yml` の
`wc -c < csrc/golden*.bin` の行。⚠️ **行番号は書かない** — 書いた瞬間に古くなる）。
v3 の `golden.bin` は 779,584 B だが **v4 は 786,912 B**（int8 は **794,240 B**）。
✅ **v4 で初めて 2 本の大きさが分かれた** — v3 はどちらも 779,584 B だったので、
**このアサートは取り違えを 1 度も止められなかった**。
**消して済ませてはいけない** — あれは「取り違えた資産で緑にしない」ための検査で、
[C-079](../../docs/decisions.md#c-079) が起きたのと同じ層である。

→ 全部まとめて **残タスク 16**（[`../../CLAUDE.md`](../../CLAUDE.md) / [C-083](../../docs/decisions.md#c-083)）。

## 初回で移植性バグを 1 件見つけた

`csrc` が Linux で落ちた。**CI の設定ではなくコードの欠陥**だった:

```
fft_test.c:27: error: 'M_PI' undeclared
fft_test.c:56: error: 'CLOCK_MONOTONIC' undeclared
```

`M_PI` は C99 の `<math.h>` に無い（POSIX 拡張）。macOS では既定で見えるが、
Linux + glibc の厳密 `-std=c99` では見えない。**出荷するコア 2 本
（`saanotts.c` / `saanotts_stream.c`）も同じ穴を持っていた**（C-052 の追記 / C-033）。

**1 つの OS でしか通していないビルドは「通る」と言えない。**

## 入れていない（**理由つき**）

| ゲート | なぜ入らないか |
|---|---|
| ~~`make -C csrc golden` / `int8-golden` / `int8` / `arena`~~ | ⚠️ **入れた。** 「CI で毎回 2.9 MB 落とすのは割に合わない」と書いていたが、`golden` job が実際に落として回している（fp32 2.2 + 0.8 MB、int8 0.65 + 0.8 MB） |
| `make -C csrc stream` / `int8-e2e` | **`ids_heldout.bin` が要る**（コーパス由来。git にもリリースにも無い） |
| `make -C csrc prof` | **重み blob が要る**。⚠️ リリースから落とせるので `golden` job に足せる（**未着手**。手元では 1.5 s） |
| `scripts/test_discriminator.py` | **ラベルパックが要る**（`data/pack_sib*`。コーパス由来なので配布しない） |
| `scripts/kana_g2p.py` | **pyopenjtalk が要る**（凍結テーブルとの突き合わせは live 側が要る） |
| `make -C csrc jdict` / `accent` / `njd-rules` / `oj-heap` / `kanji-e2e` / `label-ids` / `matrixa` / `charr` / `rec5` | **辞書 13.7 MB と pyopenjtalk が要る**。`all-test` にも入れていないのと同じ理由 |
| `make -C csrc matrixc` | 上に加えて **scikit-learn（k-means）** も要る（M-106 §10） |
| `scripts/phase0_verify_teacher.py` | **教師 ckpt が private** |
| `bash scripts/check_arduino_qemu.sh` | **ESP-IDF + QEMU が要る**。⭐ **Arduino ビルドの PCM が ESP-IDF ビルドと bit 一致するかを見る唯一のゲート**（G-AR4）。⚠️ **手で走らせるゲートはいずれ走らせなくなる** — `arduino/src/sanotts_config.h` か生成器の前置きを触ったら回すこと |
| `bash scripts/check_split_qemu.sh` | **ESP-IDF + QEMU + 辞書 13.7 MB が要る**。長文分割（D-070）が漢字ファームで効いているか（G-SP4。上限内は区切らず checksum 不変 / 区間ごとの PCM が単独の文と bit 一致 / 1 区間でも長すぎれば何も鳴らない）。`esp32/main/main.c` の漢字経路か `csrc/split.c` を触ったら回すこと |
| ESP-IDF ビルド / QEMU | toolchain が重く、**実機の代わりにならない**（QEMU はサイクル精度ではない） |

⚠️ **「CI が緑」は「正しい」ではない。** ここで見ているのは
**ドキュメントの整合と、C / Python が参照実装と同じ数を出すかだけ**。
**品質（SCOREQ / DNSMOS）・速度・音は 1 つも見ていない。**
⚠️ ゴールデンテストは **1 文（53 ids / 106 frames）**しか通さない。
held-out 24 文を見る `stream` は下記の理由で回らない。

## CI で回せないゲートと、その理由

**`scripts/check_ci_coverage.py` が機械的に検査する**（`docs` job）。
「CI で回る」か「`EXCLUDED_TARGETS` / `EXCLUDED_SCRIPTS` に理由が書いてある」かのどちらかであることを要求し、
**理由の表が実体とずれても落ちる**（消えたゲートの言い訳が残っていても NG）。

⚠️ **コメントは「回っている」ではない**（2026-09-03 に直した）。
それまでは **`ci.yml` のコメントにゲート名を書いただけ**で「CI で回っている」判定になった。
理由の表から外すときに「コメントで言及した」だけで通る = **空虚なゲート**だったので、
`strip_comments()` で走らない行を先に落とすようにし、
**陽性対照を 2 件目として足した**（`--self-test`。CI の実行行をコメントに変えたら NG になる）。

回せない理由は 3 つに集約される:

| 理由 | 何が回せないか |
|---|---|
| **コーパス由来の成果物が git にもリリースにも無い** | `stream` の多文レーン / `int8-e2e`（`ids_heldout.bin`）/ `g2p-corpus` / `test_discriminator.py`（ラベルパック） |
| **辞書 13.7 MB と pyopenjtalk が要る** | 漢字経路の **10 ゲート**（`jdict` / `accent` / `njd-rules` / `oj-heap` / `kanji-e2e` / `label-ids` / `kb-parity` / `matrixa` / `charr` / `rec5`） |
| **さらに scikit-learn（k-means）も要る** | `matrixc`（M-106 §10。行・列クラスタの C リーダ）。⚠️ **k-means は環境が変われば別の解になりうる**ので、CI で作り直したベクタは手元と一致しない可能性がある |
| **ESP-IDF の xtensa toolchain（約 2 GB）** | `check_esp32_template.sh`。⚠️ **全 12 節が toolchain を要るわけではない** — §12（`CONFIG_ESPTOOLPY_FLASHSIZE` の宣言漏れ。M-106 §13）は `sdkconfig.*` の grep だけで、**CI に入れられる可能性がある**。⚠️ **未検証**（節ごとの依存を数えていない） |

⚠️ **訂正（C-057）: ここには 4 つ目として「重み blob の int8 版が古い」があった。**
「リリースの `saanotts-jp-v3-int8.bin` は **v1** で、S4 以降のコアが `SAAN_ERR_VERSION` で拒む。
v2 を配れば CI に入れられる」と書いていたが、**これは v0.2.0 までの話。**
**v0.3.0 の int8 資産は blob v2**（654,032 B。SHA-256 の頭は `2d2b8543`）で、
手元の v2 blob と bit 一致する（当時のリリースノートも v2 と書いていた。⚠️ **`docs/release-notes/` は 2026-09-12 に消した** — 正典は [GitHub Releases](https://github.com/ayutaz/sanoTTS-jp/releases)）。
→ `int8` / `int8-golden` は **`golden` job で回るようになった**。
残っていた `int8-e2e` の理由は blob ではなく **`ids_heldout.bin`** の方だった。

⚠️ **`stream` の多文 G2（held-out 24 文 × fp32 / W8A32 / W8A8 の bit 一致）が CI で回らないのは痛い。**
速度の作り直し（T1〜T5 / S5b）を守っていたのはこのゲートで、今は手元と QEMU でしか回らない。
`ids_heldout.bin` は 12,384 B しかないが、**音素 ID からコーパス本文がある程度復元できる**ので
コミットしていない（`csrc/label_ids_bss.txt` を ignore しているのと同じ理由）。

## ⚠️ 陽性対照は blob ごとに作り直すこと（int8 で実際に空虚だった）

`golden` job の陽性対照は「重みを壊したらゴールデンテストが落ちる」を見る。
**fp32 用に書いた壊し方を int8 にそのまま流用すると、何も測らないまま通る。**
この worktree で実測した 2 つの落とし穴:

| 壊し方 | int8 blob（654,032 B）で何が起きたか |
|---|---|
| `dd ... bs=1 seek=1200000`（fp32 用の位置） | **ファイル末尾より後ろ**なので dd が 1,200,004 B に**伸ばすだけ**。重みは無傷 → **PASS** |
| offset 400,000 に 4 バイト | blob v2 の **`align16(cin)` の 0 埋め**に当たると出力が 1 bit も動かない → **PASS** |

いま入れてあるのは **「ファイルの真ん中 64 KB を `0x7f` で塗りつぶす」+「大きさが変わっていないことの検査」**。
fp32 / int8 の両方で落ちることを実測した（伸ばすだけの壊し方は大きさの検査で止まる）。

## ⚠️ `check_ci_coverage.py` は `ci.yml` しか読まない

`pages.yml`（Pages への配置）に書いたゲートは**誰も監査しない**。
wasm のゲートを `ci.yml` の `web` job に置いているのはそのため。
**Pages のワークフローに受け入れゲートを足さないこと** — 足すなら `ci.yml` 側にも同じものを置く。
同じ理由で [`../dependabot.yml`](../dependabot.yml)（Actions の版更新だけ。D-053）も**監査外**。
いまゲートを 1 つも持たないので害は無いが、**あちらにも受け入れゲートを書かないこと。**

## ⚠️ `web` job が緑でも言えないこと

- **ブラウザで動く**とは言えない。ゲートは **node** で走る（emsdk 同梱の node）。**node はブラウザではない**（C-055）。
  ⚠️ **ブラウザは別途測ってある**（M-95 Chrome 152 / M-96 聴取）が、**それはゲートではない**（人と手作業が要る）
- **音が正しい**とは言えない。⚠️ 聴取は **M-96**（両レーンとも「問題なかった」/ 途切れ無し。
  **1 名・対照なし・盲検なし**）。⚠️ **実機の G32（対照つき）は別物で、まだ残っている**
- **漢字経路が合っている**とは言えない。⚠️ 2 つに分かれる:
  - ~~**G-W6 の「漢字 == かな」** … 辞書 13.7 MB が CI に無いので回らない~~
    → ✅ **回るようにした**（[C-095](../../docs/decisions.md#c-095) /
    [M-136](../../docs/measurements.md#m-136)。OK 75 → **79**）。辞書は **v0.3.0 以降
    すべてのリリースに在り**、手元の実体と SHA-256 が bit 一致する。
    ⚠️ **「リリースにも無い」と書いてあったのが誤りで、同じ commit の `pages.yml` が
    同じ資産を落としていた。**
  - **`ids 350` の枝** … 辞書を置いても**まだ覆えていない**（D-052 の形態素上限 44 が
    先に発火する）。⚠️ **ゲートが自分で note を出す**ので、緑でも覆えていないと読める
  - **ホストとの全段一致**（K-7 の G25 相当） … `kanji_e2e_vectors.bin`（19 MB）が
    git にもリリースにも無い。⚠️ **番号は振っていない**（未実装）
