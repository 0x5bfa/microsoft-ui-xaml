# WinUI の実装統合に向けた 9 項目の調査

2026-12-12 · 対象コミット `f7f32300f405884fe33185f434c151787ed98e3a` · [新アーキテクチャ案](./new-arch.md) · [既存の統合計画](./winui-runtime-unification-plan.md)

**組み込み型を C++ で直接継承し、各要素の状態を一つの実装に集める方針で進められる。** ただし、公開 IDL で `overridable` としたメソッドをフレームワークから呼ぶ箇所には、外部派生を呼べる入口が必要になる。ここを普通の C++ 仮想呼び出しに置き換えると、同じオブジェクトの C# 側の実装が呼ばれなかった。

共通基底の生成と寿命を確認した後、`FrameworkElement` から続く二つの系統を同じ基底で動かす。`Grid` と `Border` でプロパティ・ツリー・レイアウトを、`Button` でクラスハンドラーと外部派生を確かめる。この段階で旧 DLL の登録や配布を変更する必要はない。

## 調査の範囲

| 対象 | 確認できたこと | この結果からは判断できないこと |
|---|---|---|
| リポジトリ | 現行 IDL、値の評価、イベント転送、終了・描画処理、登録・配布の依存先。XBF の全安定番号と生成表を照合した。 | 移行した DLL と既存アプリの互換性 |
| 実際の WinMD | Windows App Runtime 1.8 の `Microsoft.UI.Xaml.winmd` から C++/WinRT でコンポーネント用ヘッダーを生成した。 | 全クラスを新しい C++ 実装でリンクできるか |
| 最小コンポーネント | C++ の同一基底から 2 型を派生させた。C# からの生成、オーバーライド、基底呼び出し、アクセサーを x64 JIT と Native AOT で実行した。 | WinUI 全体の投影、実際のポインター入力、製品の参照追跡実装 |
| インストール済みの WinUI | x64 の 1.8（`8000.994.2142.0`）を STA で初期化し、ウィンドウを開かずに実行。C++ で操作し、C# の呼び出し元を JIT と Native AOT で比較した。 | 表示中の複数ルート、GPU への反映、x86・ARM64、現在のブランチでの実行結果 |

## 1. 継承とオーバーライド

[Button と ButtonBase の IDL](../../dxaml/xcp/dxaml/idl/winrt/controls/microsoft.ui.xaml.controls.controls.idl#L2403) と [内部の OnClick](../../src/controls/ButtonBase/ButtonBase_Partial.h#L125) を区別する。`Button` は外部派生できるが、`ButtonBase::OnClick` は内部 C++ の仮想関数であり、C# から `override OnClick()` は書けない。公開の例には [MeasureOverride](../../dxaml/xcp/dxaml/idl/winrt/core/microsoft.ui.xaml.coretypes.idl#L2549) と [OnPointerPressed](../../dxaml/xcp/dxaml/idl/winrt/core/microsoft.ui.xaml.coretypes.idl#L4062) を使う。

C++/WinRT の `-component -optimize` で生成した `Controls.Button.g.h` と `Controls.NavigationView.g.h` は、いずれも実装基底 `B` を `implements` に渡し、保護された `overridable()` を提供する。生成された `shim_overridable()` は外側のオブジェクトがあるときに対象のインターフェイスを問い合わせる。外側がない場合は内部実装を呼ぶ。現行の [MeasureOverrideProtected](../../dxaml/xcp/dxaml/lib/winrtgeneratedclasses/FrameworkElement.g.cpp#L1094) に相当する判断を、各コントロールで手書きする必要はない。

最小例では `Element` の計測と入力の処理を整数で表し、各実装が末尾に自分の番号を足した。`Widget` と `Panel` は `Element` の実装を直接継承する。`Widget` の基底・派生インターフェイスから取得した `IUnknown` も一致した。

| 呼び出し先 | 計測 | 入力 | 観察した経路 |
|---|---:|---:|---|
| `Element` | 1 | 4 | 基底のみ |
| `Panel` | 17 | 4 | 計測だけを変更 |
| `Widget` | 12 | 45 | 内部派生から基底を呼ぶ |
| C# 派生、`base` あり | 123 | 456 | C# が各 1 回呼ばれ、基底へ戻る |
| C# 派生、`base` なし | 8 | 9 | C# が処理を置き換える |
| 比較用に入口を C++ 仮想呼び出しに変更 | 12 | 45 | どちらの C# 派生も飛ばされた。比較は JIT で実施。 |

**実装方針。** 外部派生を認める入口でだけ `overridable().MeasureOverride(size)` などを使う。内部派生から基底へ戻るときは `Base::MeasureOverride(size)` と明示し、入口に戻らない。内部専用の `OnClick` は C++ のままにする。`Button : IButton` だけでは、継承済みのインターフェイス、ファクトリ、外部派生の呼び分けを自前で補う必要が生じる。

## 2. コード生成と手書きの境界

現在の [NavigationView](../../src/controls/NavigationView/NavigationView.h#L35) は `ReferenceTracker` と `NavigationViewProperties` を継承する。[DP 生成器](../../controls/tools/CustomTasks/DependencyPropertyCodeGen.cs#L814) は実装型へのキャストを使って `SetValue` と `GetValue` を呼ぶ。一方、[Width の定義](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlOM/Model/Microsoft.UI.Xaml.cs#L1576) には公開型 `Double` に加え、内部表現 `float`、計測への影響、描画の更新先がある。公開 WinMD だけではこの情報を復元できない。

| 入力 | 定義すること | 生成先 |
|---|---|---|
| 手書き IDL → WinMD | 名前空間・型・継承・公開メンバー・ファクトリ・バージョン | 標準の C++/WinRT と C#/WinRT の投影、公開契約の比較表 |
| 型の近くに置く内部定義 | DP の既定値または生成関数、格納方法、継承、更新フラグ、検証・変換、イベントの種類とクラスハンドラー | 型ごとのアクセサーと登録表。標準動作は規約で補う |
| 既存の安定番号表 | 永続化する型・プロパティの番号と廃止済みの予約枠 | XBF の読み書き用対応表 |

内部定義は対象を完全修飾名とメンバー名で参照する。公開シグネチャの再記述を避け、参照先が存在しない場合や型が一致しない場合は生成を失敗させる。内部定義と安定番号表を読み込む処理は一つにまとめる。

**手書き側を基底一つにできる。** 次は最小例で使った構成を簡略化したもの。`controls::WidgetT` は WinUI 側で生成する想定で、実験では同じ形のコードを手書きした。アクセサーは基底の一つの格納先に読み書きする。実際の DP エンジンへの接続は今後の作業になる。

```cpp
// WinUI が生成する部分
namespace controls {
    template<class D>
    struct WidgetT : implementation::WidgetT<D, Element> {
        int32_t Amount() const { return this->Read(); }
        void Amount(int32_t value) { this->Write(value); }
    };
}

// 開発者が書く部分
struct Widget : controls::WidgetT<Widget> {
    int32_t MeasureOverride(int32_t value) override;
};
```

C# 外部派生で `Amount = 73` を読み戻せた。この方式は標準生成物を編集せずに `ButtonProperties` 相当のコードをまとめられる。生成テンプレートは一段増えるが、別の状態、ピア、実行時の転送オブジェクトは増えない。実際の XAML コンパイラが生成する `*.xaml.g.h` との併用、静的 DP、添付プロパティを含む型での名前解決を統合時に確認する。

## 3. 依存関係プロパティ（DP）

[基底値と有効値の評価](../../dxaml/xcp/components/DependencyObject/PropertySystem.cpp#L1230) は、ローカル値やテンプレートバインディング、スタイル、組み込みスタイル、既定値の経路を区別し、その上にアニメーションなどの変更を反映する。[式とバインディング](../../src/runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.cpp#L1931) や継承値には固有の処理がある。値の供給元を失うと `ClearValue` やアニメーション終了時に戻る値を決められない。

インストール済みの WinUI で、`Grid` の `DataContext` を 33 にし、子の `Border` にスタイルを適用した。

| 操作 | 観測結果 |
|---|---|
| スタイルで `Width = 40` を指定し、添付プロパティ `Grid.Row` に 2 を設定 | 幅 40、行 2、継承した `DataContext = 33` |
| `Width = 70` を 2 回設定 | 幅 70。幅の変更通知はスタイル適用から数えて 2 回のまま |
| `ClearValue(WidthProperty)` | 幅 40 に戻り、通知は計 3 回。ローカル値は `UnsetValue` |
| ローカルの `DataContext` に `null` を設定 | 有効値は `null`、ローカル値は `UnsetValue` と異なる。クリアで 33 に戻る |
| スタイルの `Setter.Value` に `null` を設定 | 有効値は `null`、ローカル値は `UnsetValue`。スタイルを外すと 33 に戻る |

**実装方針。** `DependencyObject` に値の評価・更新を集約し、頻出値は型のフィールド、任意の添付値などは必要時に確保する表に格納する。候補の有無と候補の値を分ける。`Control` が選んだ既定スタイルを `FrameworkElement` に渡せば、共通処理から `Control` を参照せずにスタイル候補を取得できる。式の参照と計算結果は区別し、更新元が XAML、バインディング、公開 API のどれでも最終的な評価処理は共通にする。

[同じ値の再設定でも呼ぶ内部処理](../../dxaml/xcp/components/DependencyObject/PropertySystem.cpp#L1976) がある。公開通知の重複を防ぐために、更新全体を値の比較だけで打ち切ると互換性を壊す。テーマ変更、式の置換、アニメーション中の基底値更新、通知中の再設定は追加の比較対象になる。

## 4. 型情報と XBF

[型情報の検索](../../dxaml/xcp/components/metadata/MetadataAPI.cpp#L229) には組み込み型、名前で解決するカスタム型、`IXamlType` の経路がある。[XBF リーダー](../../dxaml/xcp/core/Parser/XamlBinaryMetadataReader2.cpp#L656) は安定番号を [XamlSchemaContext](../../dxaml/xcp/core/Parser/XamlSchemaContext.cpp#L495) に渡し、実行時のインデックスに変換する。新しい SDK の未知の型は条件付き XAML で読み飛ばせるように扱われる。

| 安定番号の定義 | 行数（0 番を含む） | `_Deleted` を含む行 | 連番の不一致 | [生成された対応表](../../dxaml/xcp/core/Parser/StableXbfIndexMapping.g.cpp) との不一致 |
|---|---:|---:|---:|---:|
| [型](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfTypeIndexes.g.csv) | 989 | 132 | 0 | 0 |
| [プロパティ](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfPropertyIndexes.g.csv) | 2,492 | 531 | 0 | 0 |

各 CSV の第 3 列を 0 始まりの行番号と照合し、第 2 列を C++ の変換先と全件比較した。例えば `Button` は 540、`FrameworkElement_Width` は 409。[生成器](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfIndexGenerator.cs#L222) が廃止項目の位置を残すため、現存する型名のソート順で再採番すると互換性が失われる。

**実装方針。** 組み込み型の基底・構築・メンバー一覧と、DP の所有型・型・格納・更新規則を読み取り専用の表にまとめる。`CClassInfo` などを参照していたコードはこの表の参照に置き換える。`KnownTypeIndex` 相当は内部の検索用とし、XBF の番号、WinRT の IID、実行時登録の ID を別に扱う。外部型は `IXamlMetadataProvider` と `IXamlType` から解決し、組み込み表に追記しない。CI で旧番号の変更・再利用を拒否し、旧 XBF の実読込、未知の型と条件付き XAML の双方を試す。

## 5. ツリーと所有権

ウィンドウに接続していない `Grid.Children` に `Border` を加えると、子は `DataContext` を継承し、計測にも参加した。同時に `FrameworkElement.Parent` と `VisualTreeHelper.GetParent` はどちらも `null` だった。子を外すと継承値も消えた。[公開 Parent](../../dxaml/xcp/dxaml/lib/FrameworkElement_partial.cpp#L636) と [VisualTreeHelper](../../dxaml/xcp/dxaml/lib/VisualTreeHelper.cpp#L442) はどちらも表示ツリーへの接続を確認している。

| 関係 | 実装で使う場面 | 所有の考え方 |
|---|---|---|
| ビジュアルの親子 | レイアウト、ヒットテスト、描画 | 子コレクションが子を保持する。親への参照で循環を作らない |
| [論理的な親子](../../dxaml/xcp/core/core/elements/framework.cpp#L3210) | コンテンツ、継承値、リソースの探索 | コンテンツの所有者と表示先を区別する。操作ごとに探索規則を決める |
| [テンプレートの適用先](../../dxaml/xcp/components/elements/FrameworkElement.cpp#L249) | テンプレートの名前スコープ、`TemplateBinding` | 展開時に関連付け、再適用時に切り離す |
| 表示ルート | 入力、フォーカス、描画先、公開 API で見せる範囲 | 接続中のルートと所属状態を追跡する |

**実装方針。** 公開の `Parent` を内部探索に流用しない。ビジュアルの親を共通の起点とし、論理親やテンプレートの関連は必要な要素だけに保持する。追加・取り外し時には所有関係、継承、ルート、無効化をまとめて更新する。[退場アニメーション中の子](../../dxaml/xcp/components/Collection/UIElementCollection.cpp#L781) には論理的な取り外しと描画資源の解放に時間差がある。テンプレートの交換、ポップアップ、別ルートへの付け替えと合わせて検証する。

## 6. イベントと入力

[現行のイベント配信](../../dxaml/xcp/core/dll/eventmgr.cpp#L531) は、通常経路でコントロール側の処理を呼び、対象の購読者をコピーして配信する。入力の種類によっては Interaction が先に処理する。[バブリング](../../dxaml/xcp/core/dll/eventmgr.cpp#L933) は各要素への配信後に次の親を取得する。[トンネリング](../../dxaml/xcp/core/dll/eventmgr.cpp#L1039) は経路を先に集め、逆順に配信する。経路を作るタイミングを統一すると、ハンドラーがツリーを変更した場合に結果が変わり得る。

実際の [ButtonAutomationPeer](../../src/controls/Button/ButtonAutomationPeer_Partial.cpp#L93) に `Invoke` すると、`Click` の `sender` と `OriginalSource` はともにボタンだった。実行順は [Click の通知 → コマンド](../../src/controls/ButtonBase/ButtonBase_Partial.cpp#L917)。購読トークンを解除してもう一度呼ぶとコマンドだけが実行された。この実験はポインター入力の経路を通らない。

**実装方針。** 通常イベントは型の購読リストで処理する。ルーティングが必要なイベントには方向・経路・クラスハンドラーを登録する。[DXamlCore からの直接呼び出し](../../src/runtime/Services/DXamlCore.cpp#L1718) を置き換え、`Control` に登録した一つのハンドラーから [OnPointerPressed](../../src/controls/Control/Control_Partial.cpp#L245) に入る。同じ仮想処理を基底と派生で二重に登録しない。`Handled` と `handledEventsToo` を各購読者で評価し、再入中は引数と配信先の寿命を保つ。[ButtonBase の入力テスト](../../dxaml/test/native/external/controls/button/ButtonBaseCoverageIntegrationTests.cpp#L100) と [キーの順序テスト](../../dxaml/test/managed/foundation/input/previewevents/KeyEventOrderingTester.cs) を移行対象に含める。

## 7. 初期化、終了、参照の寿命

**プロセス、UI スレッド、表示ルートの三つに分ける。** 実際の WinUI では同じスレッドで `InitializeForCurrentThread` を 2 回呼ぶと同じオブジェクトが返った。`Close()` 後も `GetForCurrentThread()` は同じ値を返し、終了通知は 0 回。`DispatcherQueueController.ShutdownQueue()` 後に `XamlShutdownCompletedOnThread` が 1 回発生した。

| 所有者 | 保持する状態 | 終了の契機と処理 |
|---|---|---|
| 表示ルート | 表示ツリー、入力・フォーカス、レイアウトの更新待ち、Composition との接続 | [ContentRoot::Close](../../dxaml/xcp/components/ContentRoot/ContentRoot.cpp#L243) に合わせて再入を防ぎ、Composition の接続、ルートとポップアップ、フォーカス資源、ツリーを順に解放して一覧から外す |
| UI スレッド | DispatcherQueue との接続、スレッド固有の XAML 状態、最終解放待ち | 最後のルートを閉じてもスレッド状態は残す。[新しい終了モデル](../../dxaml/xcp/dxaml/lib/WindowsXamlManager_Partial.cpp#L106) では `FrameworkShutdownStarting` で残るルートとスレッド固有資源を片付け、終了通知を出す |
| プロセス | 不変の型表、共有ファクトリ、共有キャッシュ | [最後の利用スレッドを確認](../../dxaml/xcp/dxaml/lib/WindowsXamlManager_Partial.cpp#L542) して共有キャッシュを解放する。他スレッドが使用中の状態を消さない |

現行実装には旧終了モデルもある。サポート対象を確認するまでは、新モデルで観測した `Close` の動作を全構成に適用しない。[UI スレッドでの最終解放](../../dxaml/xcp/dxaml/lib/UIAffinityReleaseQueue.cpp#L59) はキューへの通知が拒否されても解放対象が残るようにする。終了時に同期的に処理できる経路を維持する。

**参照追跡。** ネイティブの `Grid`、C# のラッパー（RCW）、ラッパーを参照する `Grid.Tag` の管理オブジェクトで循環を作った。ネイティブ側で `Grid` を保持している間は強制 GC 後も 3 者が生存し、保持を外した後は 3 者とも回収された。`ITrackerOwner` のハンドル生成・設定・取得・クリア・削除も成功した。

この実験で使ったのは既存 WinUI の `IReferenceTracker` 実装と C#/WinRT の不透明な RCW。MUXC の `ReferenceTracker` と `ForwardRefToBaseReferenceTracker` は撤去対象とし、CLR と連携する機能は共通基底に一度だけ実装する。新基底での循環回収、C# 側での直接生成・外部派生、別スレッドからの最終解放、二つの UI スレッドの片方だけを終了する試験が残る。

## 8. レイアウトと描画

実際の `Grid` と `Border` に `Measure` と `Arrange` を明示的に実行した。子の幅をローカル値 70 からスタイル値 40 に戻すと、親の `DesiredSize.Width` と子の `ActualWidth` は両方とも 70 から 40 に変わった。

C++ から外部派生させた `FrameworkElement` では、単独で `Measure` を呼んだ場合のオーバーライド実行回数は 0 回だった。`Grid` に入れて親を計測すると 1 回呼ばれ、親子とも幅 37 になった。外部派生の `Panel` は単独でも同じ制約で 2 回計測して 1 回、`InvalidateMeasure` 後に再計測して計 2 回だった。[計測の判定](../../dxaml/xcp/core/core/elements/uielement.cpp#L4023) は自身と親がレイアウトに参加するか、前回の制約、無効化の状態を参照する。[Panel](../../src/controls/Panel/panel.h#L36) は自身がレイアウトに参加する。派生の検証には親に入れたケースも必要になる。

**実装方針。** [プロパティ変更](../../dxaml/xcp/components/DependencyObject/PropertySystem.cpp#L1959) から、計測・配置と、描画内容・境界の更新を個別に要求する。[レイアウト処理](../../dxaml/xcp/core/layout/LayoutManager.cpp#L223) はルート単位で再計測と再配置を調整し、制約が同じで変更のない要素を再利用する。列幅などの規則は各要素に置く。再入による再計測には反復上限と診断を残す。

[フレーム処理](../../src/runtime/Services/xcpcore.cpp#L6691) は必要に応じてレイアウトを再評価してから [描画ツリーを走査](../../src/runtime/Services/xcpcore.cpp#L7242) する。[独立した不透明度アニメーション](../../dxaml/xcp/components/elements/UIElementRenderWalk.cpp#L114) には専用の更新経路がある。プロパティごとに即座に全体を再計測・再描画する実装は避ける。二つの表示ルートで片方の幅だけを変えた場合の計測数、描画対象、Composition への反映とデバイス喪失後の復旧は表示環境で確認する。

## 9. ABI、XBF、Phone、Tabular、配布

**公開 API の一致だけでは一括切り替えの判定に足りない。** 既存バイナリは IID、vtable の順序、ファクトリと集約、ランタイムクラス名、登録先に依存する。さらにファイル名と関数名を指定してロードする経路がある。

| 対象 | 現行の依存先 | 切り替えまでに行うこと |
|---|---|---|
| 本体・Controls | [エクスポート](../../dxaml/xcp/dxaml/dllsrv/winrt/Microsoft.UI.Xaml.def)、[登録生成](../../controls/tools/CustomTasks/GenerateWinRTClassRegistrations.cs#L45)、[製品メタデータ](../../eng/productmetadata.props) | 旧 WinMD との契約差分を確認。旧アプリを再コンパイルせずに生成、外部派生、旧 XBF、テーマ、UI Automation を確認する |
| Phone の製品コード | [GetPhoneModule](../../dxaml/xcp/components/dependencyLocator/PhoneImports.cpp#L7) が DLL 名を指定。[DatePicker](../../src/controls/DatePicker/DatePicker_Partial.cpp#L824)、[TimePicker](../../src/controls/TimePicker/TimePicker_Partial.cpp#L560)、[ComboBox](../../src/controls/ComboBox/ComboBox_Partial.cpp#L1983) は `GetProcAddress` で関数を取得 | [選択処理](../../dxaml/phone/lib/SelectionExports.cpp) を本体から直接呼べるようにする。公開・プライベート登録と `.mui` を同時に移す |
| Phone のその他の入口 | [定義ファイル](../../dxaml/xcp/dxaml/dllsrv/exts/phone/Microsoft.UI.Xaml.Phone.def) に COM の入口 3 件、選択関数 3 件、[テスト用](../../dxaml/xcp/dxaml/lib/DxamlCoreTestHooks_Partial.cpp#L733) 2 件、[テレメトリ](../../dxaml/xcp/dxaml/lib/PLMIntegration.cpp#L469) 1 件 | テスト用関数とリソース解放、休止時の集計も移行。リポジトリ外で旧 DLL 名を指定する利用元の有無は別途確認する |
| Tabular | [IDL](../../src/projection/Microsoft.UI.Xaml.Controls.Tabular.idl#L12) の `MUX_PRERELEASE`、[製品メタデータ](../../eng/productmetadata.props#L58) と [パッケージ](../../eng/packaging/sdk/Microsoft.WinUI.csproj#L97) の `MUXFinalRelease`、[TableView の取り込み](../../controls/Tabular.ProjectImports.targets#L38) の `FeatureTableViewEnabled` | 公開範囲、ビルド対象、配布物をそれぞれ比較。名前空間外の型 とリソースも確認し、正式版にプレビュー型を追加しない |
| Charts | [外部から供給される WinMD と DLL](../../eng/productmetadata.props#L51) を存在時に取り込む | 本体にリンクするには提供元のソースか静的ライブラリが必要。外部バイナリを含む構成まで単一 DLL にできるかは未確定 |

Phone のエクスポートが `PRIVATE` でも、名前を指定した動的呼び出しは存在する。旧 DLL 名を必要とするサポート対象が残る場合、登録先の変更だけでは解決しない。利用元を移行するか、互換性を維持する範囲を決めるまで旧 DLL の削除を確定しない。

## 検証環境と次の実装順

- C++/WinRT `3.1.261203.4`、C#/WinRT `3.0.0-ci-actions.112.1`（[staging/3.0 のワークフロー](https://github.com/microsoft/CsWinRT/blob/b5ec6f04a35d8005df42e7db9668709b594fda25/.github/workflows/product.yml)、[実行 #112](https://github.com/microsoft/CsWinRT/actions/runs/48502014688)）。非公式 CI の取得物なので、長期の復元には固定版の保管か同じコミットからの再ビルドが必要。検証した nupkg の SHA-256 は `9270b76bfca48e339a08cf47f233704b53debb93e2fa6b33fb39cd4bdde7ca86`。
- .NET SDK `11.0.100`、`net10.0-windows10.0.26100.1`、`Microsoft.Windows.SDK.NET.Ref 10.0.26100.85-preview`。`.88-preview` との組み合わせでは `CSWINRTINTEROPGEN0055` が発生した。今回の最小構成では、投影をアプリと同じプロジェクトに含めた場合に `WinRT.Projection.dll` の読み込みに失敗した。`CsWinRTGenerateReferenceProjection=true` のプロジェクトを分け、アプリから参照して実行できた。
- JIT と Native AOT で最小コンポーネントとインストール済み WinUI の出力を照合し、JIT で C++ 仮想呼び出しだけに変えた比較も行った。これらは製品全体のビルド・配布試験とは別の検証である。

1. **共通基底と生成器。** 同じ基底で二つの派生型を生成し、実際の WinMD と XAML コンパイラを使って、C# の生成・外部派生・参照追跡まで通す。旧 XBF 番号と ABI の比較をこの時点で自動化する。
2. **値から描画まで。** `Grid` と `Border` の例を旧 XBF・バインディング・公開 API の三経路で再現する。次に `Button` で入力、`Handled`、コマンド、外部オーバーライドを通し、二つのルートで終了順と描画を比較する。
3. **残る利用元の移行と一括切り替え。** Phone と Charts の外部依存の確認は最初の段階から並行する。全構成で互換性を確認した後、DLL・登録・リソース・配布を一つの単位で切り替え、切り戻しも同じ単位にする。ツール、テスト、ビルド定義を含めて `dxaml/` の必要な機能をすべて `src/` に移し、参照がなくなった段階で旧ディレクトリを削除する。

## 追加調査

2026-12-13 · 前回と同じコミットと x64 環境で、残っていた四つの論点を調べた。[設計への反映](./new-arch.md) と [移行順・切り替え条件](./plan.md) は別にまとめた。

| 論点 | 今回確認した範囲 | 製品での判断 |
|---|---|---|
| 参照追跡 | 共通基底の試作で x64 JIT と Native AOT の計 10 ケースが成功 | 型ごとの転送を廃止する。複数オブジェクト、再入、並行解放は本体で再検証する |
| コード生成 | 実際の WinUI の WinMD を参照して 2 種類の XBF を生成し、読み込みと名前の接続を確認 | 同一コンポーネント内の基底と外部基底で、接続用インターフェイスを実装する位置を分ける |
| 複数ルート | 2 UI スレッド、計 4 ウィンドウで順次終了と同時終了を各 5 回実施。70 回の描画結果と 20 回のスレッド終了通知を確認 | ルート、スレッド、共有キャッシュの寿命を分ける |
| Phone と Charts | リポジトリ外の登録 31 型、公開ビルドの指定パッケージとリンク時の依存を確認 | 旧マニフェストを含む配布方法を検証する。Charts を本体にリンクできる成果物の提供は未確認 |

### A. 共通基底に参照追跡を実装する

前回はインストール済み WinUI の `Grid` を使った。今回は小さな WinRT コンポーネントを別途作り、C++/WinRT が生成した実装基底に直接 `IReferenceTracker` と `ITrackerOwner` を追加した。C++/WinRT `3.1.261203.4` と C#/WinRT `3.0.0-ci-actions.112.1` を使った。試作の宣言を抜粋する。

```cpp
struct Shared : LifetimeProbe::implementation::RootT<
    Shared, ::IReferenceTracker, ::ITrackerOwner> {
    // 追跡対象の参照、ハンドル、CLR からの参照通知をここで管理する。
};

struct Node : LifetimeProbe::implementation::ItemT<Node, Shared> {
    hstring Label() { return L"native"; }
};
```

`Root` と `Item` は検証用の型名。`Node` には参照数の管理や転送を追加しなかった。基底で追跡ハンドルの生成、設定、安全な取得、クリア、削除、再生成を行い、ハンドルの参照先から C# のラッパーを参照する循環を作った。CLR 側のコールバック、弱参照、基底のデストラクターを観測した。

| 生成経路 | 保持した側 | GC 後の生存状態の推移 | JIT / Native AOT |
|---|---|---|---|
| C# `new Item()` | ネイティブ | `111 → 111 → 100 → 000` | 両方成功 |
| C# `new Item()` | C# | `111 → 111 → 100 → 000` | 両方成功 |
| ネイティブの `Provider.GetItem()` | ネイティブ | `111 → 111 → 100 → 000` | 両方成功 |
| ネイティブの `Provider.GetItem()` | C# | `111 → 111 → 100 → 000` | 両方成功 |
| C# の `Item` 派生型 | 集約した外側の COM 参照 | `111 → 000` | 両方成功 |

3 桁は順にネイティブ実装、C# のラッパー、管理オブジェクトの生存を表す。通常の 4 経路では両側で保持し、片側を外し、さらに追跡済みの内部参照だけを残し、最後にその参照も外した。`100` では内部参照がある限りネイティブ実装が生存し、管理側の循環は回収された。外部派生は外側の参照を保持・解放する 2 段階で調べ、公開 `IUnknown` が外側と一致し、非委譲の内側とは異なることも確認した。全ケースでデストラクターは 1 回だった。

**適用限界。** 試作はプロセスごとに追跡対象 1 個、ハンドル 1 個で、観測用の管理変数を持つ。非集約時は生存を確保したうえで指定版の `Release` の戻り値から一時保持分を除き、既知の参照数と比較した。この計測方法を一般の COM 契約として採用してはいけない。外部集約の経路ではこの比較を使わない。複数の所有者、ネイティブ同士の循環、GC 中の最終解放、イベント引数とリソースの再公開が製品側の残る試験になる。

### B. WinMD、XAML コンパイラ、プロパティの接続

Windows App Runtime 1.8（`8000.994.2142.0`）のインストール済み `Microsoft.UI.Xaml.winmd` と Windows SDK `10.0.26100.0` を参照し、`midlrt` で `ArchProbe.winmd` を作った。C++/WinRT `3.1.261203.4` と `Microsoft.WindowsAppSDK.WinUI 2.7.0` の `XamlCompiler.exe` を使い、両パスで生成したヘッダー、型情報、XBF を組み合わせた。実行先には EXE、Bootstrap DLL、`View.xbf` を置き、ソース XAML は置かなかった。DP アクセサーのテンプレートは生成器の出力を想定して手書きした。

| 構成 | 観測結果 |
|---|---|
| `View : UserControl`（外部基底） | `View.xaml.g.h` が `IComponentConnector` を追加。XBF の `x:Name="Action"` が子のボタンと一致し、幅は 72 |
| `View : Shell : UserControl`（同一コンポーネントの基底） | `View.xaml.g.h` は `Shell` を実装基底に指定。型プロバイダーがない構成では `Shell` を解決できず `0x802B000A` |
| 同上、生成した型情報をアプリの `IXamlMetadataProvider` から返す | 子のボタンを幅 72 で生成できた。`Shell` に接続処理がないと `Action()` は子を参照しなかった |
| 同上、`Shell` で `IComponentConnector` を実装 | 仮想の `Connect` と `GetBindingConnector` を経て、`Action()` が実際の子と一致 |

[Pass 1 のテンプレート](../../src/tools/xamlcompiler/BuildTasks/Microsoft/Xaml/XamlCompiler/CodeGenerators/CppWinRT/CppWinRT_PagePass1.tt#L32) が `HasInComponentBase` でこの 2 通りを選ぶ。[Pass 2](../../src/tools/xamlcompiler/BuildTasks/Microsoft/Xaml/XamlCompiler/CodeGenerators/CppWinRT/CppWinRT_PagePass2.tt#L94) は型引数を固定して明示的にインスタンス化する。試作で派生側だけに追加のインターフェイス引数を渡すと、C++/WinRT の静的検査が `C2338` で失敗した。生成済みヘッダーを直接編集せず、基底が提供する接続機能と派生側が必要とする機能を生成時に照合する。

外部基底と同一コンポーネント内の基底を使う成功例をそれぞれ 3 回実行した。後者は基底・派生の `IUnknown` が一致し、型プロバイダーが呼ばれた。両構成で `Amount(73)` を `GetValue` から、`SetValue(84)` を `Amount()` から読み戻せた。通知は 2 回。XBF の生成成功だけでは名前が接続されたか分からないため、名前で取得した要素とツリー上の要素の同一性をチェックする。

**終了時の不具合。** 外部基底の試作で DP を関数内の静的変数に持たせたところ、検証処理の完了後に `0xC0000005` で終了した。明示的に解放できる格納先に変更し、XAML の終了前に参照を外すと正常終了した。障害箇所の特定までは行っていない。生成器は不変の型定義と実行時の COM 参照を区別し、後者を解放する処理を必ず生成する。複数スレッドで共有する場合は他の利用者がいないことも確認する。

#### 生成器の試作と自動判定の範囲

**既存の入力。** [NavigationView の IDL](../../src/runtime/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView.idl#L198) は `OpenPaneLength` の既定値 320 と補正関数を宣言している。現行のビルド は DP の生成に加工前の WinMD を渡し、型情報の生成には別の WinMD を使う。一方、[Button.Flyout](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlOM/Model/Microsoft.UI.Xaml.Controls.cs#L1095) をビジュアルツリーから除外する指定は C# モデルにある。この指定を IDL の内部属性に移せるかを調べた。

上記の Windows App Runtime 1.8 の `Microsoft.UI.Xaml.winmd` を `System.Reflection.Metadata` で読んだ。WinRT クラス上の静的な `DependencyProperty` 型の `XProperty` は 1,847 件あり、すべて getter のみだった。インターフェイス上の同じ宣言は重複計上していない。

| 同じクラスの宣言 | 件数 | 生成時の注意点 |
|---|---:|---|
| インスタンスプロパティ `X` | 1,721 | うち 125 件は `X` 自体にも公開 setter がない。 |
| 静的な `GetX(target)` | 125 | 119 件で対象型と値の型が `SetX` と一致。残る 6 件には `SetX` がない。対象の宣言型は `DependencyObject` のほか `UIElement` や個別のコントロールなどもある。 |
| どちらもない | 1 | [RefreshVisualizer.InfoProviderProperty](../../src/runtime/Microsoft.UI.Xaml.Controls/PullToRefresh/RefreshVisualizer/RefreshVisualizer.idl#L64) は `MUX_PROPERTY_TYPE` で型を指定し、[実装側](../../src/controls/PullToRefresh/RefreshVisualizer/RefreshVisualizer.h#L27) にアクセサーを持つ。 |

これは公開シグネチャの集計であり、全 DP の件数や自動生成できた件数を示すものではない。集計外にも [Expander.TemplateSettings](../../src/runtime/Microsoft.UI.Xaml.Controls/Expander/Expander.idl#L33) など、対応する公開 `XProperty` を持たず、個々のプロパティに `MUX_PROPERTY_NEEDS_DP_FIELD` が付いたものが 6 件あった。型全体への指定もあるため、[既存の生成規則](../../controls/tools/CustomTasks/DependencyPropertyCodeGen.cs#L186) と属性を突き合わせる必要がある。インストール済みの WinMD に `Microsoft.UI.Xaml.CustomAttributes` の 8 型も含まれていた。既存の公開属性を一律には削除できない。

**手書きしたテンプレートを生成コードに交換した試験。** 前の外部基底の例に `Amount`、`Step`、`Flyout` の 3 個の DP を宣言し、同じツール構成で再ビルドした。

1. 同一の IDL を通常の設定と `/D MUX_BUILD_METADATA=1` で処理した。`IView` と `IViewStatics` の IID、6 個のプロパティの名前と型が一致した。新しい属性 2 型とその使用箇所は生成用の WinMD だけに現れた。プロパティと getter に重複する属性は同値なら一つにまとめた。
2. 小さな C# 生成器で `View.mux.g.h` と `View.factory.g.cpp` を出力した。別の出力先に再生成して両ファイルのハッシュが一致した。`Amount` を `Boolean` に変えて `Int32` の既定値を残した入力は、生成器がエラーとして拒否した。
3. `View.h` 側の宣言は `struct View : generated::ViewT<View> {};` だけにした。通常の WinMD から生成した C++/WinRT と XAML の出力を編集せずにリンクし、XBF だけを配置した実行環境で 3 回とも正常終了した。初期値は順に 17、0、`null`。`Step` の更新と `Flyout` の参照の同一性、`Amount` の 73 と 84 の相互読み出し、通知 2 回、名前付きの子の同一性と幅 72 を確認した。

この試作は外部 `UserControl` の動的 DP 登録を使い、生成対象もこの型と 2 種類の値に限定した。ツリーからの除外は生成フラグの確認まで。組み込み DP 表での実際の除外動作、添付プロパティの生成、同一コンポーネント内の基底との組み合わせ、製品全体の ABI とビルド時間は [移行時の検証対象](./plan.md#旧生成器の置き換え) とする。

### C. 複数の表示ルートと UI スレッド

インストール済みの WinUI 1.8 で、非表示の Win32 ウィンドウに `DesktopWindowXamlSource` を接続した。各ルートに色の異なる `Border` を配置した。親を設定した直後は `IsLoaded` や実際の幅がまだ反映されていない場合があるため、メッセージを処理しながら接続と初回レイアウトの完了を待った。

| 操作 | 確認したこと |
|---|---|
| UI スレッド 1 で A と B を開く | `XamlRoot` が異なる。A を幅 70 に変更しても B は 50 のまま |
| B を幅 60 にし、A を閉じる | B を幅 90 に変更でき、色が B のまま |
| B も閉じて C を作る | スレッドの終了通知はまだ 0 回。同じ `WindowsXamlManager` で C を幅 64 にできる |
| UI スレッド 2 で D を作る | D を幅 60、C を幅 80 に更新し、それぞれの色を取得できる |
| C を閉じて UI スレッド 1 のキューを終了する | 終了通知が 1 回。スレッド 2 の D を幅 100 に変更して描画できる |
| D と UI スレッド 2 を終了する | こちらも終了通知は 1 回 |

上記の順次終了を 5 回実施した。加えて両スレッドがそれぞれ最後のルートを閉じるまで待ち合わせ、両方の `ShutdownQueue` を同時に開始できる条件でも 5 回実施した。各回 7 回の `RenderTargetBitmap.RenderAsync` と `GetPixelsAsync` で対象の色とアルファを検査した。全 70 回の出力が期待値に一致し、各スレッドで終了通知を 1 回ずつ受けた。幅は `ActualWidth` で検証した。画面への提示、更新していないルートの再描画回数、デバイス喪失、内部ロックのすべての競合順序はこの実験では検証していない。

新実装ではルートの閉鎖を再入可能にし、閉鎖中のコールバックが別のルートに処理を送らないようにする。スレッド終了時は最終解放の通知を送れない場合にも所有者が解放待ちを処理する。[既存の共有キャッシュの終了処理](../../dxaml/xcp/dxaml/lib/WindowsXamlManager_Partial.cpp#L539) と同様に、最後の利用者の判定と解放の競合を防ぐ。

### D. Phone の外部利用と Charts の供給形態

**Phone はリポジトリ外に配布上の依存がある。** Microsoft の `windows-rs` の `reactor-setup`（`f1c1e66d`）で次を確認した。

- [配布対象ファイル](https://github.com/microsoft/windows-rs/blob/f1c1e66db8dabff1c21d6218e3dd68b1614484ba/crates/libs/reactor-setup/assets/runtime.txt#L22) に旧 DLL 名がある。[コピー処理](https://github.com/microsoft/windows-rs/blob/f1c1e66db8dabff1c21d6218e3dd68b1614484ba/crates/libs/reactor-setup/src/lib.rs#L135) は実在するファイルを一覧で絞り込むため、一覧への記載だけでは起動失敗を断定できない。
- [アプリ用マニフェスト](https://github.com/microsoft/windows-rs/blob/f1c1e66db8dabff1c21d6218e3dd68b1614484ba/crates/libs/reactor-setup/assets/app.manifest#L1000) は `Microsoft.UI.Xaml.Phone.dll` の下に 31 型を登録する。[セットアップ処理](https://github.com/microsoft/windows-rs/blob/f1c1e66db8dabff1c21d6218e3dd68b1614484ba/crates/libs/reactor-setup/src/lib.rs#L52) がこのマニフェストを利用する。手元の Windows App Runtime 1.8 x64 の AppxManifest と比較し、クラス名の集合に差はなかった。`Pivot`、`DatePickerFlyout`、`LoopingSelector`、画面遷移の型などが含まれる。
- ピッカーの 3 関数とテスト用の 2 関数は、公開 GitHub コード検索で各 25 件まで確認した。元リポジトリ、派生コピー、エクスポート一覧以外の製品呼び出しは確認できなかった。検索外のアプリや非公開の呼び出し元の有無は判定できない。

旧自己完結型アプリに旧 DLL 一式が同梱されている場合、そのまま動作するかと、旧マニフェストを残してランタイムだけを更新できるかは別の問題になる。旧アプリの新規配置・上書き更新、自己完結型の再構築、フレームワーク依存型を分けて調べる。サポート対象の旧マニフェストで型が生成できない場合は、一括切り替えを保留する。

**Charts はパッケージの版で内容が変わる。** [公開ビルドの指定](../../eng/Versions.props#L62) と [リポジトリの NuGet フィード](../../NuGet.config#L20) を確認し、`Microsoft.Internal.WinUIDetails` の取得物を比較した。

| バージョン | Charts に関する収録物 |
|---|---|
| `2.6.6-experimentalm2` | WinMD、MSBuild targets、x86・x64・ARM64・ARM64EC 用の DLL、LIB、PRI。実装ソースは含まれない |
| `2.10.0-preview.20260203.0` | Charts のファイルなし |
| `2.10.0-experimental.20260826.0` | ローカルの復元済みパッケージに Charts のファイルなし |

指定版の nupkg の SHA-256 は `c5dcf7db9bed0a0ff76fcff9c029d9020ca01a5d2573bb2a47b1acc4502762c0`。同梱の `Microsoft.UI.Xaml.Controls.Charts.targets` は実装先に DLL を指定し、DLL と PRI をコピーする。x64 のリンク試験では `__declspec(dllimport)` で宣言した `DllGetActivationFactory` の `__imp_DllGetActivationFactory` を同梱 LIB で解決でき、LIB を外すと `LNK2019` になった。これで確認できるのは DLL のインポートに使えることまでで、本体に実装を収録できる静的ライブラリの提供は確認できない。

[サンプルの説明](../../src/samples/apps/ChartApp/README.md#L17) には公開版に未収録との記載があるが、今回調べた指定版には収録されていた。サンプルが要求する全 API がこの版に存在するかは未確認。[FeatureChartsEnabled](../../controls/FeatureAreas.props#L292) は非正式版かつ WinMD が存在する場合のテスト条件で、[製品への取り込み](../../eng/productmetadata.props#L54) と DLL の存在条件も別途確認する。

[WinUIDetailsRepoLocation](../../eng/folderpaths.props#L183) は別リポジトリのビルド済み出力を指定できる。公開 GitHub で Microsoft 所有の同名リポジトリは確認できなかった。提供元の意思や再配布の可否は公開情報から確定できない。ソースまたは静的リンク用成果物と利用条件が確認できるまでは、Charts を含む構成の単一 DLL 化を完了扱いにしない。

## 実装開始前の確認

2026-12-13 · `f7f32300f` の作業ツリーを再確認した。[移行計画](./plan.md#実装の開始条件) では、上の調査後に決めた範囲に従い、Charts を外部コンポーネントとして維持する。Charts のソース取得は実装開始や製品切り替えの前提に含めない。

### 現行実装の規模と移行先

[Get-XamlSplitImplementations.ps1](../../eng/scripts/tools/Get-XamlSplitImplementations.ps1) を実行し、テンプレートの種類、ネイティブ型、WinRT 実装型の組で集計した。生成コードや手動の生成・クローン処理にある明示的な使用箇所が対象。

| テンプレート | 型の組 | 使用箇所 | 移行時に確認すること |
|---|---:|---:|---|
| `UnifiedFrameworkObject` | 486 | 501 | ピアの生成・切断、値の二重管理と再公開 |
| `UnifiedEventArgs` | 48 | 61 | イベント引数の寿命、送信元と配信順 |
| `RuntimeControlObject` | 11 | 11 | 二つの実装基底、手書き ABI とファクトリの解消 |
| 合計 | 545 | 573 | 異なる WinRT 実装型は 538 型 |

`Canvas`、`DoubleCollection`、`EventArgs`、`Popup`、`Rectangle`、`SolidColorBrush` の 6 型には複数のネイティブ型が対応する。例えばブラシは通常の `CSolidColorBrush` に 2 箇所、`CTransparentUnoptimizedBrush` に 1 箇所ある。型を一つ移したときも、対応するすべての生成経路を確認する。棚卸し対象外の手動登録や別のアダプターもあるため、上の数を全製品の進捗率の分母には使わない。

[Button の生成](../../src/runtime/Microsoft.UI.Xaml.Controls/Button/Button.cpp#L116) は [RuntimeControlObject](../../src/runtime/Microsoft.UI.Xaml/DependencyObject/RuntimeControlObject.h#L109) で一つのオブジェクトにまとめている。ネイティブ基底と COM 基底が残り、[公開](../../src/runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.cpp#L292) と [切断](../../src/runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.cpp#L1125) は既存のピア処理を通る。一方、[NavigationView](../../src/controls/NavigationView/NavigationView.h#L35) は `ReferenceTracker` と `NavigationViewProperties` を継承する。先行 2 型の完了判定では、共通の基底に加えて旧処理を呼ばなくなったことを確認する。

`git -c core.quotePath=false ls-files` の集計で `dxaml/` 以下は 13,259 項目。うち `eng/ci/test-payload/` が 6,879、`xcp/` が 6,310、残りが 70。目標のルート 4 ディレクトリと `dxaml/` を除くと、ほかの 13 ディレクトリにも 2,752 項目ある。サブモジュールは 1 項目として数えた。テスト、リソース、ビルド定義も各機能と一緒に移し、段階 4 で [最終配置](./new-arch.md#リポジトリ構成) と照合する。

### 比較基準に使えるデータ

- [生成済みの列挙値](../../dxaml/xcp/core/Parser/StableXbfIndexes.g.h#L16) と [変換先](../../dxaml/xcp/core/Parser/StableXbfIndexMapping.g.cpp#L19) に対し、CSV の名前、変換先、番号を照合した。型 989 件、プロパティ 2,492 件、[イベント](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableEventIndexes.g.csv) 342 件に不一致はなかった。メモリ上で `Button` の番号を 540 から 541 に変えたケースと `Button_Flyout` の変換先を `FrameworkElement_Width` に変えたケースは、どちらも不一致を検出した。照合の試行のみで、継続して実行するテストへの組み込みは段階 0a に残る。旧 XBF から [Button の 540](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfTypeIndexes.g.csv#L541) と [Button_Flyout の 1156](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfPropertyIndexes.g.csv#L1157) を解決するケースを先行試験に使える。
- [ETW メソッドの CSV](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableEtwMethodIndexes.g.csv#L130) は 881 行で、番号は 0～881、重複なし、130 が欠番。[既存の採番処理](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfIndexGenerator.cs#L277) はリストの要素数を返す。移行時は記録された番号を使い、欠番の維持と末尾への追加を試す。今回確認したのは入力表とソースまでで、製品ビルド時の衝突は確認していない。
- リポジトリには [条件付き XAML](../../dxaml/test/resources/res/native/framework/parser/PageWithConditionalXaml.xbf) などの XBF が 7 件ある。追跡対象の WinMD はコンパイラ試験用の 1 件のみ。製品の公開・プライベート WinMD は旧版のビルドから別途取得する。インストール済み WinUI 1.8 との比較だけでは、このブランチの契約を確定できない。

### ビルドと試験の準備

- **事前確認。** `Build.cmd product /i amd64chk /fake` を実行すると、[初期化の確認](../../eng/scripts/init.cmd#L170) で終了コード 1 になった。この作業先には `.tools/` がなく `packages/` も空だった。確認時の D ドライブの空きは約 19 GiB、C ドライブは約 422 GiB。[開発ガイド](../building/developer-guide.md#disk-space) はリポジトリを含む 1 構成の目安を約 80 GB としている。最初の製品ビルドには C ドライブ上の短いパスに同じコミットの作業先を用意する案が現実的。調査では初期化、製品ビルド、製品テストを実行していない。
- **旧版の再現。** 初回は [初期化](../building/developer-guide.md#initialize-cmd-or-powershell-with-support-for-vs-build-tools) に従い、同じコマンドプロンプトで `eng\scripts\init.cmd amd64chk` を実行してから [Build.cmd](../../Build.cmd#L163) を使う。`mux` は本体の早期確認用。`product` で本体と Controls をビルドし、`prodtest` でテストもビルドする。テストの実行は別途必要。通常設定と [`/muxfinal`](../../Build.cmd#L261) は出力とログを分ける。後者は正式版の条件を模擬するため、実際の配布物は別途検証する。
- **旧版と候補版のツール。** [製品の指定](../../eng/Versions.props#L104) は C++/WinRT `2.0.230706.1`、C#/WinRT `2.1.1`。調査日に NuGet.org で確認した [C++/WinRT](https://api.nuget.org/v3-flatcontainer/microsoft.windows.cppwinrt/index.json) には `3.1.261203.4` があり、[C#/WinRT](https://api.nuget.org/v3-flatcontainer/microsoft.windows.cswinrt/index.json) の公開 3.x は `3.0.0-preview.261104.1` までだった。[参照計上の修正を含む版](./winui-runtime-unification-plan.md#投影ツールの採用条件) で候補版の検証を進める。製品採用前に、修正を含むツールとランタイムを再現可能な形で固定する。
- **先に実行する既存試験。** [Button の別スレッド解放と親による保持](../../dxaml/test/native/external/controls/button/ButtonIntegrationTests.h#L28)、[弱参照を実装しない外部派生](../../dxaml/test/native/external/controls/button/ButtonIntegrationTests.h#L85)、[最終解放待ちの弱参照](../../dxaml/xcp/components/lifetime/unittests/WeakReferenceUnitTests.h#L23)、[追跡ハンドル](../../dxaml/test/native/external/framework/lifetime/abi_tests/TrackerHandleIntegrationTests.h#L28) を旧版と候補版で比較する。段階 2 以降は [NavigationView の視覚ツリー](../../src/runtime/Microsoft.UI.Xaml.Controls/NavigationView/NavigationView_ApiTests/NavigationViewTests.cs#L250) と [管理側の寿命](../../dxaml/test/managed/Lifetime/LifetimeTests.cs#L93) も使う。
