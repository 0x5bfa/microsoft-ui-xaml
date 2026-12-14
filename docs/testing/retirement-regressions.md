# 撤去前の回帰テストの移植状況

元のケースと入力データは、撤去コミット `88ab15b88` の親で確認できる。対応済みのケースは `WinUI.slnx` をビルドしてから `msbuild eng/ci/WinUI.proj /t:Test` で実行する。

| 対象 | 現行テストに移植したもの | 残っているもの |
|---|---|---|
| ランタイム | Path の描画、入れ子の Style、空の ImageBrush を持つ StackPanel のヒットテスト、11種類の EasingFunction の既定値と正規化時間の出力 | 旧ネイティブ・マネージドスイートの残り。EasingFunction のパラメーター変更と範囲外の入力も含む。 |
| 入力データ・ベースライン | 旧 XAML 3件、旧 XBF 3件、アニメーション数値。Path は赤い領域の内外を比較する。 | 旧コンポジションツリー、スクリーンショット、コントロール検証スナップショットの残り。 |
| コントロール | TabView の切り離しを有効にした状態で、UI Automation から2番目・3番目のタブを選べること | ウィンドウ間のドラッグと再結合、テストアプリに依存する残りのケース。 |
| サンプル | C++ Islands サンプルのウィンドウ追加・削除・再作成と、WindowsXamlManager を終了してからの再起動 | Gallery、C# のデスクトップサンプルなどの全シナリオ。TableViewSampleApp はローカルパッケージを復元できるが、CollectionViewShapingPage の生成で WMC0610 が発生する。 |
| 互換性 | XBF 2.0 の旧 Canvas を現行ランタイムで読み込み、背景色を検査する。既存の登録・旧アプリ・Islands 比較と配置試験も実行する。 | 旧 WPF ホストと TAEF テストアプリの移行。条件付き XBF はダンプの確認まで。 |
| 実行基盤 | 現行 TestHost、UI Automation、ピクセル比較、通常の MSTest と TRX の件数検査を使用する。 | 旧 TAEF、Helix、旧ベースライン更新経路との接続。 |
| 診断ツール | `src/tools/DumpXbf` を現行ビルドに組み込み、生成した XBF と旧 XBF を検査する。 | 旧 XAML コンパイラ回帰プロジェクト一式の実行入口。 |

生成済みの XBF 2.x を調べるには、対象と同じビルドの `GenXbf.dll` を指定する。

```powershell
dotnet "$build\bin\DumpXbf\DumpXbf.dll" "$build\bin\WinUICppIslands\System\IslandCard.xbf" --compiler "$build\bin\WinUI.Compiler\x64\GenXbf.dll"
```
