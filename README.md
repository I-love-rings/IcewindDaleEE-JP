# Icewind Dale: Enhanced Edition 日本語化パッチ（非公式）

PC 版「Icewind Dale: Enhanced Edition」（Amazon Games 版）を日本語で表示する非公式パッチと、そのソース・訳です。
会話、日誌、アイテムと呪文の説明、メニュー、ムービーの字幕などを日本語にします。拡張の Heart of Winter と Trials of the Luremaster も含みます。音声は英語のままです。

- 配布物: [Releases](https://github.com/I-love-rings/IcewindDaleEE-JP/releases/latest) の `IcewindDaleEE_JP_v*.zip`
- 利用者向けの説明: [docs/README.txt](docs/README.txt)（配布 zip の README）
- 確認した版: 2.6.6.0

## 入れ方

1. ゲームを終了する
2. zip の中の `version.dll` を、ゲームのフォルダ（`icewind.exe` がある場所）に置く
3. ゲームを起動する。設定なしで日本語になります

外すときは、ゲームを終了してから `version.dll` を消します。ゲームのファイルは書き換えません。

## 知っておいてほしいこと

- タイトルロゴ、スタッフロール、自動セーブとクイックセーブの名前は英語のままです。
- オプションで English を選ぶと英語になりますが、次に起動すると日本語に戻ります。英語で遊ぶときは `version.dll` を外してください。
- 全部の場面を遊んで確かめたわけではありません。誤訳や表示の崩れは、[Issues](https://github.com/I-love-rings/IcewindDaleEE-JP/issues) で教えてください。

## しくみ

| 項目 | 内容 |
|---|---|
| ゲーム | Infinity Engine（Enhanced Edition、64 ビット） |
| 読み込み | ゲームが読み込む `version.dll` の代理（[src/iwdjp.c](src/iwdjp.c)）。本物の 17 個の関数はすべて転送する |
| 訳文 | DLL に埋め込んである。`lang\ja_JP\dialog.tlk` と `override` の lua 2 つがあるように見せ、お使いの英語のファイルに訳を重ねたものを、閉じると消える一時ファイルでゲームに渡す |
| 言語 | 起動時の設定が英語なら、メモリ上で日本語にする |
| 字間 | 元のプログラムは、日本語の字の左の余白を 2 重に足すので間隔が乱れる。これを 1 回にする |
| 禁則処理 | 行を折り返す関数を、日本語のフォントのときだけ差し替え、行頭・行末の禁則を入れる |
| フォント | ゲームに入っている日本語用のフォントを使う。フォントは同梱しない |

差し替える関数は命令の並びで探し、見つからないときは何もしません。

**ゲームのプログラムやデータ、英語の本文は、このリポジトリにも配布物にも入っていません。**

## 訳文を直すには

- [text/dialog.tsv](text/dialog.tsv)：会話や説明など。左が文の番号（同じ訳を使う番号は「,」で並べる）、右が訳。改行は `\n`
- [text/ui.tsv](text/ui.tsv)：メニューや設定画面の文字。左が項目名、右が訳

`<CHARNAME>` などの `<…>` は残します。和文の中に半角スペースは入れません。文体と表記の決まりは [text/文体.md](text/文体.md) にあります。

## ビルド手順

Windows で、Python 3 と `ziglang` パッケージを使います。英語の文と照らし合わせるので、ゲームが必要です。場所は環境変数 `IWDEE_DIR` で指定します。

```
cd tools
python pack.py          # 訳の表から、DLL に埋め込むデータを作る
..\build.bat            # build\version.dll
python dist.py          # dist\ に配布用のフォルダと zip
```

折り返しの試験は、`build.bat test` のあとに `python layout_test.py` を実行します（ゲームは起動しません）。

## 訳について

訳は Claude（Anthropic の AI）が英語の原文から新しく作り、原文と突き合わせて見直しました。旧版の公式日本語訳や、ほかの有志の訳は使っていません。

## ライセンス

プログラムと訳文: MIT License（[LICENSE](LICENSE)）

Icewind Dale: Enhanced Edition は Beamdog などの作品で、原作の権利は権利者にあります。このパッチは Beamdog、Wizards of the Coast、Amazon とは関係のない非公式のものです。不具合をこれらの会社に問い合わせないでください。
