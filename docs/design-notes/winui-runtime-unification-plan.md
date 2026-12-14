# WinUI の実装統合と単一 DLL 化の計画

**コントロールを追加する人が書くのは、公開 IDL、型固有の C++ コード、必要な XAML とテストだけにする。** 既存の `Button` と新しい `NavigationView` を同じ MUXC 方式で実装し、どちらもクラス宣言から基底をたどれば、状態の所在と呼び出し先が分かるようにする。

[新アーキテクチャ](./new-arch.md) に沿って、共通基底から機能ごとに実装と検証を進める。プロパティの追加や入力処理の変更に必要な手書きコードと実行時の呼び出し経路を移行前後で比較する。製品の DLL・登録・配布は全段階の完了条件を満たした時点で一括して切り替え、切り戻すときも同じ版に揃える。

## 合意済みの範囲

- **`dxaml/` 配下の必要な機能をすべて `src/` に移行し、最終的にリポジトリ直下の `dxaml/` ディレクトリ自体を完全に削除する。** DXaml と Core の二層構造を解消し、`src/` では機能ごとに実装をまとめる。
- **公開型ごとに実装クラスを一つにする。** Core と DXaml に分かれた状態と動作を統合する。組み込み型は C++ で直接継承し、内部ピアの生成、検索、切断を廃止する。 [NavigationView の IDL](../../src/controls/NavigationView/NavigationView.idl) · [現在の実装](../../src/controls/NavigationView/NavigationView.h)
- **MUXC の `ReferenceTracker` を廃止する。** 弱参照、CLR の GC との連携、スレッドのチェック、最終解放は共通のランタイムが担う。
- **コード生成を統一する。** 公開 API の定義は手書き IDL に集約する。そこから得た WinMD を C++/WinRT、依存関係プロパティ、XAML メタデータの生成で共有し、型ごとの手書き ABI と公開 API の二重定義をなくす。
- **実装を一つの DLL に収録する。** `Microsoft.UI.Xaml.dll` が組み込み型の実装とファクトリを持つ。通常の起動、型の生成、終了処理はこの DLL 内で完結させる。
- **Controls と Tabular の DLL を同時に廃止する。** `Microsoft.UI.Xaml.Controls.dll` と `Microsoft.UI.Xaml.Controls.Tabular.dll` は転送専用のものも含めて生成・登録・配布を終了する。リポジトリ内で両 DLL を直接指定している呼び出しと配布設定は `Microsoft.UI.Xaml.dll` に移行する。
- **Tabular のプレビュー配布条件を維持する。** 現在 Tabular を提供する構成で本体にその実装を組み込む。正式版ではプレビュー専用の型を引き続き公開対象から除外する。
- **公開 WinRT ABI を維持する。** 公開クラス名と名前空間、IID、vtable、ファクトリ、外部派生用の COM 集約、本体の公開エクスポート、XBF の安定インデックスを保つ。公開 API の `AutomationPeer` とコントロールの関係も維持する。
- **Controls 以外の型も対象にする。** 共通基底、イベント引数、UI Automation、アニメーション、バインディング、リソース、テンプレート、ホスティングを含む。`Microsoft.UI.Xaml.Media.SolidColorBrush` や `Microsoft.UI.Xaml.Data.Binding` も現在の公開名前空間で参照できる。 [公開 IDL](../../dxaml/xcp/dxaml/idl/winrt/core/microsoft.ui.xaml.coretypes.idl)
- **最初に `Button` と `NavigationView` で共通基底を検証する。** `Button` の生成から最終解放までを先に通し、`NavigationView` も同じ `ContentControl` を継承させる。次に `SolidColorBrush` の遅延公開と再公開を扱う。
- **実装は依存順にコミットする。** 最後に `origin/main` にリベースする。今回の調査では製品ソリューションのビルドを対象外とした。単体実験、配布済み WinUI での結果、移行後の製品で確認する項目を区別する。

## 投影ツールの採用条件

| 対象 | 現行の指定 | 移行先と採用条件 |
|---|---|---|
| C++/WinRT | `2.0.230706.1` | [`3.1.261203.4`](https://www.nuget.org/packages/Microsoft.Windows.CppWinRT/3.1.261203.4) を基準に、本体と Controls、Tabular の ABI とファクトリを同じ版で生成する。 |
| C#/WinRT | `2.1.1` | .NET 10 以降向けに [PR #2662](https://github.com/microsoft/CsWinRT/pull/2662) を含む 3.x の配布パッケージを選ぶ。`3.0.0-preview.261104.1` には修正が入っていない。既存の .NET 8 と C#/WinRT 2.x の組み合わせも互換性試験に残す。 |

移行時に [共通のバージョン定義](../../eng/Versions.props)、[ルート](../../packages.config)、[Controls](../../src/controls/dll/packages.config)、[Tabular](../../src/controls/dll-tabular/packages.config) のパッケージ指定と、言語別の生成手順を揃える。C#/WinRT 3.x では生成ツール、Windows SDK の投影、`WinRT.Interop.dll`、`WinRT.Runtime.dll` のバージョンを揃え、投影を再生成して検証する。検証用にビルドした DLL は製品に混ぜない。

### 参照管理の検証結果

2026-12-12 に Windows x64 で確認した。ネイティブで生成したオブジェクトを初めて C# に渡すと、CLR がマネージドラッパー（RCW）の主参照を通知する。公開プレビュー版では C#/WinRT も同じ参照を通知していた。最小構成で実際の強参照が 4 本、追跡で把握した参照が 4 本になり、ネイティブのアプリが持つ 1 本を検出できなかった。[修正直前](https://github.com/microsoft/CsWinRT/commit/7650a461cb6ad5dace1a742fe2b074d601ea7550)と[修正直後](https://github.com/microsoft/CsWinRT/commit/6e28b31da457af2f0f5c0596c2b0f2320a975391)のソースからそれぞれランタイムをビルドし、同じ WinRT メソッドの戻り値を比較すると、修正後は 4 本のうち 3 本だけが追跡済みになった。C# の `new` では修正前から正しく数えられるため、WinUI 側で一律に 1 を引かない。

[CLR の通知](https://github.com/dotnet/runtime/blob/v10.0.0/src/libraries/System.Private.CoreLib/src/System/Runtime/InteropServices/TrackerObjectManager.cs#L43-L53) · [C#/WinRT の修正箇所](https://github.com/microsoft/CsWinRT/blob/6e28b31da457af2f0f5c0596c2b0f2320a975391/src/WinRT.Runtime/InteropServices/ObjectReference/WindowsRuntimeObjectReference.Initialization.cs#L427-L435) · [上流の回帰テスト](https://github.com/microsoft/CsWinRT/blob/6e28b31da457af2f0f5c0596c2b0f2320a975391/src/Tests/ObjectLifetimeTests/ObjectLifetimeTests.cs#L136-L206)

インストール済みの Windows App Runtime 1.8 でも、ツリーに接続していない `Grid` をネイティブ側で保持し、`Grid.Tag` にその `Grid` の RCW を参照する C# オブジェクトを設定した。保持中と解除後にそれぞれ第 2 世代の GC を 6 回実行し、UI キューとファイナライザーを処理した。

| C#/WinRT | ネイティブ側で保持中 | 保持解除後 |
|---|---|---|
| `2.1.1` と .NET 8 | 弱参照を解決でき、`Tag` を取得できた。 | RCW と `Tag` の値を回収できた。 |
| `3.0.0-preview.261104.1` と .NET 10 | 弱参照が失効し、RCW と `Tag` の値が早期に回収された。 | 失効したまま。 |
| 同プレビューのソースに #2662 の参照計上修正を適用 | 弱参照を解決でき、`Tag` を取得できた。 | RCW と `Tag` の値を回収できた。 |

プレビューの生成物に後続コミットの `WinRT.Runtime.dll` だけを組み合わせると、型階層の検索で `MissingMethodException` が発生した。表の修正版ではプレビューと同じソースに参照計上の修正だけを適用した。弱参照の失効とマネージド側の回収から、ネイティブの破棄回数までは判定できない。

別の単体実験では、C++/WinRT `2.0.230706.1`、`3.0.260818.1`、`3.1.261203.4` のいずれも、標準の弱参照を使って `final_release` で破棄を保留すると、既存の弱参照は失効し、新しく取得した弱参照は解決できた。派生型の `get_weak()` も共通の判定を通す試作では、破棄待ちの新旧の参照をともに無効にできた。

試作で弱参照の取得と最終解放を競合させた 256 件は、実際の `Microsoft.UI.Dispatching.DispatcherQueue` を使い、UI スレッドで各 1 回破棄できた。GC の参照数計測の直前と直後に外部参照を外すケースと、計測用の参照が最後の 1 本になるケースも検証した。後者では弱参照が失効し、走査を終えてから破棄できた。

## 移行後の実装

### 手書きするファイル

`src/controls/Button/` に `Button.idl`、`Button.h`、`Button.cpp`、`Button.xaml` とテーマリソースを置く。UI Automation の動作は `ButtonAutomationPeer` に記述する。`ButtonBase` と `NavigationView` もそれぞれのディレクトリで同じ構成を使う。レイアウトや描画の共通処理はランタイムから利用する。

以下は移行後の抜粋で、生成コードと型固有の処理の境界を示す。[現在の IDL](../../dxaml/xcp/dxaml/idl/winrt/controls/microsoft.ui.xaml.controls.controls.idl) から `Button` の宣言を `Button.idl` に移し、同じ名前空間と契約で一度だけコンパイルする。

```idl
namespace Microsoft.UI.Xaml.Controls
{
    [contract(Microsoft.UI.Xaml.WinUIContract, 1)]
    [webhosthidden]
    unsealed runtimeclass Button : Microsoft.UI.Xaml.Controls.Primitives.ButtonBase
    {
        [method_name("CreateInstance")] Button();
        Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase Flyout;
        static Microsoft.UI.Xaml.DependencyProperty FlyoutProperty{ get; };
    };
}
```

### 実装クラスと継承

`DependencyObject` → `UIElement` → `FrameworkElement` → `Control` → `ContentControl` を共通の C++ 基底とする。`ButtonBase` と `NavigationView` は `ContentControl` から分かれ、`Button` は `ButtonBase` を継承する。 [共通基底の IDL](../../dxaml/xcp/dxaml/idl/winrt/core/microsoft.ui.xaml.coretypes.idl) · [コントロールの IDL](../../dxaml/xcp/dxaml/idl/winrt/controls/microsoft.ui.xaml.controls.controls.idl)

```cpp
class ButtonBase :
    public winrt::implementation::ButtonBaseT<ButtonBase, ContentControl>,
    public ButtonBaseProperties
{
protected:
    virtual void OnClick();

private:
    InputState m_inputState{};
};

class Button :
    public winrt::implementation::ButtonT<Button, ButtonBase>,
    public ButtonProperties
{
public:
    Button();
    winrt::AutomationPeer OnCreateAutomationPeer() override;
    void OnPointerExited(winrt::PointerRoutedEventArgs const& args) override;

protected:
    void OnClick() override;
    virtual void OpenAssociatedFlyout();

private:
    void RaiseInvokeAutomationEventIfNeeded();
    bool m_suppressFlyoutOpening{};
};

class NavigationView :
    public winrt::implementation::NavigationViewT<NavigationView, ContentControl>,
    public NavigationViewProperties
{
public:
    NavigationView();
    void OnApplyTemplate() override;
    winrt::Size MeasureOverride(winrt::Size const& availableSize) override;

private:
    tracker_ref<winrt::Button> m_paneToggleButton{ this };
};
```

`ButtonT` の第2引数には手書きの `ButtonBase` 実装クラスを渡す。生成コードが `IButton` の ABI を提供し、同じオブジェクトが基底のインターフェイスにも応答する。`ButtonProperties` は生成したアクセサーを提供する。`Flyout` の値は継承した `DependencyObject` のプロパティストアに一度だけ保持する。 [直接継承の参考例](../../src/controls/NavigationView/NavigationViewItem.h) · [基底の仮想関数](../../src/controls/NavigationView/NavigationViewItemBase.h)

```cpp
void Button::OnClick()
{
    RaiseInvokeAutomationEventIfNeeded();
    ButtonBase::OnClick();
    OpenAssociatedFlyout();
}

void Button::OnPointerExited(winrt::PointerRoutedEventArgs const& args)
{
    m_suppressFlyoutOpening = false;
    ButtonBase::OnPointerExited(args);
}
```

`ButtonBase::OnClick` が操作音を要求し、`OriginalSource` を設定して `Click` を送出し、コマンドを実行する。`Button` はその後で `Flyout()` を読み、再表示を抑止するか判断する。ハンドラーがボタンをツリーから外す場合もこの順序を保つ。`AppBarButton` は `OpenAssociatedFlyout` をオーバーライドして、オーバーフロー時にサブメニューとして開くかを決める。 [現在のクリック処理](../../src/controls/ButtonBase/ButtonBase_Partial.cpp) · [AppBarButton の動作](../../src/controls/AppBarButton/AppBarButton_Partial.cpp)

### 組み込み型とアプリからの派生

組み込み型のオーバーライドは基底に仮想関数を用意し、基底の処理を呼ぶときは `ButtonBase::OnPointerExited(args)` のように呼び先を指定する。外部アプリがオーバーライドできる公開メソッドでは、外側の実装への呼び出しと、その実装からの基底呼び出しを区別して再帰を防ぐ。

| 生成する型 | 基底の生成方法 | 確認すること |
|---|---|---|
| 組み込みの `Button` | `ButtonBase` を C++ の基底として直接構築する。 | ファクトリと XAML/XBF のどちらからでも、状態と参照追跡の所有者が一つになる。 |
| 組み込みの `NavigationView` | `ContentControl` を C++ の基底として直接構築する。 | テンプレート適用、レイアウト、イベント処理が同じオブジェクトの基底を使う。 |
| プレビュー版の `TableView` | `Control` を C++ の基底として直接構築する。 | 既存の XAML から列と行を生成でき、Tabular のテーマと文字列が解決できる。 |
| アプリ独自の `Button` 派生型 | 公開ファクトリが `pOuter` を受け取り、非委譲の `ppInner` を返す。 | 公開インターフェイスの `IUnknown` が外側と一致し、非委譲の内側の識別子が外側と異なる。 |

## ReferenceTracker の廃止と寿命管理

[現在の `ReferenceTracker<D, ImplT>`](../../src/controls/inc/RuntimeClassHelpers.h) は `m_inner` が空だと `IDependencyObjectFactory` を呼び、内側のオブジェクトから参照追跡機能を得る。`DependencyObject` 自身にこの経路を適用すると生成が再帰する。移行後は `DependencyObject` 自身が追跡に参加し、派生クラスはその機能を継承する。`ReferenceTracker` と `ForwardRefToBaseReferenceTracker` は全利用箇所の移行後に削除する。

| 現在の処理 | 移行後の担当と動作 |
|---|---|
| `GetInner()`、`GetBase<T>()` による基底の取得 | 組み込みの基底を直接呼ぶ。`AutomationPeer` の[基底呼び出し](../../src/controls/Expander/ExpanderAutomationPeer.cpp)も対象にする。 |
| 型ごとの `QueryInterface` の転送 | C++/WinRT にインターフェイスの解決を任せる。共通基底で外部派生時の委譲と `IReferenceTrackerExtension` の公開条件を扱い、参照カウントを管理する側だけがこの拡張を提供する。 |
| 内側から取得する `ITrackerOwner` | 追跡対象の所有者がハンドルの作成、設定、安全な取得、破棄を提供する。`tracker_ref<T>` は所有者の状態に直接アクセスする。`ITrackerHandleManager` の転送層と `m_trackerOwnerInnerNoRef` を廃止する。 |
| `IReferenceTracker` による参照の列挙 | 共通の追跡処理がプロパティ、ツリー、イベント、`tracker_ref` が保持する参照を GC に伝える。CLR との連携と、一時切断中に安全に参照を取得できるかの判定を保つ。 |
| `IWeakReferenceSource` の転送 | 公開型の `winrt::weak_ref<T>` と実装型の `get_weak()` が同じ公開期間の弱参照を使う。基底と派生型の両方で取得経路を統一する。 |
| `abi_enter()` と `final_release()` | 共通基底がスレッド制約を確認する。UI スレッドでの解放が必要なら最終破棄をキューに移し、キューが終了中で登録できない場合も終了処理が一度だけ引き取る。 |

### 参照の所有者

以下の例では、`src/runtime/lifetime/` が提供する内部データを `LifetimeState` と呼ぶ。ハンドル、追跡で把握した参照数、弱参照の状態を所有者に組み込む。`tracker_ref<T>{ this }` は `Lifetime()` でこの状態を参照し、最初に値を設定した時点でハンドルを確保する。例では各インターフェイスのメソッドを省略する。

```cpp
class DependencyObject :
    public winrt::implementation::DependencyObjectT<
        DependencyObject, ::ITrackerOwner, ::IReferenceTracker, ::IWeakReferenceSource>
{
public:
    virtual `DependencyObject() = default;
    void abi_enter() const;
    static void final_release(std::unique_ptr<DependencyObject> self) noexcept;

    LifetimeState& Lifetime() noexcept { return m_lifetime; }
    winrt::IInspectable GetValue(winrt::DependencyProperty const& property);
    void SetValue(winrt::DependencyProperty const& property,
                  winrt::IInspectable const& value);

private:
    LifetimeState m_lifetime;
    PropertyStore m_properties;
};
```

`DependencyObject` を継承しない型にも参照追跡が必要な場合がある。例えば [NavigationViewItemInvokedEventArgs](../../src/controls/NavigationView/NavigationViewItemInvokedEventArgs.h) は `InvokedItem` などを `tracker_ref` で保持する。このような型では、生成コードが `tracker_ref` より先に `LifetimeState` を構築し、所有者のインターフェイスに接続する。`LifetimeState` は所有者の一部として寿命を共にする。独立した `IUnknown` や参照カウントを持たず、追跡用の `DependencyObject` も作らない。

### GC の走査と参照数

組み込み型は `winrt::implements` の強参照カウントを基底から派生まで共有する。`LifetimeState` は `AddRefFromTrackerSource` と `ReleaseFromTrackerSource` の通知、ツリーなどの内部所有に合わせて既知の参照数を更新する。破棄のために別のネイティブ参照カウントを設けない。

1. GC の走査中は追跡対象の変更と弱参照からの取得を同期する。ウィンドウなど明示的なルートに加え、外部から使用中のオブジェクトを探す。
2. 非集約の組み込み型では、公開時に用意した内部弱参照から計測用の強参照を 1 本取得する。失効済みなら処理を終える。この強参照を保持したまま `AddRef()` と `Release()` を対で呼び、`Release()` の戻り値から計測用の 1 本を引く。実数が既知の参照数を上回る場合は、そこから到達できる対象を保護する。
3. 計測用の保持を解除する。これが最後の参照なら未処理の解放として引き取り、GC の走査やロック保持中にアプリのコードやデストラクターを実行しない。

この計測方法は指定版の C++/WinRT が返す値に依存するため、バージョン更新時に再検証する。任意の COM オブジェクトの `Release()` に同じ保証はない。集約では [`IReferenceTrackerExtension` の契約](../../dxaml/xcp/components/lifetime/lib/ComposingTrackerExtensionWrapper.cpp) がある場合だけ外側の実参照数を使用する。マネージドの外側は [`IReferenceTrackerTarget`](../../dxaml/xcp/components/lifetime/lib/ComposingTrackerTargetWrapper.cpp) と CLR の到達性判定に従う。

### 生成から最終解放まで

1. **構築する。** 基底から派生型まで一度だけ初期化する。派生型の `tracker_ref` が使われる前に所有者を準備し、外部派生では外側の構築が完了する前の委譲呼び出しを避ける。
2. **公開する。** アプリがインターフェイスを必要とする時点で同じ実装を WinRT から参照可能にする。初期化や公開に失敗したら登録済みのトラッカーとハンドルを解除する。`Button` は親が保持している間、同じ `IUnknown` と有効な弱参照を保つ。
3. **弱参照を解決する。** GC による一時切断からは復帰できる。通常時は既知のインターフェイスで強参照を確保し、要求された `QueryInterface` を呼ぶ。失敗や再入があっても一時参照を通常の `Release` で解放する。
4. **最終解放を確定する。** 以後は新旧どちらの弱参照も解決できない。UI スレッドへの移送が必要ならスレッドごとの未処理リストに所有権を移してから `DispatcherQueue` に通知する。通知に失敗しても所有権はリストに残る。
5. **終了時に処理する。** 通常の通知と終了処理のどちらか一方がリストから取り出して破棄する。生存中のオブジェクトは UI 依存の資源をスレッド終了前に切り離す。派生型の `tracker_ref` の破棄が終わるまでハンドルの所有者を有効に保つ。

[現在の参照管理](../../dxaml/xcp/components/lifetime/lib/WeakReferenceSourceNoThreadId.cpp) · [tracker_ref の実装](../../src/controls/inc/tracker_ref.h) · [CLR と XAML の循環参照](./xaml-object-lifetime.md) · [弱参照の回帰テスト](../../dxaml/xcp/components/lifetime/unittests/WeakReferenceUnitTests.cpp)

## コード生成の統一

公開型の名前、継承関係、メンバー、契約、属性を手書き IDL に一度だけ定義する。ランタイム、Controls、対象構成の Tabular で MIDL の処理を分けても、組み込みの基底型と派生型は同じ C++/WinRT コンポーネントの実装対象に含める。例えば `Button` を生成するとき、`ButtonBase` を外部参照として扱うと、実装クラスを直接継承するためのコードが得られない。

```mermaid
flowchart TD
    IDL["手書きの公開 IDL"] -->|MIDL| MD["構成ごとの WinMD"]
    MD --> CPP["C++/WinRT 3.x"]
    MD --> CS["C#/WinRT 3.x"]
    CS --> MANAGED[".NET 10 以降向けの投影"]
    MD --> DP["依存関係プロパティの生成"]
    MD --> META["ランタイムと XAML のメタデータ生成"]
    INTERNAL["内部の格納方法・フラグ・既定値"] --> META
    INTERNAL --> DP
    STABLE["既存の XBF 安定インデックス"] --> META
    CPP --> ABI["Button.g.h・ファクトリ・module.g.cpp"]
    DP --> PROPS["Button.properties.h / .cpp"]
    META --> TABLES["型・プロパティ・生成関数・XBF の対応表"]
```

- **ABI とファクトリ。** `ButtonT` が提供する `IButton` と、ファクトリ側の `IButtonFactory`、`IButtonStatics` の実装を生成する。外部派生時の `CreateInstance` の動作、`IActivationFactory::ActivateInstance` の成否、スレッド制約、失敗時の HRESULT と出力引数を現行と照合する。標準生成コードで差が出る箇所は共通のファクトリ処理で補う。 [現行のファクトリ](../../src/controls/Button/Button.cpp) · [アクティベーションの共通処理](../../dxaml/xcp/dxaml/lib/comTemplateLibrary.cpp)
- **弱参照。** 派生型の `winrt::implements` が導入する `get_weak()` は基底の同名メソッドを隠す。各実装型の生成テンプレートから共通の弱参照取得処理を呼ぶ。これにより、公開型と実装型のどちらを使う場合も一時切断と最終解放の判定を共有できる。
- **依存関係プロパティ。** [DependencyPropertyCodeGen](../../controls/tools/CustomTasks/DependencyPropertyCodeGen.cs) を拡張し、アクセサー、静的プロパティ、変更通知、初期化と終了処理を生成する。基底と派生で同名の `EnsureProperties` や `ClearProperties` は生成側で対象を明示する。 [NavigationView の生成例](../../src/controls/Generated/NavigationView.properties.cpp)
- **メタデータ。** WinMD から決まらない格納方法や `IsExcludedFromVisualTree` などの内部情報だけを型名とメンバー名に対応付ける。公開シグネチャを [XamlOM の C# モデル](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlOM/Model/Microsoft.UI.Xaml.Controls.cs)に再記述する必要をなくす。既存の XBF 番号は固定し、削除済みの番号を再利用しない。 [現在の生成範囲](./codegen.md)

### Button.Flyout を一度だけ定義する

1. `Button.idl` の `Flyout` と `FlyoutProperty` から `ButtonProperties::Flyout()`、セッター、`FlyoutProperty()` を生成する。`IButtonStatics` もこの静的アクセサーを使う。
2. 組み込みの `Button_Flyout` は既存の `KnownPropertyIndex::Button_Flyout` から解決する。同じ名前で `DependencyProperty::Register` を再度呼ばない。動的登録が必要なプロパティだけ従来の [MUXC の登録処理](../../src/controls/inc/CppWinRTHelpers.h)を使う。
3. アプリのセッター、XAML/XBF、`SetValue(Button::FlyoutProperty(), value)` が同じ値を更新し、変更通知を重複させない。`Button::OpenAssociatedFlyout` は `Flyout()` からその値を取得する。ツリーへの追加と削除に伴う Flyout の処理は `Button` が引き継ぐ。 [現在の Enter / Leave](../../src/controls/ButtonBase/ButtonBase_Partial.cpp)
4. 既存の XBF で [Button の型番号 540](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfTypeIndexes.g.csv) と [Button_Flyout のプロパティ番号 1156](../../dxaml/xcp/tools/XCPTypesAutoGen/XamlGen/StableXbfPropertyIndexes.g.csv) を同じ公開型とプロパティに解決できることを確認する。

### WinRT と XAML/XBF の生成経路

現在の `Button` には [RequiresPeerActivation](../../dxaml/xcp/components/metadata/StaticMetadata.g.cpp) が設定される。[XamlTypeToken::FromType](../../dxaml/xcp/core/Parser/XamlTypeTokens.cpp) は `tpkManaged` を選び、[XamlParserCallbacks](../../dxaml/xcp/dxaml/lib/XamlParserCallbacks.cpp) が `ActivationAPI::ActivateInstance` を呼ぶ。このため [XamlNativeRuntime](../../dxaml/xcp/core/Parser/XamlNativeRuntime.cpp) の生成関数だけを差し替えても、ピアへの依存が残る。

移行した組み込み型には、メタデータから手書き実装を直接構築する生成関数を一つ割り当てる。WinRT ファクトリ、XAML/XBF、内部生成の各入口がこれを使う。XAML/XBF では必要になるまで WinRT への公開を遅らせる。`RequiresPeerActivation` による振り分けは移行した型から外し、外部型の解決と `ISupportInitialize` の初期化順は維持する。現行の[メタデータテスト](../../dxaml/xcp/components/metadata/unittests/MetadataUnitTests.cpp)も生成経路の変更に合わせて更新する。

## 現状

- `f7f32300f` 時点で、Button 系など11型は `RuntimeControlObject` で公開と最終破棄を管理する。依然としてネイティブ側と WinRT 側の二つの基底を継承し、共通の初期化と終了処理は `OnManagedPeerCreated` と `DisconnectFrameworkPeerCore` を通る。 [共通オブジェクト](../../src/runtime/DependencyObject/RuntimeControlObject.h) · [公開処理と終了処理](../../src/runtime/DependencyObject/DependencyObject.cpp)
- 入力状態は `ButtonBase`、Flyout の再表示抑止は `Button` の手書き実装に移った。`IButton` は C++/WinRT のアダプターから `DirectUI::Button` に転送し、`IButtonFactory` と `IButtonStatics` は手書きの ABI 実装が担当する。最終解放を待つ間の参照取得には `4c868a7c1` で回帰テストを追加した。このリポジトリの `Button` の回帰テストは今回実行していない。 [Button の実装](../../src/controls/Button/Button.cpp) · [入力状態](../../src/controls/ButtonBase/ButtonBase_Partial.h) · [弱参照テスト](../../dxaml/xcp/components/lifetime/unittests/WeakReferenceUnitTests.cpp)
- コピー・切り取り・貼り付けと画像読み込みのイベント引数6型を単一実装に移した。WinRT 引数をそのまま配信する経路は非ルーティングイベント向けで、バブリングとトンネリングは旧経路に依存している。 [イベント配信](../../dxaml/xcp/core/inc/eventmgr.h)
- 旧テンプレートで確認できるネイティブ型と WinRT 実装型の組は486件、イベント引数の組は48件。手動登録や別のアダプターを含む残存箇所は調査対象に含める。 [棚卸しスクリプト](../../eng/legacy/tools/Get-XamlSplitImplementations.ps1)

## 実装の移行順

1. **生成対象とツールを決める。** 移行前の公開 WinMD、XBF の番号、アクティベーションの契約を比較用に残す。`DependencyObject` から `Button` と `NavigationView` までを同じ実装対象にし、C++/WinRT 3.x で実装基底とファクトリを生成する。移行済みの型を旧生成器の出力から除外し、型とファクトリの重複を検出する。C#/WinRT 2.x と修正済み 3.x の検証アプリは別々に用意する。
2. **共通基底を統合する。** `src/runtime/lifetime/` に参照追跡、弱参照、最終解放を実装し、`DependencyObject` とイベント引数の両方で確認する。`DependencyObject` にプロパティストアを集約し、`UIElement`、`FrameworkElement`、`Control`、`ContentControl` の順に入力、ツリー、レイアウト、テンプレート、コンテンツの状態を各基底に移す。移行済みの型に個別の転送クラスを増やさない。
3. **Button の生成から最終解放までを移行する。** `ButtonBase` に入力とコマンド、`Button` に Flyout と UI Automation の処理を移す。`ButtonInterface`、`ButtonWithInterface`、手書きの `ButtonFactory`、`RuntimeControlObject<CButtonBase, ButtonWithInterface<Button>>` を外す。`AppBarButton` などが参照する基底も切り替え、最後の利用箇所がなくなったら `CButtonBase` と旧 `DirectUI` 実装を削除する。 [現行の基底](../../src/controls/ButtonBase/ButtonBase.h) · [現在の二重継承](../../src/runtime/DependencyObject/RuntimeControlObject.h)
4. **NavigationView で共通化を確認する。** `ContentControl` を直接継承し、テンプレート適用、計測、キーボード操作、選択変更を確認する。`NavigationViewItemBase` とその派生型、イベント引数、AutomationPeer でも `ReferenceTracker` への依存を解消する。
5. **他の型とイベント配信に広げる。** `SolidColorBrush` で再公開を扱う。ルーティングイベントでは元の送信元、`Handled`、バブリング、トンネリング、同期・非同期の順序を保つ。残りのコントロール、レイアウト、UI Automation、アニメーションとリソース、バインディングとテンプレート、ホスティングを依存順に移行する。
6. **旧経路を削除する。** 棚卸しに加え、手動登録、内部生成、クローン、イベント配信、終了処理も調べる。全利用箇所の移行後に `RuntimeControlObject`、`UnifiedFrameworkObject`、`UnifiedEventArgs`、MUXC の `ReferenceTracker` と転送マクロ、Core/DXaml のペアを出力するテンプレートと生成処理を削除する。旧コードを再生成するビルド設定も外す。
7. **`dxaml/` を完全に削除する。** 各機能の移行と並行してビルド定義、ツール、テストの参照先を切り替える。必要な機能がすべて `src/` で動作し、旧パスへの依存がなくなった段階で、`dxaml/` をディレクトリごと削除する。

### SolidColorBrush の再公開

再公開できる場合に限り、内部で必要なブラシのデータを保持し、WinRT への公開ごとに新たな COM オブジェクトと弱参照の発行元を用意する。旧トラッカーの登録は再公開前に解除する。以前の弱参照は失効したままにし、同じ公開期間中の一時切断からは復帰できる。外部集約したインスタンスは再公開しない。 [弱参照の状態](../../dxaml/xcp/components/com/inc/WeakReferenceImpl.h) · [現在の再公開処理](../../src/runtime/DependencyObject/UnifiedFrameworkObject.h)

通常生成、クローン、内部の透明ブラシを対象に含める。プロパティ変更コールバックなどを持つと参照追跡への参加状態が変わるため、再公開の可否は現在のインスタンス単位の条件を維持する。 [ブラシの生成経路](../../dxaml/xcp/core/core/elements/SolidColorBrush.cpp) · [追跡への参加条件](../../src/runtime/DependencyObject/CDependencyObject.cpp)

## `dxaml/` から `src/` への移行範囲

`dxaml/xcp/dxaml/` と `dxaml/xcp/core/` に加え、`dxaml/` 配下の残りの実装、開発ツール、テスト、ビルド設定も対象にする。各機能の移行時に必要なソースとデータを次のように整理し、重複した実装と不要になった生成処理は廃止する。

| 現在の場所 | `src/` での配置案 |
|---|---|
| `dxaml/xcp/` のコントロール、共通基底、`dxaml/phone/` の実装と IDL | コントロール固有の処理、IDL、テーマは `src/controls/` の各型へ、共通基底、寿命管理、メタデータは `src/runtime/` へ統合する。 |
| `dxaml/xcp/` の描画、レイアウト、入力、XAML パーサー、ホスティング、プラットフォーム連携 | `src/` 配下で機能ごとにまとめる。`src/dxaml/` に旧階層を再現しない。 |
| `dxaml/xcp/tools/` とコード生成の入力データ | 必要な生成器、XBF ツール、安定インデックスの対応表を `src/` 配下の生成処理と一緒に管理する。 |
| `dxaml/test/` | 型固有のテストは各実装の近くに置き、共通テスト、テスト基盤、検証用リソースは `src/` 配下で共有する。 |
| `dxaml/msbuild/`、`dxaml/` 直下のソリューション、`.props`、`.targets` | 必要な設定を `src/` 側のプロジェクトと共通ビルド定義に移し、旧ソリューションへの依存を解消する。 |

移行した機能ごとに [Build.cmd](../../Build.cmd)、[製品ソリューション](../../Microsoft.UI.Xaml-Product.sln)、[プロジェクト参照](../../eng/GraphAugmentation/Microsoft.UI.Xaml/GraphAugmentation.csproj)、[テストアプリ](../../controls/test/MUXControlsTestApp/Common.targets) を更新する。CI、パッケージング、ツールが変数から組み立てるパスや WinMD の中間出力先も確認する。この計画書を含むドキュメントのリンクは移行先に更新する。

## Microsoft.UI.Xaml.dll への集約

現在は `Button` が本体、`NavigationView` が Controls、`TableView` が Tabular に入る。三つの DLL がそれぞれ `DllMain`、`DllGetActivationFactory`、`DllCanUnloadNow` を定義している。 [Button のビルド定義](../../dxaml/xcp/dxaml/lib/winrtcontrols/wrtdxamlcontrols.vcxproj) · [NavigationView のビルド定義](../../src/controls/NavigationView/NavigationView.vcxitems) · [Tabular のエントリーポイント](../../src/controls/dll-tabular/dllmain.cpp)

アプリが `Microsoft.UI.Xaml.Controls.NavigationView` をアクティベートすると、更新後のクラス登録から `Microsoft.UI.Xaml.dll` のファクトリに到達する。既存の公開型名で生成できることが互換性の条件になる。外部のツールやマニフェストが旧 DLL のファイル名を固定している場合は、その参照先も更新する必要がある。

1. **生成とリンクの依存関係を整理する。** IDL から WinMD と C++/WinRT のコードを生成し、コントロールの実装を本体へリンクする。プロセスとスレッドの初期化、終了、トレース、モジュールの寿命管理を一つの入口にまとめる。 [本体のエントリーポイント](../../dxaml/xcp/dxaml/dllsrv/winrt/dllentry.cpp) · [Controls のエントリーポイント](../../src/controls/dll/dllmain.cpp)
2. **型ごとにファクトリを一意にする。** 本体の `DllGetActivationFactory` から組み込み型を直接解決する。移行中の既存登録と C++/WinRT の登録の重複を検出する。旧 DLL を相互検索する処理を外し、ファクトリを持たない型の照会、パッケージ判定、外部コンポーネントの解決を保つ。 [ファクトリの検索](../../src/runtime/Services/xcpcore.cpp) · [NavigationView の生成元](../../src/controls/dll/XamlMetadataProviderGenerated.h)
3. **登録と配布を同時に切り替える。** 対象型の `ImplementationDll` とマニフェストの `InProcessServer` を本体に合わせる。配布物の検査、XBF 生成ツール、プロファイラー、サンプル、テストの旧 DLL 名への依存を更新する。既存のテーマとローカライズ用リソースが解決できることも確認する。 [製品メタデータ](../../eng/productmetadata.props) · [登録生成](../../controls/tools/CustomTasks/GenerateWinRTClassRegistrations.cs) · [配布物の検査](../../eng/consumebinaries.targets) · [リソースの取得](../../src/controls/ResourceHelper/ResourceAccessor.cpp)

### ビルドと配布での注意点

- **出力名を個別に扱う。** `$(MUXTargetName)` と `$(MUXTabularTargetName)` はそれぞれ DLL、PRI、IDL、未結合 WinMD で共用される。メタデータとリソースの識別名を保ち、実装 DLL の出力と登録先を切り替える。 [共通の名前](../../controls/environment.props) · [MIDL の出力](../../controls/MidlShared.targets) · [PRI の出力](../../src/controls/dll/Microsoft.UI.Xaml.Controls.vcxproj)
- **生成とリンクの実装案。** ランタイムの組み込み型を含む WinMD、Controls の未結合 WinMD、対象構成の Tabular の未結合 WinMD を共通の生成処理に渡す。`module.g.cpp` と `Microsoft.UI.Xaml.XamlTypeInfo.h` の出力先をそれぞれ一つにする。これで同名のファクトリ検索関数の重複と投影ヘッダーの上書きを防ぐ。XAML メタデータと依存関係プロパティの生成後、実装を静的ライブラリにまとめ、本体から検索関数を参照する。 [Controls のターゲット](../../src/controls/dll/Microsoft.UI.Xaml.Common.targets) · [Tabular のターゲット](../../src/controls/dll-tabular/Microsoft.UI.Xaml.Common.targets) · [投影の依存関係](../../src/controls/dll-tabular/Microsoft.UI.Xaml.Controls.Tabular.vcxproj) · [本体のリンク対象](../../dxaml/xcp/dxaml/dllsrv/winrt/sources.props) · [プロジェクト間の依存関係](../../eng/GraphAugmentation/Microsoft.UI.Xaml/GraphAugmentation.csproj)
- **DLL ごとに異なる処理を保つ。** 共有コードは一度だけコンパイルする。同名の `MUXControlsFactory`、`XamlMetadataProvider`、`SetDefaultStyleKeyWorker` を整理し、型に応じて正しいメタデータとテーマを選ぶ。`MUXCONTROLS_TABULAR` で切り替えている計測用プロバイダーは既存の GUID を保ち、別々の内部名で登録する。 [Controls のテーマ](../../src/controls/dll/XamlControlsResources.cpp) · [Tabular のテーマ](../../src/controls/dll-tabular/TabularControlsResources.cpp) · [計測の登録](../../src/controls/Telemetry/MuxcTraceLogging.cpp)
- **以前の出力の再配布を防ぐ。** `$(TargetName).dll` の明示的な配布に加え、NuGet の `Microsoft.UI.Xaml.*` と開発用コピーの `*.dll` を確認する。旧 DLL が以前の出力先に残っている場合でも、製品とアプリに混入しないようにする。 [NuGet パッケージ](../../eng/packaging/Microsoft.WindowsAppSDK.WinUI.nuspec) · [開発用コピー](../../eng/consumebinaries.targets)

### 旧 DLL の直接参照を移す箇所

`f7f32300f` の追跡対象で、大文字・小文字を区別せずに旧 DLL 名を検索すると、Controls が 60 ファイル、Tabular が 16 ファイルで、重複を除くと 67 ファイルに一致する。コメントや説明書も含む。変数から組み立てたファイル名、生成される登録情報、コピー先も調べる。

| 対象 | 移行内容と確認方法 |
|---|---|
| ランタイムのファクトリ検索 | `m_muxcModule` と DLL 間の探索を撤去し、本体内で直接解決する。ファクトリを持たない型の照会でエラー情報が残らず、再帰や二重登録が起きないことを確認する。 [検索処理](../../src/runtime/Services/xcpcore.cpp) · [既存の回帰テスト](../../dxaml/test/native/external/foundation/stowed/StowedExceptionTests.cpp) |
| 終了と再初期化 | `DeinitializeMUXC` と `DeinitializeTabular` が担う型・依存関係プロパティ・静的状態の解放を本体に統合する。共有状態を一度だけ解放し、同じプロセスで XAML を再初期化できることを確認する。 [Controls の解放処理](../../src/controls/dll/dllmain.cpp) · [Tabular の解放処理](../../src/controls/dll-tabular/dllmain.cpp) · [サンプル](../../src/samples/legacy/WinUICppIsland2SampleApp/WinUICppIsland2SampleApp/MainWindow.cpp) · [テスト基盤](../../dxaml/test/infra/client/lib/WindowHelper.cpp) |
| XBF とアクティベーション | XBF テストツールと ABI テストが本体の `DllGetActivationFactory` を使うようにする。既存の型名、取得できるインターフェイス、生成失敗時の HRESULT と出力を照合する。 [XBF テストツール](../../dxaml/test/native/isolated/tools/XbfGenerator/SampleXbfMetadataProvider.cpp) · [ABI テスト](../../src/controls/AnimatedVisualPlayer/APITests/AnimatedVisualPlayerTests.cs) |
| 配布とテスト環境 | マニフェスト、アプリの依存ファイル、インストール時のハッシュ比較を本体にそろえる。新規配布と上書き更新の両方で、旧 DLL がなくても全対象型を生成できることを確認する。 [テストアプリ](../../controls/test/MUXControlsTestApp/Common.targets) · [インストール判定](../../controls/test/testinfra/MUXTestInfra/TestAppInstallHelper.cs) · [アクティベーションテスト](../../dxaml/test/native/external/activation/ActivationTests.cpp) |
| 計測・開発ツール | WinUIProfiler の `-MuxcPath` 必須指定、別 DLL のコピーとハッシュ検査、ランチャーの個別転送を解消する。PGO、カバレッジ、デバッガー、関連手順も本体を一度だけ扱うように更新する。 [プロファイラー](../../eng/legacy/tools/WinUIProfiler/scripts/Profile-App.ps1) · [ランチャー](../../eng/legacy/tools/WinUIProfiler/WinUIProfiler.Launcher/Redirect.cpp) · [PGO](../../eng/legacy/helix/scripts/RunPGOWorkitems.cmd) · [カバレッジ](../../docs/testing/code-coverage.md) |

### Tabular の配布条件

公開 API は現在の構成ごとに比較する。プレビュー属性を決める `MUX_PRERELEASE`、配布を制御する `MUXFinalRelease`、TableView の取り込みを制御する `FeatureTableViewEnabled` をそれぞれ維持する。 [Tabular の IDL](../../src/controls/dll-tabular/Microsoft.UI.Xaml.Controls.Tabular.idl) · [型の取り込み条件](../../controls/Tabular.ProjectImports.targets) · [製品メタデータ](../../eng/productmetadata.props) · [パッケージの条件](../../eng/packaging/sdk/Microsoft.WinUI.csproj)

| 構成 | 公開と配布の条件 | 確認すること |
|---|---|---|
| プレビュー版で `FeatureTableViewEnabled=true` または `productOnly` | Tabular の対象型を既存の名前と属性で公開し、登録先を本体にする。テストアプリに TableView のテストを含めるのは `true` の場合に限る。 | `TableView`、`TabularControlsResources`、`XamlControlsTabularXamlMetaDataProvider` を従来の名前で生成できる。 |
| プレビュー版で TableView が無効 | TableView 固有の型と実装を除外し、Tabular の共通部分には従来の条件を適用する。 | TableView の登録が残らず、他の公開型の一覧が移行前と一致する。 |
| 正式版（`MUXFinalRelease=true`） | Tabular 専用の型とファクトリを配布対象から外し、公開 WinMD とマニフェストから除外する。 | 本体に直接問い合わせてもプレビュー専用の型を生成できない。通常の Controls は生成できる。 |

- **正式版の生成入力を限定する。** `FeatureTableViewEnabled` は既定で `true` であり、C++/WinRT は `-ignore_velocity` を使う。`$(MUXFinalRelease) != 'true'` を Tabular の本体向けコード生成、リンク、登録、リソースの取り込みに適用する。対象の判定には `Microsoft.UI.Xaml.XamlTypeInfo` に属する Tabular のプロバイダーも含める。 [機能の既定値](../../controls/FeatureAreas.props) · [C++/WinRT の設定](../../controls/CppWinRT.props)
- **生成順を確保する。** `MU_XC_NAMESPACE` の定義が異なるため、Controls と Tabular の MIDL 処理は分ける。Controls の未結合 WinMD を先に生成し、Tabular の IDL が共有属性を参照できるようにする。旧 DLL プロジェクトの生成先を前提とするテストアプリ、ビルドコマンド、パッケージ参照も更新する。 [Controls の IDL](../../controls/idl/Microsoft.UI.Xaml.Controls.idl) · [IDL の依存関係](../../controls/idl-tabular/Microsoft.UI.Xaml.Controls.Tabular.idl.vcxproj) · [テストアプリ](../../controls/test/MUXControlsTestApp/MUXControlsTestApp.csproj) · [ビルドコマンド](../../controls/Build.cmd)
- **リソースの配置を保つ。** テーマの `ms-appx:///Microsoft.UI.Xaml.Controls.Tabular/Themes/` と文字列の `Microsoft.UI.Xaml.Controls.Tabular/Resources` を維持する。通常の辞書と Tabular の辞書を同時に読み込むサンプルで、列ヘッダーのスタイルとローカライズ文字列を確認する。 [テーマの解決](../../src/controls/dll-tabular/TabularControlsResources.cpp) · [文字列の解決](../../src/controls/ResourceHelper/ResourceAccessor.cpp) · [TableView サンプル](../../src/samples/legacy/TableViewSampleApp/App.xaml)

### 外部から提供される実装

Charts は WinUIDetails からビルド済みの DLL として提供される。今回廃止する二つの DLL とは登録が独立している。Charts の実装まで本体にリンクするには、提供元のソースか静的ライブラリが必要になる。 [製品メタデータ](../../eng/productmetadata.props)

## 完了条件

### `dxaml/` の完全削除

- `git ls-files -- dxaml/` の出力が空で、クリーンチェックアウト直後に `Test-Path -LiteralPath ./dxaml` が `False` を返す。旧パスへの転送用ファイルやジャンクションも残さない。
- 旧ビルドの出力がない環境で、コード生成、ビルド、テスト、パッケージ作成が完了し、リポジトリ直下の `dxaml/` が再作成されない。移行前と同じ構成で公開 ABI、XBF、リソース、テスト対象の機能が維持されていることを確認する。

### 実装とコード生成

- `Button` と `NavigationView` の手書きコードに型固有の ABI 転送、`QueryInterface`、参照カウント操作、基底ファクトリの呼び出しがない。通常の依存関係プロパティを追加するとき、公開宣言を IDL に一度書けば、アクセサー、ABI、メタデータが生成される。
- 全対象型で状態と動作を持つ実装が一つになる。内部ピアの作成・検索・切断、重複したプロパティストア、旧実装を接続するテンプレートが残っていない。MUXC の `ReferenceTracker<...>` と `ForwardRefToBaseReferenceTracker` の定義・利用がなく、参照追跡用に追加の `DependencyObject` を生成しない。
- 同じ入力から再生成しても手修正が不要で、型、ファクトリ、依存関係プロパティの二重登録がない。公開型、基底、属性、IID、vtable、エクスポート、既存の XBF 安定インデックスを移行前と照合する。

### 動作と寿命の検証

| 検証する経路 | 期待する結果 |
|---|---|
| [Button の生成と外部派生](../../dxaml/test/native/external/controls/button/ButtonIntegrationTests.cpp) | 通常生成、XAML/XBF、内部生成で同じ実装を使う。親が保持する間の `IUnknown` と弱参照が安定し、外部派生では外側に `IWeakReferenceSource` がない場合も集約の契約を守る。公開オーバーライドから基底を一度だけ呼び出せる。 |
| `Button.Flyout` と入力 | XAML/XBF で設定した値を WinRT で取得でき、逆方向も一致する。ポインター、キーボード、UI Automation で `Click` とコマンドが重複せず、Flyout の再表示抑止と `AppBarButton` のオーバーライドが機能する。 |
| [NavigationView](../../src/controls/NavigationView/NavigationView_ApiTests/NavigationViewTests.cs) | テンプレート再適用と計測が共通基底を通る。選択変更と `ItemInvoked` が正しい引数を届け、古いテンプレートの参照を解放できる。 |
| [マネージド側の寿命](../../dxaml/test/managed/Lifetime/LifetimeTests.cs)と[追跡ハンドル](../../dxaml/test/native/external/framework/lifetime/abi_tests/TrackerHandleIntegrationTests.cpp) | C# の `Click` ハンドラーが親をキャプチャしても、ツリーに接続中は呼び出せる。ツリーと外部参照を外すと循環参照を回収できる。追跡ハンドルの所有者と有効期間も確認する。 |
| 投影と参照数 | C# の `new`、WinRT メソッドの戻り値、外部派生を別々に試す。ネイティブ側だけが保持する間は `Grid.Tag` を取得でき、保持解除後は循環を回収できる。計測の直前、直後、計測中に最後の外部参照が外れても早期回収や二重破棄が起きない。 |
| [弱参照と最終解放](../../dxaml/xcp/components/lifetime/unittests/WeakReferenceUnitTests.cpp) | 公開型と実装型の両方で、一時切断から復帰でき、最終解放後は新旧の弱参照が失効する。初期化失敗、別スレッドからの解放、`QueryInterface` への再入、通知拒否と終了処理の競合で登録が残らず、破棄は各 1 回となる。ブラシの再公開で古い弱参照が復活しない。 |

### DLL と配布

- ビルド定義、生成するマニフェスト、配布物、実行時の読み込み、ツール、テストに `Microsoft.UI.Xaml.Controls.dll` と `Microsoft.UI.Xaml.Controls.Tabular.dll` への依存が残っていない。過去の構成を記した説明や旧 DLL の不在を確認するテストは、依存箇所とは区別する。
- プレビュー版と正式版をそれぞれ移行前の同じ構成と比較する。Tabular の型、IID、ファクトリ、公開属性、テーマの参照先が上記の配布条件を満たし、構成を切り替えたときも古い登録やリソースが混入しない。
- 配布検証時には、クリーンビルドと旧 DLL が残る状態からの増分ビルドの両方で、製品出力、NuGet パッケージ、アプリ配置先に旧 DLL が存在しないことを確認する。旧 SDK でコンパイル済みのアプリから、更新した登録情報を介して同じ公開型を生成・継承できることを確認する。
- `Microsoft.UI.Xaml.dll` だけで `Button` と `NavigationView` の通常のアクティベーション、XAML からの生成、終了と再初期化を処理できる。組み込み型のコンストラクタから基底の WinRT ファクトリを呼び出す経路と、旧 DLL への相互検索が消えている。

ソースの確認、生成物の比較、実行時テスト、配布検証の結果は分けて記録する。[参照管理の検証結果](#参照管理の検証結果)は最小構成と配布済み WinUI で得たもの。この計画のコード例は設計案であり、移行後の製品 WinMD からの生成、本体 DLL のビルド、実行時の動作、配布は製品統合時に検証する。
