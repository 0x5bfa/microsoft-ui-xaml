# 移植漏れの残作業

旧ファイル行で残り **1,150 件**（うち一部完了 **102 件**）です。複数の旧ファイルが同じ修正で解消するため、行数は修正タスク数と一致しません。

既存証拠で反映した判定は [判定の内訳](existing-evidence-batches.csv)、旧パスと既存の対応候補は [行別台帳](remaining-work-paths.csv) を参照してください。表の現行パスは調査を始める位置です。行ごとの修正先は実装時に確定します。

| 機能 | 残数 | 一部完了 | 現行の入口 | 残作業の目安 |
| --- | ---: | ---: | --- | --- |
| ポインター・フォーカス・キー入力 | 97 | 0 | `src/runtime/Microsoft.UI.Xaml.Input/`, `src/runtime/Microsoft.UI.Xaml/UIElement/` | アクセスキーのスコープ、XYFocus、ポインターキャプチャとルーティングを確認する。 |
| 型メタデータ・WinMD・コード生成 | 94 | 19 | `src/tools/WinUI.CodeGen/`, `src/runtime/Microsoft.UI.Xaml.XamlTypeInfo/`, `src/projection/` | 旧 WinMD／生成表と現行 IDL・生成物を型単位で照合し、ABI の登録・イベント・変換を補う。 |
| XAML／XBF・遅延生成 | 85 | 9 | `src/runtime/Microsoft.UI.Xaml/Application/Xbf.cpp`, `src/runtime/Microsoft.UI.Xaml.Markup/`, `src/tools/Xbf/`, `src/tools/xamlcompiler/` | 旧 XBF の読み込み、型・値変換、テンプレートと x:DeferLoadStrategy の遅延生成を確認する。 |
| 計測・ETW・WPP | 76 | 10 | `src/runtime/winrt/`, `src/tools/WinUI.CodeGen/`, `eng/build/` | 公開 API の発行点、WPP の生成・収集、計測イベントのペイロードを旧経路と照合する。 |
| テキスト編集・IME | 73 | 0 | `src/runtime/Microsoft.UI.Xaml.Controls/TextBox/`, `src/runtime/Microsoft.UI.Xaml.Controls/RichEditBox/`, `src/runtime/Microsoft.UI.Xaml.Controls/PasswordBox/`, `src/runtime/Microsoft.UI.Xaml.Input/` | IME、選択、編集コマンド、クリップボード、入力通知を確認する。 |
| Diagnostics・デザイナー | 66 | 0 | `src/tools/AppAnalysis/`, `src/tools/Microsoft.UI.Xaml.Design/`, `src/runtime/Microsoft.UI.Xaml.Media/VisualTreeHelper/`, `src/resources/Diagnostics/` | VS の診断接続、Visual Tree の取得・編集、エラーやイベント通知の契約を確認する。 |
| 画像・SVG・デコード | 64 | 8 | `src/runtime/Microsoft.UI.Xaml.Media.Imaging/`, `src/runtime/Microsoft.UI.Xaml.Controls/Image/` | デコード、向きと色の処理、キャッシュ、SVG と画像のエラーイベントを比較する。 |
| テキスト組版・ドキュメント | 63 | 2 | `src/runtime/Microsoft.UI.Xaml.Documents/`, `src/runtime/Microsoft.UI.Xaml.Controls/TextBlock/`, `src/runtime/Microsoft.UI.Xaml.Controls/RichTextBlock/` | 段落と改行、Bidirectional Text、フォント、テキストの描画・ヒットテストを照合する。 |
| 印刷・描画・Composition | 61 | 1 | `src/runtime/Microsoft.UI.Xaml.Media/`, `src/runtime/Microsoft.UI.Xaml.Shapes/`, `src/runtime/Microsoft.UI.Xaml.Printing/` | Composition ノード生成、描画と印刷の出力、デバイス復旧、図形と変換を照合する。 |
| NavigationView・メニュー・Flyout | 59 | 4 | `src/runtime/Microsoft.UI.Xaml.Controls/NavigationView/`, `src/runtime/Microsoft.UI.Xaml.Controls/Button/`, `src/runtime/Microsoft.UI.Xaml.Controls/MenuFlyout/`, `src/runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/` | Top ナビの幅変更とオーバーフロー、Flyout の開閉と再表示抑止、メニューの入力経路を比較する。 |
| ライフタイム・ネイティブ基盤 | 52 | 5 | `src/runtime/lifetime/`, `src/runtime/winrt/`, `src/runtime/Microsoft.UI.Xaml.Internal/` | 参照追跡、スレッド・Dispatcher、内部 ABI とプラットフォームサービスを呼び出し元から追う。 |
| コントロール固有・レイアウト | 51 | 0 | `src/runtime/Microsoft.UI.Xaml.Controls/`, `src/runtime/Microsoft.UI.Xaml.Controls.Primitives/`, `src/runtime/Microsoft.UI.Xaml/FrameworkElement/` | 個別コントロールの入力、計測・配置、固有イベントとテンプレートの差を比較する。 |
| UI Automation・アクセシビリティ | 47 | 2 | `src/runtime/Microsoft.UI.Xaml.Automation.Peers/`, `src/runtime/Microsoft.UI.Xaml.Automation.Provider/`, `src/runtime/Microsoft.UI.Xaml.Automation/` | 現行ピアで provider QI、パターン、通知、Automation ツリーを旧版と比較する。 |
| リソース・テーマ・PRI | 43 | 8 | `src/runtime/Microsoft.UI.Xaml/ResourceDictionary/`, `src/runtime/Microsoft.UI.Xaml/Resources/`, `src/resources/`, `eng/packaging/` | 辞書の探索順、テーマ切替、PRI の生成と配布リソースを照合する。 |
| Tabular・TableView | 41 | 0 | `src/runtime/Microsoft.UI.Xaml.Controls.Tabular/`, `src/tools/WinUI.CodeGen/` | プロバイダー修正後に残る実行時のセル編集、選択、ソート、UIA の経路を比較する。 |
| 依存関係プロパティ・バインディング・スタイル | 40 | 15 | `src/runtime/Microsoft.UI.Xaml/DependencyObject/`, `src/runtime/Microsoft.UI.Xaml/DependencyProperty/`, `src/runtime/Microsoft.UI.Xaml.Data/`, `src/runtime/Microsoft.UI.Xaml/Style/` | プロパティの優先順位・登録、Binding のエラーと通知、Style の適用を比較する。 |
| スクロール・DirectManipulation | 38 | 0 | `src/runtime/Microsoft.UI.Xaml.Controls/ScrollView/`, `src/runtime/Microsoft.UI.Xaml.Controls/ScrollViewer/`, `src/runtime/Microsoft.UI.Xaml.Controls.Primitives/` | スナップポイント、慣性、ビューポート、ジェスチャーとネイティブ連携を確認する。 |
| Visual State・アニメーション | 33 | 5 | `src/runtime/Microsoft.UI.Xaml.Media.Animation/`, `src/runtime/Microsoft.UI.Xaml/VisualStateManager/`, `src/runtime/Microsoft.UI.Xaml/Application/Xbf.cpp` | VSM の遅延展開、Storyboard の状態遷移・イベント、Composition への橋渡しを確認する。 |
| ネイティブ共通処理・個別照合 | 25 | 5 | `src/runtime/winrt/`, `src/runtime/Microsoft.UI.Xaml/`, `src/runtime/inc/` | 詳細 CSV の旧パス・照合単位から呼び出し元を特定し、公開挙動を持つ経路から照合する。 |
| ホスト・ウィンドウ・ナビゲーション | 20 | 2 | `src/runtime/Microsoft.UI.Xaml.Hosting/`, `src/runtime/Microsoft.UI.Xaml/Window/`, `src/runtime/Microsoft.UI.Xaml/XamlRoot/`, `src/runtime/Microsoft.UI.Xaml.Navigation/` | ホストの寿命、Window／Root のイベント、旧ネイティブ連携と Frame の状態復元を確認する。 |
| 仮想化・項目コレクション | 20 | 6 | `src/runtime/Microsoft.UI.Xaml.Controls/ItemsRepeater/`, `src/runtime/Microsoft.UI.Xaml.Controls/ListViewBase/`, `src/runtime/Microsoft.UI.Xaml.Controls/ItemsControl/`, `src/runtime/Microsoft.UI.Xaml.Data/` | 実体化・再利用、コレクション変更、複数選択、グループ化の挙動を確認する。 |
| ビルド・契約・パッケージ | 2 | 1 | `eng/build/`, `eng/packaging/`, `src/tools/xamlcompiler/`, `src/runtime/Microsoft.UI.Xaml.vcxproj` | 旧 MSBuild 入口・ABI 契約・配布入力を現行の評価済み入力とパッケージに対応づける。 |
