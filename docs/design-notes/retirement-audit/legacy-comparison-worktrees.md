# 旧比較用作業ツリーの未コミット差分

`wu0` と `wuF` は、どちらも旧比較起点 `f7f32300f` の detached worktree。現行 `infra` の `4ee2c3a0c` とソースおよび既存の比較結果を照合した。ステージ済みの変更と Git が報告する未追跡ファイルは両方とも0件。`wu0` の53ファイル分のパッチは `wuF` の同じ53ファイルと完全一致し、`wuF` 固有の差分は生成済み `src/controls/dll/XamlMetadataProviderGenerated.h` の1ファイルだった。

## 差分の扱い

| 旧作業ツリーの差分 | 現行の対応 |
| --- | --- |
| 旧 Controls／Tabular の WinMD 依存順、GenXbf のスタブ、旧 C++/WinRT と PCH・例外設定の回避 | 現行は [Metadata.targets](../../../eng/build/Metadata.targets) と [単一ランタイムプロジェクト](../../../src/runtime/Microsoft.UI.Xaml.vcxproj) から生成・コンパイルする。旧 DirectUI モジュール向けのインクルード順、名前修飾、GUID 比較、警告抑止は当時のビルド向け。 |
| `eng/winrtclassregistration.targets` の旧 WinMD 探索ディレクトリ追加 | [現行ターゲット](../../../eng/winrtclassregistration.targets) は統合ランタイムのクラス登録表と外部 WinMD を [CodeGen](../../../src/tools/WinUI.CodeGen/Registrations.cs) に直接渡す。 |
| `wuF` の Controls メタデータ生成物 | `ItemCollectionTransition` 系や `ItemContainer` などは現行生成経路と実装で扱う。`d37fdfb13` の後に旧生成表374型の検索を Preview／Final で照合済み。保存した比較は [過去の調査報告・比較表](historical-evidence.zip) の `controls-provider-repair-comparison.csv`。 |
| 旧テーマ更新スクリプト、旧イベント・コントロール本体に対する調整 | テーマスクリプトの差分は旧パスで TextBox の `ErrorTemplate` を除く処理。現行の通常・perf2026 の TextBox テーマ辞書に該当記述はない。Flyout の差分は旧クラスへの friend 宣言とインクルード順、現行の閉じ直し抑止は `a20b1bb3c`。旧 DragEventArgs の DataPackage 取得は参照管理を整理する差分で、現行の Data／DataView は [DragEventArgs.h](../../../src/runtime/Microsoft.UI.Xaml/DragEventArgs/DragEventArgs.h) で保持する。テキスト欄のプレースホルダー更新は現行の各テキストコントロールの実装が担当する。 |

## 現行で確認が残る挙動

- **継承コンテキスト変更通知。** 旧 `src/runtime/DependencyObject/DependencyObject.cpp` の `RaiseRuntimeInheritanceContextChanged` で、呼び出しが `RaiseEvent(this, nullptr, ManagedEvent::ManagedEventInheritanceContextChanged)` から `RaiseEvent(this, ManagedEvent::ManagedEventInheritanceContextChanged, nullptr)` に修正されていた。これは旧イベント呼び出しの引数順修正。現行では旧イベント名に直接対応する呼び出しを確認できなかった。親や継承元を差し替えたときの継承値と Binding の更新順を、現行の [DependencyObject](../../../src/runtime/Microsoft.UI.Xaml/DependencyObject/) と [Binding](../../../src/runtime/Microsoft.UI.Xaml.Data/) で確認する。
- **SizeChanged の発火条件。** 旧 `dxaml/xcp/core/layout/LayoutManager.cpp` の `RaiseSizeChangedEvents` は、対象を `CFrameworkElement` に絞り、レイアウトストレージがある場合だけ発火するようにしていた。現行は [FrameworkElement::arrange_core](../../../src/runtime/Microsoft.UI.Xaml/UIElement/UIElementLayout.cpp) がサイズ差を見て発火する。未接続や繰り返しの配置における通知回数・順序の旧版との差は、この照合では実行確認していない。

上の2点は現行の互換性確認に必要な情報として残す。旧パッチを現行に適用する作業は発生していない。

## 旧版比較に使ったバイナリ

旧 GenXbf の Preview／Final は `~/WinUI-M0/f7f32300f/{Preview,Final}/layout/tools/x64/GenXbf.dll` にあり、どちらも保存済みの `genxbf-generation-comparison.csv` の SHA-256 と一致した。旧ランタイムの両構成のレイアウトも同じ `WinUI-M0` にある。比較作業ツリー固有のバイナリとして追加で退避するものはなかった。

## ホームディレクトリにある別の検証出力

| フォルダ | 確認結果 |
| --- | --- |
| `wuM2` | M2 当時の候補ランタイムと単発プローブのビルド出力。現行のビルドや比較台帳から参照する経路は見つからなかった。 |
| `wuComparison` | Preview 比較3回で使った旧ランタイム DLL は `WinUI-M0` の保存版と SHA-256 が一致。3回の [比較ログ・モジュール一覧・XBF](preview-comparison-runs.zip) を保存した。 |
| `wxlit` | リテラルと SDK 列挙値の修正・回帰ケースは `b31abeb56` と `81c337909` にあり、実行比較はこの監査フォルダに記録済み。旧プローブの一部はここにあった候補 DLL を参照するため、再実行時は対象構成をビルドして参照先を設定し直す。 |
| `wuVCLibs` | [旧 M0 のローカルビルド手順](../m0-m1.md) が利用する Spectre 対応 MSVC／ATL と .NET Framework 4.8 参照アセンブリ。標準インストール先には必要なファイルが見つからなかった。旧バイナリを起動する場合は不要で、同じ環境から旧版を再ビルドする場合は保持する。 |

追加の整理では、`wuBaseline` の545ファイル中526ファイルが `WinUI-M0/f7f32300f` の同じ相対パスとバイト単位で一致した。残る19ファイルは Preview のソースパッチ、製品情報、登録フラグメント、WinMD などで、差分だけを `WinUI-M0/f7f32300f/wuBaseline-preview-variant.zip` に保存した。

`wuLegacy1`〜`wuLegacy4` の検証アプリは、[C++ ソース、XAML、XBF](legacy-app-probes.zip) を保存した。`wm5-ported-tests` のビルド時だけの設定と出力は現行ソースへの取り込み対象から外した。AppBarButton の回帰ケースは `8f6c56b8d` にある。`wuCsWinRT3` は `origin/staging/3.0` と同じコミットで、未コミット差分や stash がない。現行ビルドはこのクローンからではなく CsWinRT の NuGet パッケージを解決する。
