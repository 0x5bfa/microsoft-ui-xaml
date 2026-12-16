# WinUI の新しいアーキテクチャ

[既存の統合計画](./winui-runtime-unification-plan.md) と `dxaml/` 全体の移行で目指す最終構造を示す。ルートと `src/` 直下の構成は決定済みとし、参照管理の方針をここに定める。`src/runtime/` 内の配置やクラス宣言は実装例である。

**一つの計画で機能ごとに実装と検証を進め、DLL・登録・配布はまとめて切り替える。** 手順と完了条件は [移行計画](./plan.md)、現行コードの根拠と実行結果は [調査記録](./winui-architecture-investigation.md) にまとめる。

## 目標

**コントロールを一つ追加するとき、開発者が書くのは公開 IDL、型固有の C++、必要な XAML とテストだけにする。** 基底から継承する動作は、同じ C++ オブジェクトの中で追える。プロパティの設定元がアプリ、XAML、バインディングのどれであっても、値を管理する場所は同じになる。

既存の統合計画から次の方針を引き継ぐ。

- 公開ランタイムクラスごとに状態と動作を持つ実装を一つにする。組み込み型は C++ で直接継承し、Core と DXaml の間でピアを生成、検索、切断する仕組みを廃止する。
- MUXC の `ReferenceTracker` と `ForwardRefToBaseReferenceTracker` を廃止する。CLR の GC との連携、弱参照、スレッド制約、外部派生用の COM 集約を維持する。
- 手書き IDL を公開 API の定義元とする。既存の公開名前空間、継承関係、IID、vtable、ファクトリ、本体のエクスポート、XBF の安定インデックスを保つ。
- このリポジトリで実装する XAML ランタイムと組み込みコントロールを `Microsoft.UI.Xaml.dll` に集約する。外部から供給される実装は独立したまま利用し、正式版とプレビュー版の公開範囲を維持する。
- `dxaml/` の必要な機能をすべて `src/` に移し、リポジトリ直下の `dxaml/` を完全に削除する。`src/dxaml/` に旧階層を再現しない。

## オブジェクトモデルとランタイムの責務

**一つの要素を一つの C++ オブジェクトで表す。** 要素は自分の値と振る舞いを持つ。`runtime/` は複数の要素に共通する処理と、ツリー全体の調整を担う。`controls/` は各要素が何を表示し、操作にどう応答するかを実装する。

### 基底クラスに何を持たせるか

公開 IDL の継承関係をそのまま実装に使う。図では生成される C++/WinRT のテンプレートを省略した。

```mermaid
classDiagram
    DependencyObject <|-- UIElement
    UIElement <|-- FrameworkElement
    FrameworkElement <|-- Control
    Control <|-- ContentControl
    ContentControl <|-- ButtonBase
    ButtonBase <|-- Button
    ContentControl <|-- NavigationView
    FrameworkElement <|-- Panel
    Panel <|-- Grid
    FrameworkElement <|-- Border
```

| 実装クラス | 配置先 | その型で初めて必要になる処理 |
|---|---|---|
| `DependencyObject` | `src/runtime/` | 依存関係プロパティの値と変更通知、所有する参照の追跡。ブラシにも使うため、ビジュアルツリーや入力の状態は持たせない。 |
| `UIElement` | `src/runtime/` | ビジュアルツリーへの接続、入力イベントの経路、計測・配置・描画の無効化。 |
| `FrameworkElement` | `src/runtime/` | 幅や余白などの共通レイアウト規則、スタイルとリソースの適用、`MeasureOverride`、`ArrangeOverride`、`OnApplyTemplate` の呼び出し。 |
| `Control` | `src/runtime/Microsoft.UI.Xaml.Controls/` | 既定スタイルの選択、コントロールテンプレート、視覚状態、`OnPointerPressed` などの既定の入力処理。 |
| `ContentControl`、`ButtonBase`、`Button` | `src/runtime/Microsoft.UI.Xaml.Controls/` | 順に、コンテンツの表示、押下とクリック・コマンドの処理、関連する Flyout の表示を担う。 |
| `Panel`、`Grid`、`Border` | `src/runtime/Microsoft.UI.Xaml.Controls/` | 子要素の管理、行と列の計算、枠と余白の処理など、要素固有の動作を実装する。 |

`Control` を継承しない `Grid` や `Border` も `controls/` に置く。例えば `runtime/layout/` はいつどの要素を計測するかを決め、`Grid` 自身が列幅を計算する。`FrameworkElement` から直接派生するアプリの要素も同じ計測経路を使う。

共通基底にフィールドを足す前に、どの型がその値を必要とするかを確認する。状態を持たない計算には通常の関数を使う。更新待ちの要素の一覧など、複数の要素で共有する状態だけをルート側にまとめる。

### C++ と WinRT の呼び分け

- **組み込み型同士。** 既知の実装を同期的に使う間は C++ の参照を渡す。共通の手順は通常の関数にまとめ、派生型によって動作が変わる箇所だけ仮想関数にする。基底の処理を呼ぶときは `ButtonBase::OnClick()` のように明示する。
- **公開 IDL の `overridable`。** フレームワークからは `overridable().MeasureOverride(size)` や `overridable().OnPointerPressed(args)` を呼ぶ。C++/WinRT の生成コードが外部派生を確認し、外側がなければ内部実装に入る。外側からの `base` 呼び出しは内側の実装へ戻る。入口を普通の C++ 仮想呼び出しにすると C# のオーバーライドが呼ばれない。`OnClick` は内部専用の仮想関数なので、この入口を設けない。公開インターフェイスしか持たない場合は組み込みの実装型だと仮定しない。
- **参照を保持する場合。** 非同期処理やイベントの再入をまたぐときは寿命を明示する。所有する追跡対象には `tracker_ref` を使い、所有しない通知先には弱参照を使う。コールバックから戻ったら、必要に応じて現在のルートを確認する。

生成コードが ABI と型登録を担当する。手書きの `runtime/` は個々のコントロールのヘッダーを必要としない。生成した登録表とファクトリを本体 DLL にリンクする段階で、型とその構築処理を結び付ける。組み込み型の組み合わせごとに別のインターフェイスや転送クラスを作らない。

### 既存の逆方向の依存をどう外すか

**スタイルから値を取得する場合。** 現在は [DependencyObject](../../src/runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.cpp) が [Control::GetAsControlNoRef](../../src/controls/Control/Control_Partial.h) で型を調べ、[XamlProperties](../../src/runtime/Services/XamlPropertiesOperations.cpp) を介して組み込みスタイルを読む。移行後は `Control` が既定スタイルの選択・変更時に、その参照を `FrameworkElement` のスタイル情報に設定する。プロパティの評価時は `DependencyObject` の内部仮想関数 `FindStyleValue` で候補を取得する。基底は `std::nullopt` を返し、`FrameworkElement` がこの関数をオーバーライドする。最終的な値の優先順位は共通のプロパティ処理で解決する。

```cpp
// FrameworkElement がスタイル由来の候補を返す部分だけを示す。
auto FrameworkElement::FindStyleValue(PropertyId id) const
    -> std::optional<StyleValue>
{
    if (auto value = FindInStyle(id))
    {
        return value;
    }
    return FindInBuiltInStyle(id);
}
```

`PropertyId` はプロパティの識別子、`StyleValue` は値とその取得元を表す。どちらも提案する内部型の例である。明示的な `null` と値の未設定を区別し、スタイルの変更時は影響を受けた値を再評価する。スタイル情報は必要になった要素だけが持つ。これで `DependencyObject` から `m_pThisAsControlNoRef` と `m_bCastedAsControl` を削除できる。

**ポインターを押した場合。** 現在は [DXamlCore](../../src/runtime/Services/DXamlCore.cpp) が [Control::FireEvent](../../src/controls/Control/Control_Partial.cpp) を呼ぶ。移行後は `runtime/input/` が対象を決め、`runtime/events/` が経路と配信順を管理する。`Control` の型登録時に `PointerPressed` のクラスハンドラーを関連付け、そこから `OnPointerPressed` を呼ぶ。`ButtonBase` は押下状態を更新する。登録は型ごとに一度だけ行う。派生型も同じ登録を使うため、共通の配信処理に `Control` や `Button` の型判定を追加せずに済む。

### コントロールの宣言例

[NavigationView](../../src/controls/NavigationView/NavigationView.h) と同様に型固有の処理だけを手書きする。WinUI が生成する `ButtonT` と `NavigationViewT` に実装基底の選択、プロパティのアクセサー、イベントの定型処理をまとめる。以下はコントロール側の宣言例。

```cpp
class Button : public generated::ButtonT<Button>
{
protected:
    void OnClick() override;
    virtual void OpenAssociatedFlyout();

private:
    bool m_suppressFlyoutOpening{};
};

class NavigationView : public generated::NavigationViewT<NavigationView>
{
public:
    void OnApplyTemplate() override;
    winrt::Size MeasureOverride(winrt::Size const& availableSize) override;

private:
    tracker_ref<winrt::Button> m_paneToggleButton{ this };
};
```

XAML のコードビハインドを持たない型では、WinUI の `generated::ButtonT<D>` が C++/WinRT の `implementation::ButtonT<D, Primitives::implementation::ButtonBase>` を継承する。`ButtonBase` と `NavigationView` は同じ `ContentControl` 実装を使う。`ButtonProperties` 相当のアクセサーは生成テンプレートに含める。`Flyout` の値は `DependencyObject` のプロパティストアに置き、再表示を抑止するフラグだけを `Button` に置く。標準生成物を編集せず、別の COM オブジェクトを作らない。

### 別のコントロールを追加するとき

| 変更箇所 | 開発者が定義するもの | 生成または継承するもの |
|---|---|---|
| 公開 API | IDL に型、基底、プロパティ、メソッド、イベントを宣言する。 | ABI、ファクトリ、型情報、登録表を生成する。 |
| 依存関係プロパティ | 既定値や変更通知の要否を指定し、必要なコールバックを書く。 | アクセサーと登録処理を生成し、基底のプロパティストアを使う。 |
| 操作と表示 | 入力への応答、テンプレート、視覚状態、必要な AutomationPeer とテストを書く。 | 入力先の決定、イベントの経路、計測と描画の予約、参照管理を共有する。 |

**標準的な新規コントロールは製品用 4 ファイルとテスト 1 ファイルを目安にする。** 以下は移行後の案。`src/controls/Foo/` に置くファイルを数える。

| 型の例 | 開発者が追加するファイル | テストを含む合計 |
|---|---|---|
| 既定スタイルと固有の動作を持つコントロール | `Foo.idl`、`Foo.h`、`Foo.cpp`、`Foo.xaml`、`FooTests.cpp` | 5 |
| 独自のテンプレートを持たない要素 | `Foo.idl`、`Foo.h`、`Foo.cpp`、`FooTests.cpp` | 4 |
| 生成した DP だけを持つ補助型 | `Foo.idl`、`Foo.h`、`FooTests.cpp` | 3 |

`Foo.xaml` はここでは既定スタイルのリソース辞書を指す。固有の AutomationPeer、ローカライズ、アプリを使う統合テストなどが必要な場合は別途追加する。既存型に標準の DP を一つ足すだけなら、変更箇所は IDL とテストで済む。

現在は [プロジェクト項目](../../src/controls/NavigationView/NavigationView.vcxitems#L36) への登録も必要になる。移行後は `eng/` の共通ビルド設定が対象ディレクトリから上記の命名規則に合うファイルを収集し、テストを製品から除外する。対象構成と既存の契約順を維持し、IDL の取り込みと辞書の結合を再現可能にする。公開契約の基準更新、XBF の安定番号の追加、特殊な機能条件に伴う共有ファイルの変更は別に数える。

共通の生成器、パーサー、入力処理にコントロール名やプロパティ名による分岐を足さずに、別の型を追加できることを確認する。

## ランタイムが共有する状態

撤去前の [DXamlCore](https://github.com/0x5bfa/microsoft-ui-xaml/blob/c5e3d0ce64d80b1f52a417b29aba010dc1eeaab8/src/runtime/Services/DXamlCore.h) と [CCoreServices](https://github.com/0x5bfa/microsoft-ui-xaml/blob/c5e3d0ce64d80b1f52a417b29aba010dc1eeaab8/src/runtime/Services/corep.h) が担う処理を、状態を共有する範囲に応じて分ける。例えば、フレームの実行を予約するのは UI スレッドごとのランタイムで、どの要素を再計測するかは各ビジュアルツリーのルートが管理する。

| 所有者 | 管理する状態 | 境界を確認する例 |
|---|---|---|
| 読み込み中のモジュール | 組み込み型の記述、ファクトリの検索表、XBF の対応表 | 生成可能な型名からファクトリが一意に決まる。テーブル経由でウィンドウを保持しない。 |
| UI スレッドごとのランタイム | `DispatcherQueue` との連携、フレームの予約、UI スレッドに属する追跡対象の登録、最終解放の待ち行列 | 一つのウィンドウを閉じても、同じスレッドの他のウィンドウが動作する。 |
| ビジュアルツリーのルート | ツリーの構造、フォーカス、入力の対象、レイアウトの更新対象、ホストとの接続 | 同一スレッド上の二つの XAML Island で入力先を取り違えない。 |
| `DependencyObject` と派生型 | プロパティ値と変更通知、子要素やイベントへの参照、型固有の状態 | ツリーから外した要素をアプリが保持している場合、再接続時にも同じインスタンスを使える。 |
| 描画処理 | 描画命令、Composition のビジュアル、デバイスに依存するキャッシュ | デバイスを再作成してもコントロールの値とイベント購読が保たれる。 |

UI スレッドごとのランタイムは、ルートの一覧とスレッド共通の処理を管理する。各ルートが入力先、フォーカス、レイアウトの更新対象を管理し、要素は接続先のルートに更新を依頼する。未接続の要素は変更を自身に記録し、接続時に必要な更新を依頼する。明示的な `Measure` や `Arrange` は未接続でも実行できる。

### ツリーの関係と終了順

子コレクションがビジュアルの子を保持する。コンテンツの論理親とテンプレートの適用先は、必要な要素だけが別に記録する。内部の親子関係と公開 API で親を返せる状態を区別する。未接続の `Grid` に子を追加すると、公開 `Parent` が `null` でも `DataContext` の継承と計測が機能する。テンプレートの交換やルート間の移動では、継承値・名前スコープ・更新先を再評価する。

1. ルートを閉じるときは再入を防ぎ、そのルートの入力と更新の予約を解除する。Composition との接続、ポップアップ、フォーカス資源、表示ツリーを切り離し、ルート一覧から外す。
2. 最後のルートを閉じても、同じスレッドで新たなルートを作れるようにする。新しい終了モデルでは `WindowsXamlManager.Close()` だけでランタイムを終了しない。`DispatcherQueue.FrameworkShutdownStarting` でスレッド固有の資源と最終解放待ちを処理し、終了を一度だけ通知する。
3. 他の UI スレッドが利用中の共有キャッシュを保持する。プロセス共通の後処理は最後の利用スレッドを確認して実行する。 生成する型表には COM オブジェクトを埋め込まない。実行時に取得した DP やファクトリは所有者を明示し、XAML の終了中に参照を外す。DLL の静的デストラクターに解放を任せない。

### 参照と寿命

**組み込み型の継承階層全体で、一つの COM オブジェクトと一つの強参照カウントを共有する。** `winrt::implements` が通常の `QueryInterface`、`AddRef`、`Release` を担う。`src/runtime/lifetime/` に XAML 固有の参照追跡、弱参照の制御、最終解放を集める。コントロールごとに寿命管理のコードを書く必要はない。

| 参照を使う場面 | 実装で使うもの | 保持する期間 |
|---|---|---|
| 同期呼び出しで既知の実装を使う | C++ の参照 | 呼び出し元が生存を保証する間 |
| 親が子を所有する、イベント引数が項目を保持する | `tracker_ref<T>{ this }` などの追跡可能な参照 | 所有者から到達でき、参照を解除していない間 |
| 購読先を所有せずコールバックに渡す | `winrt::weak_ref<T>` | 実行時に `get()` が成功したら、その強参照を処理中だけ保持する |

`DependencyObject` は参照追跡に必要な状態を一度だけ持つ。[イベント引数](../../src/controls/NavigationView/NavigationViewItemInvokedEventArgs.h)のように `DependencyObject` を継承しない型にも、必要なら同じ状態を組み込む。`tracker_ref` は所有者に直接ハンドルを要求する。追跡専用の `DependencyObject` や独立した COM オブジェクトを生成しない。MUXC の `ReferenceTracker` と転送マクロを廃止しても、`IReferenceTracker` と `ITrackerOwner` の契約は維持する。

追跡対象の実装基底が `IReferenceTracker` と `ITrackerOwner` を一度提供し、派生実装は同じ所有者を使う。所有している参照を設定・交換・解除するときに追跡情報も更新する。派生型の生成コードはこれらのインターフェイスを再登録しない。参照の走査と最終解放の調整は `runtime/lifetime/` が担当し、型ごとの管理用オブジェクトを作らない。

#### GC が使用中のオブジェクトを見分ける仕組み

ランタイムは CLR から通知された参照と、XAML がツリーなどで保持する追跡対象の参照を、重複を除いて数える。明示的なルートと、追跡対象外の強参照が残るオブジェクトから到達できる管理オブジェクトを保護する。破棄は COM の最終解放で決まる。試作で利用した `Release` の戻り値は、任意の COM 実装に対する参照数取得の契約として扱わない。

例えば、ネイティブのアプリだけが要素を保持し、要素のイベントハンドラーが親を参照している場合を考える。実際の強参照数が追跡で把握した参照数を上回る間は、その要素からたどれるハンドラーを保護する。外部参照がなくなり、他のルートからも到達できなくなれば、CLR が循環を回収できる。ウィンドウなどランタイムが明示的に保持するルートも走査する。

外部派生では COM 集約を使う。公開インターフェイスの `IUnknown` は外側と一致し、ファクトリが返す非委譲の内側は独立して識別できる。内側の参照数から外側の生存を推測しない。外側が提供する参照追跡の契約に従い、外部オーバーライドから基底を一度だけ呼べるようにする。

#### 公開から破棄まで

WinRT ファクトリ、XAML/XBF、内部生成は型ごとに同じ構築処理を使う。内部生成では必要になるまで WinRT への公開を遅らせられる。初期化失敗時は追跡の登録を解除する。

| インスタンスの状態 | 弱参照からの取得 | 次の動作 |
|---|---|---|
| 通常 | 可能 | 親が保持する間は同じ `IUnknown` と弱参照を維持する。 |
| GC による一時切断 | 不可 | 到達可能性が回復すれば同じ弱参照を再び解決できる。 |
| 最終解放が確定 | 新旧ともに不可 | UI スレッドでの破棄を待つ間も復帰しない。 |

公開型の `IWeakReferenceSource` と、実装型の `get_weak()` は同じ公開期間の状態を参照する。派生型の生成コードもこの判定を通す。`final_release` で破棄を保留している間も、最終解放が確定した状態を保つ。内部データだけが生き残るリソースを再公開するときは、新しい弱参照の発行元を用意する。再公開の可否は、外部集約の有無や変更通知の登録などインスタンスの状態で決める。

UI スレッドで破棄する必要がある場合は、スレッドごとのランタイムが未処理のオブジェクトを引き取る。`DispatcherQueue` は処理を促す通知に使う。通知が拒否されても、終了処理が未処理分を一度だけ破棄できる。スレッド終了後も生きるオブジェクトは、終了時に UI 依存の資源を切り離す。派生型の最後の `tracker_ref` を破棄するまで、ハンドルの所有者を有効に保つ。

## コード生成と実行時の処理

### C++/WinRT と C#/WinRT の役割

共通の WinMD から C++/WinRT 3.x で本体の ABI とファクトリを生成し、C#/WinRT 3.x で .NET 10 以降向けの投影を生成する。既存の C#/WinRT 2.x クライアントからも同じ公開 ABI を使えるようにする。投影の生成ツールと `WinRT.Runtime` は互換性のある組み合わせで検証する。

C++/WinRT の基準版は `3.1.261203.4` とする。C#/WinRT は [RCW の参照計上を修正した PR #2662](https://github.com/microsoft/CsWinRT/pull/2662) を含む版を採用する。[統合計画の採用条件と検証結果](./winui-runtime-unification-plan.md#投影ツールの採用条件)に、製品への統合前に確認する経路を示す。

検証に使った構成は [C#/WinRT の CI #112](https://github.com/microsoft/CsWinRT/actions/runs/48502014688) と `Microsoft.Windows.SDK.NET.Ref 10.0.26100.85-preview`。参照用の投影を別プロジェクトで生成し、アプリ側で実装を生成する。非公式 CI 版を製品の復元先には指定しない。

### IDL に書く情報と生成規則

**設計案では、型とメンバーの宣言を一度だけ書く。** 既定動作は規約で決め、例外は同じ IDL の宣言にビルド専用の属性を付ける。型ごとの C# モデルや設定ファイルを必須にしない。

| 宣言から判定できる形 | WinUI の生成器が行う処理 |
|---|---|
| 読み取り専用の静的な `DependencyProperty XProperty` とインスタンスプロパティ `X` | `X` の型と公開アクセサーに従って DP に接続する。公開 setter がなければ追加しない。 |
| `XProperty` と静的な `GetX(target)` | 添付プロパティの対象と値の型を得る。`SetX` がある場合だけ引数と戻り値を照合する。 |
| 公開 `XProperty` を持たない DP、または値の型を推定できない `XProperty` | 宣言に内部フィールドの要否や値の型を明示する。対応が曖昧な場合や指定が矛盾する場合は生成を止める。 |
| 通常の WinRT プロパティ | DP として登録しない。必要な動作を実装クラスに書く。 |

次はビルド専用の属性を使う例。マクロ名は仮称で、公開用の処理では属性全体が空になる。

```idl
MUX_DEFAULT_INT32(17)
Int32 Amount;
static Microsoft.UI.Xaml.DependencyProperty AmountProperty { get; };

MUX_EXCLUDE_FROM_VISUAL_TREE
Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase Flyout;
static Microsoft.UI.Xaml.DependencyProperty FlyoutProperty { get; };
```

既定値、格納形式、値の継承、再計測や描画の要否、イベントの経路といった静的な指定だけを属性にする。既定値は宣言型と照合する。計算が必要な既定値、値の補正、変更時の処理は C++ の関数にし、生成側から型を検査できる形で呼ぶ。属性に任意の C++ 式を書き込む仕組みは増やさない。WinRT 契約を持たない実装状態は C++ のメンバーに置く。

### 同じ IDL から公開契約と実装を生成する

1. 同じ IDL と機能条件で `midlrt` を実行する。通常の WinMD を ABI の基準とし、新規の内部属性が必要な入力だけビルド専用の定義を有効にしてもう一度処理する。既に公開している `MUX` 属性は互換性の比較対象に含める。新しい内部属性とその型は投影・配布に含めない。
2. `src/tools/` の WinUI 生成器が `System.Reflection.Metadata` で両方を読み、完全修飾名・メンバー・シグネチャで対応付ける。新しい内部属性を除いた契約が一致することを確認する。同じ属性がプロパティとアクセサーに繰り返し現れたら一つにまとめ、値が食い違えば失敗させる。
3. 同じ検証済みの情報から、型別のアクセサー、イベント処理、クラスハンドラー、読み取り専用の組み込み型・DP 表、構築関数と XBF の対応表を生成する。アプリの DP は動的登録、外部型は `IXamlMetadataProvider` と `IXamlType` を使う。

### C++ の生成物を組み合わせる

| 生成元 | 担当範囲 |
|---|---|
| C++/WinRT | `Foo.g.h`、`Foo.g.cpp`、`module.g.cpp` に ABI、実装とファクトリのテンプレート、アクティベーションの入口を生成する。 |
| XAML コンパイラ | コードビハインドがある型で `Foo.xaml.g.h` と `Foo.xaml.g.hpp` に初期化と名前の接続を生成する。 |
| WinUI | `Foo.mux.g.h` に `generated::FooT<D>` を生成する。別の生成ソースで `Foo.h` を読み、標準のファクトリを具体化して必要な生成実装を一度だけ取り込む。 |

`Foo.h` が取り込むのは `Foo.mux.g.h`。その中で標準の `Foo.g.h` を読み、そこから使える `implementation::FooT` を継承する。標準の出力は編集しない。型ごとのファクトリの定型実装、登録リスト、`FooProperties` は手書きしない。値の読み書きは一つのプロパティストアを使う。生成表には実行中の COM 参照を埋め込まず、参照をキャッシュした場合は終了前に解放する。

[生成器の試作結果](./winui-architecture-investigation.md#生成器の試作と自動判定の範囲) と [旧生成器を削除する条件](./plan.md#旧生成器の置き換え) を分けて記録する。

### 型情報を共有する範囲

実行時の型 ID、WinRT の IID、XBF の安定番号を区別する。既存の型・プロパティの CSV から双方向の対応表を生成し、削除済みの位置も予約する。CI では既存番号の変更・再利用を拒否し、旧 XBF と未知の型を含む条件付き XAML を読めることも確認する。

WinUI 自体のコード生成と、アプリの XAML コンパイルは別の処理として扱う。アプリのビルド時に XBF を書く側と、実行時に読む側は型の解決規則とファイル形式を共有する。XBF を作るためにウィンドウや描画デバイスを初期化する必要がないようにする。

### XAML を持つ派生クラス

C++/WinRT の `*.g.h`、XAML コンパイラの `*.xaml.g.h` と `*.xaml.g.hpp`、WinUI の DP アクセサーの役割を分ける。XAML コンパイラが `ViewT` を定義する場合、WinUI の生成器は別の名前空間でその型を継承する。各コンパイラの出力は書き換えない。

| 基底の所在 | 接続処理を提供する場所 |
|---|---|
| 外部コンポーネント | XAML コンパイラが `ViewT` に `IComponentConnector` を追加する。WinUI のテンプレートは `ViewT<D>` をそのまま使う。 |
| 同一コンポーネント | XAML コンパイラはローカルの実装基底を指定する。基底側で `IComponentConnector` と仮想の `Connect`、`GetBindingConnector` を一度提供し、派生側の生成コードが名前付き要素を接続する。 |

同一コンポーネントの基底が接続処理を提供していなければ、必要な継承系統で生成器が補う。すべての `DependencyObject` に接続機能を加えない。アプリ固有の型は生成された型情報を `IXamlMetadataProvider` から解決する。型が生成できても名前の接続だけが失敗することがあるため、XBF から読み込んだ子と `x:Name` で取得した要素の同一性まで検証する。

### 幅の変更が描画に反映されるまで

`FrameworkElement.Width` は、値を変更するとレイアウトに影響するプロパティである。最終構造では次の経路をたどれるようにする。

```mermaid
flowchart TD
    API["アプリからの設定"] --> DP["依存関係プロパティの値を更新"]
    XBF["XAML / XBF"] --> Resolve["型とプロパティを解決"]
    Resolve --> DP
    Binding["バインディングの更新"] --> DP
    DP --> Changed{"有効値が変化したか"}
    Changed -->|いいえ| Done["再計測を追加しない"]
    Changed -->|はい| Notify["変更を通知し、メタデータに従い計測を無効化"]
    Notify --> Layout["対象のツリーで Measure / Arrange"]
    Layout --> Render["変更された描画内容を Composition に反映"]
```

プロパティストアは値の取得元、バインディングの式、計算結果を区別する。ローカル値、スタイル、組み込みスタイル、継承値や既定値から基底値を求め、アニメーションの変更を反映する。`ClearValue` では残る候補から再評価する。明示的な `null` は有効な候補になる。同値の再設定で公開通知を重複させず、互換性上必要な内部処理は実行する。

計測、配置、描画内容、境界の無効化を区別する。計測は自身と親のレイアウトへの参加、前回の制約と変更の有無を参照する。計測中の再変更には反復上限と診断を残す。描画処理は配置結果と表示に必要な値を使う。Composition が独立して進めるアニメーションでは不要な再計測を避ける。

### 入力とイベント

通常イベントは型の購読リストから通知する。ルーティングイベントは対象のルートで入力先を決め、`OriginalSource` を保ち、各購読者の `handledEventsToo` と引数の `Handled` を評価する。トンネリングは先に経路を集め、バブリングは各要素への配信後に次の親を取得する。クラスハンドラーとアプリの購読者を呼ぶ順序、Interaction が先に処理する経路を保つ。

`ButtonBase::OnClick` は `Click` を通知してからコマンドを実行する。通知中にアプリが要素をツリーから外すことがある。引数と配信先を処理中だけ保持し、再入後に古いルートに更新を依頼しない。

## リポジトリ構成

Git で管理するルート直下のディレクトリは `.github/`、`docs/`、`eng/`、`src/` の四つに絞っている。`src/` 直下ではコントロールとランタイムを分け、描画、入力、レイアウトなどの内部機能は `src/runtime/` 配下にまとめる。

```text
/
├── .github/
├── docs/
├── WinUI.slnx
├── Directory.Build.props
├── Directory.Build.targets
├── Directory.Packages.props
├── eng/
│   ├── build/
│   ├── ci/
│   ├── packaging/
│   └── scripts/
└── src/
    ├── controls/
    ├── runtime/
    │   ├── animation/
    │   ├── binding/
    │   ├── composition/
    │   ├── input/
    │   ├── layout/
    │   ├── lifetime/
    │   ├── rendering/
    │   └── …
    ├── compiler/
    ├── projection/
    ├── samples/
    ├── tests/
    ├── thirdparty/       # ソースの同梱が必要な場合のみ
    └── tools/
```

ディレクトリ名は原則として小文字に統一する。ルートには製品開発用のソリューションを一つ置き、共通設定、`global.json`、`NuGet.config`、`README.md`、ライセンスを置く。ビルドの中間生成物と出力は Git 管理外の `artifacts/` に構成・アーキテクチャ別に集約する。

| 旧ルート | 現在の配置 |
|---|---|
| `build/`、`packaging/` | `eng/packaging/` に製品 NuGet の nuspec と SDK 統合ファイルを置き、旧ビルド資産は `eng/build/desktop/` に置く。 |
| `Helix/`、`test/`、`tools/`、`scripts/` | 現行の CI は `eng/ci/` を使用する。Helix とテストペイロードは `eng/ci/`、開発用コマンドは `eng/scripts/` に置く。 |
| `Samples/`、`perf/`、`dbgext/` | サンプルは `src/samples/apps/`、性能測定は `src/tests/performance/benchmarks/`、デバッガー拡張の補助ファイルは `src/tools/dbgext/extensions/` に置く。 |
| `external/`、`MergedWinMD/`、`winrt/` | 外部ソースは `src/thirdparty/`、旧 WinMD プロジェクトと生成ヘッダーは `src/projection/` に置く。 |
| `PackageStore/` | ローカル NuGet フィードは `artifacts/package-store/` に置く。[利用手順](../package-store.md) |

### Visual Studio と MSBuild

**開発者はルートの `WinUI.slnx` を開き、構成とプラットフォームを選んで「ソリューションのビルド」を実行する。** 必要な Visual Studio ワークロードと SDK が入っていれば、初回も手動で初期化スクリプトを実行したり、別のソリューションを先にビルドしたりする必要はない。

| 操作 | 動作 |
|---|---|
| ビルド（`Ctrl+Shift+B`） | 選択した構成の依存関係を復元し、必要なツールのビルド、IDL の処理、WinMD の生成・結合、投影と実装コードの生成、リソースの処理、コンパイル、リンクまで実行する。 |
| デバッグ（`F5`） | スタートアップ プロジェクトに設定したサンプルを、同じ構成でビルドしたローカルの DLL とリソースで起動する。 |
| テスト | ローカルで実行できるテストをテスト エクスプローラーで検出・実行する。専用環境を要する試験は CI から同じテスト成果物を使う。 |
| クリーン | 対象構成の中間生成物と出力を削除する。互換性比較用に保存した旧版には触れない。 |
| パッケージ作成 | `eng/packaging/` の MSBuild プロジェクトの `Pack` ターゲットで配布候補を作る。署名・公開はリリース処理に限定する。 |

ソリューション内をランタイム、コンパイラ、投影、ツール、テスト、サンプルの各フォルダに分ける。C++ の本体とコントロールは `Microsoft.UI.Xaml.vcxproj` から一つの DLL にリンクする。C# の生成器や投影、各テスト、サンプルはそれぞれの `.csproj`、`.vcxproj` でビルドする。通常のビルド対象には製品と開発に必要なプロジェクトを含め、全サンプルや性能測定の一括実行は明示的に選ぶ。

プロジェクト間の依存関係は `ProjectReference`、生成の順序と増分ビルドの入出力は `eng/build/` の `.props` と `.targets` に定義する。ルートの `Directory.Build.props` と `Directory.Build.targets` から共通定義を読み込み、NuGet のパッケージバージョンは `Directory.Packages.props` に集約する。Visual Studio と CI は同じプロジェクトを使う。スクリプトにソース一覧、コンパイラオプション、ビルド順を重複して持たせない。

### ビルドとスクリプトの責務

**通常のビルドで必須となるリポジトリ内のスクリプトは 0 本とする。** Visual Studio と CI は同じ MSBuild 定義で復元、ビルド、クリーン、未署名パッケージの作成まで実行できる。互換性のためにルートの `Build.cmd` を残す場合も、MSBuild の検出と呼び出し、引数と終了コードの受け渡しに限定する。

| 処理 | 担当 |
|---|---|
| 依存パッケージの取得とバージョン指定 | NuGet の復元と `Directory.Packages.props` |
| 生成順序、差分判定、成果物の配置、パッケージ作成 | MSBuild のプロジェクト参照、入力・出力、標準タスクと `Pack` ターゲット |
| IDL や XAML の解析、コード生成、複雑な変換 | `src/tools/` や `src/tools/xamlcompiler/` のツール、または単体テスト可能な C# の MSBuild タスク |
| 契約の照合、回帰試験、合否の判定 | `src/tests/` のテストプロジェクト。テスト エクスプローラーと CI で同じテストを実行する。 |
| テストマシンの準備、Helix への投入、署名サービスとの連携 | 環境や外部サービスに依存する操作に限り、`eng/` 配下のスクリプトを使う。 |

`.targets` にはツールの起動条件と入出力を記述する。長い処理を `Exec` のインラインスクリプトとして埋め込まない。診断や計測など独立して使うツールは通常のビルドから切り離す。[移行計画](./plan.md#スクリプトの削減) に削減目標と撤去の判定基準を示す。

### ソリューションを分ける条件

本体、コントロール、コンパイラ、開発ツール、共通テストの構成は `WinUI.slnx` で一元管理する。部分ビルドはプロジェクト単位で行う。読み込みを軽くする場合は、対象の Visual Studio と MSBuild で動作を確認したソリューション フィルター（`.slnf`）を使い、プロジェクトや構成の定義を複製しない。

単独で配布・起動するサンプルや、ソリューションの構成そのものが試験入力となる回帰テストは、必要な場合に限り個別のソリューションを同じディレクトリに置く。これらを本体のビルドの前提にしない。別リポジトリで管理するサブモジュールの内部構成はそのリポジトリに委ねる。

### 配置の基準

| 配置先 | 担当する機能 |
|---|---|
| `.github/` | GitHub Actions のワークフロー、Issue やプルリクエストのテンプレートなど、GitHub 固有の設定 |
| `docs/` | 技術ドキュメント、設計資料、移行計画。`new-arch.md` と `plan.md` は `docs/design-notes/` に置く。 |
| `eng/` | 依存関係の復元、共通ビルド定義、CI、パッケージング、リリース。環境の準備や外部サービスとの連携に必要なスクリプトだけを残す。 |
| `src/runtime/Microsoft.UI.Xaml.Controls/` | `Control` や `Panel` などの基底と各要素の実装、型ごとの IDL、テンプレート、テーマ、AutomationPeer、型固有のテスト |
| `src/runtime/` | XAML の共通基底と、コントロールやホストが共有する実行時の機能 |
| `src/tools/xamlcompiler/` | アプリ用 XAML コンパイラとビルドタスク。現在の `src/tools/xamlcompiler/` をここに統合する。 |
| `src/projection/` | 各言語向けの WinRT 投影に必要なソースとプロジェクト |
| `src/samples/` | 利用例とサンプルアプリ。WinUI Gallery の取得先は [.gitmodules](../../.gitmodules) に定義する。 |
| `src/tests/` | 共通テスト基盤、複数の機能にまたがる統合テスト、性能テスト、検証用アプリと期待値を記録した XML や画像 |
| `src/thirdparty/` | パッケージで取得できず、同梱する必要がある外部ソース。出所、バージョン、ライセンス、変更内容を記録する。 |
| `src/tools/` | WinUI のコード生成器、XBF ツール、プロファイラー、デバッガー拡張などのツール本体 |

例えば、コード生成器の実装は `src/tools/`、それをどの入力でいつ実行するかを定める共通ビルド設定は `eng/`、生成結果は `artifacts/` に置く。互換性の基準となる XBF の安定インデックスは、再生成時にも必要な入力としてバージョン管理する。

### ランタイム内部の分け方

以下は `src/runtime/` 内の配置案。実行時に使う機能は、`src/runtime/Microsoft.UI.Xaml.Controls/` とともに本体 DLL にリンクする。ディレクトリの境界と DLL の境界は独立して決める。

| `src/runtime/` からの相対パス | 担当する機能 |
|---|---|
| `elements/`、`properties/`、`events/` | `DependencyObject`、`UIElement`、`FrameworkElement`、依存関係プロパティ、イベント配信 |
| `lifetime/`、`metadata/`、`activation/` | 参照追跡、弱参照、最終解放、型情報、ファクトリの解決 |
| `parser/`、`resources/`、`binding/` | XAML/XBF の読み込み、テンプレートの展開、辞書とテーマの解決、バインディング |
| `input/`、`layout/`、`automation/` | 入力、フォーカス、計測と配置、UI Automation の共通処理 |
| `rendering/`、`composition/`、`animation/`、`text/`、`imaging/` | 描画、Composition との同期、アニメーション、テキスト、画像、印刷、キャプチャ |
| `hosting/`、`platform/`、`diagnostics/` | UI スレッドの初期化と終了、ウィンドウ、XAML Islands、Windows API との接続、診断と計測 |

同じ C++ 継承関係がディレクトリをまたぐ。例えば `src/runtime/layout/` が計測を開始すると、`FrameworkElement` の共通処理を経て `src/runtime/Microsoft.UI.Xaml.Controls/` の `NavigationView::MeasureOverride` が呼ばれる。

`dxaml/msbuild/` や旧ソリューションの必要な設定は `src/` の各プロジェクトと `eng/` の共通ビルド定義に引き継ぐ。ビルド、テスト、パッケージ作成のいずれも旧ディレクトリを参照・再作成しない。

## 配布と互換性

移行途中の検証は機能ごとに行う。製品では次の三つが同じ構成の型一覧と一致した状態を一度に配布する。切り戻すときも三つを同じ版に戻す。

| 一括で切り替える対象 | 切り替え後の状態 |
|---|---|
| DLL | `Microsoft.UI.Xaml.dll` の `DllGetActivationFactory` が対象型ごとに一つのファクトリを解決する。正式版にはプレビュー専用型のファクトリを含めない。 |
| 登録 | 統合対象の公開クラス名を維持し、製品メタデータの `ImplementationDll` とマニフェストの `InProcessServer` が本体を指す。 |
| 配布 | 統合した実装の旧 DLL と転送専用 DLL をパッケージや配置先に残さない。テーマの URI と文字列の参照先を保つ。 |

既存 SDK でビルドしたアプリを使い、新規配布と上書き更新の両方で、型の生成からテンプレートの適用と文字列の取得まで確認する。

[製品メタデータ](../../eng/productmetadata.props) の公開範囲を構成ごとに維持する。旧 DLL 名を直接参照するアプリの扱いと、外部コンポーネントの配布条件は [移行計画](./plan.md#4-登録と配布の移行範囲を確認する) に定める。

## 検証結果と製品への適用条件

[追加調査](./winui-architecture-investigation.md#追加調査) で、共通基底での循環回収、実際の WinMD を参照した XBF の生成と読み込み、複数の UI スレッドでの描画と終了を検証し、製品外のマニフェストと配布物への依存を特定した。前二つは試作、描画と終了はインストール済みの WinUI 1.8 での結果である。

### 製品への統合時に検証すること

移行後の本体 DLL と公開 WinMD で次の条件を確認してから、製品の配布を切り替える。

| 論点 | 設計が成立したと判断できる条件 |
|---|---|
| 実装の直接継承と外部派生 | C++/WinRT 3.x で生成した二つの派生型が同じ基底実装を使える。既存アプリから型を生成でき、外部オーバーライドと COM 集約も機能する。 |
| 依存方向 | 手書きの `runtime/` から `Control` の実装ヘッダーを参照せずに、既定スタイル、入力、計測が動作する。`Grid` と `Border` も同じ経路で計測できる。 |
| スタイルと入力 | スタイルに指定した `null` が既定値で上書きされない。組み込みスタイルの変更が反映される。入力イベントの処理順と `Handled` を維持し、外部オーバーライドを二重に呼び出さない。 |
| 寿命管理 | C# の `new`、ネイティブで生成した値の受け取り、外部派生のいずれでも、使用中の参照を維持し、到達不能な循環を回収できる。イベント引数の参照追跡、別スレッドでの最終解放、ブラシの再公開に型別の転送クラスを必要としない。 |
| 値の更新と描画 | 旧 XBF、WinRT、バインディングから同じ値を設定した場合に有効値とレイアウトが一致する。変更通知が重複せず、二つのルートのうち対象側だけが更新される。 |
| 既存アプリへの影響 | 公開 ABI と旧 XBF に加え、クラス登録、外部コンポーネントとの連携、テーマ、UI Automation、終了と再初期化を旧アプリと新アプリで確認する。 |
| 実装の単純さ | 新規コントロールと標準的な依存関係プロパティを追加しても、共通ランタイムや生成器のソースに型別の変更が発生しない。 |

段階ごとの完了条件と削除する旧経路は [移行計画](./plan.md) に示す。DLL・登録・配布は全段階の検証結果を使って一度に切り替える。

### 関連資料

[現行のピア構造](./dxamlvscore.md) · [XAML と CLR の寿命管理](./xaml-object-lifetime.md) · [XAML の終了処理](./xaml-shutdown.md) · [XAML コンパイラ](./xamlcompiler.md) · [レイアウト](./Layout-overview.md) · [描画](./rendering.md)
