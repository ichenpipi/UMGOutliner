# UMG Outliner

[English](README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | 日本語 | [한국어](README.ko.md)

UMG Outliner は、PIE（Play In Editor）実行中の UMG ウィジェットをリアルタイムに確認・デバッグするための Unreal Editor プラグインです。

- GitHub: <https://github.com/ichenpipi/UMGOutliner>
- Fab: <https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002>

![ゲームビューポート横に配置したウィジェットツリー、詳細パネル、アニメーションタイムライン](Assets/overview.png)

## 主な機能

- **UMG Outliner** で任意の PIE ワールドのウィジェット階層をリアルタイムに表示します。`UUserWidget`、`UPanelWidget`、アクティブな `UListView` のエントリー、登録済み `WidgetComponent`、プロジェクト独自の Slate ルートコンテナに対応し、ウィジェット名やテキスト内容で絞り込めます。
- **Picking Mode** を有効にしてゲームビューポート上のウィジェットにカーソルを合わせるだけで、ツリー上で即座に選択できます。選択中のウィジェットはビューポート上に枠表示され、親階層までまとめて表示するオプションもあります。
- **UMG Details** で実行時のサイズや座標、ジオメトリ情報を確認でき、クラスのソースコードへジャンプしたり、アセットを変更せずに実行中 PIE インスタンスのプロパティを直接編集したりできます。
- **UMG Animations** で `UserWidget` のアニメーションを検索し、読み取り専用の Sequencer タイムライン上でトラック確認、ライブ再生、シークによる任意フレームのプレビューを行えます。
- 表示/非表示のワンクリック切り替え、Volatile ウィジェットやクリッピング設定のインライン表示、名前・パス・ASCII ツリー・`FName` の ComparisonIndex コピー、ブループリントアセットや所有 Actor へのジャンプ、`ForceLayoutPrepass` / `InvalidateLayoutAndVolatility` の呼び出しなど、デバッグ向けの補助機能を備えています。

## インストール

**Unreal Engine 5.5 以降**に対応しています。エディタモジュールの対応プラットフォームは Windows（Win64）と macOS です。

### Fab からインストール

1. [Fab](https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002) で **UMG Outliner** を入手し、Epic Games Launcher から対象のエンジンバージョンへインストールします。
2. プロジェクトを開き、**Edit > Plugins** から **UMG Outliner** を有効にしてエディタを再起動します。

### ソースコードからインストール

ソースからビルドするには、使用している Unreal Engine のバージョンに対応した C++ ビルドツールチェーンが必要です。

1. Unreal Editor を終了します。
2. このリポジトリをクローンする（または **Code > Download ZIP** で展開する）などして、プロジェクトの `Plugins/UMGOutliner` に配置します。`UMGOutliner.uplugin` がそのフォルダ直下にあることを確認してください。
3. プロジェクトを開き、プラグインの再ビルドを求められたら実行します。
4. **Edit > Plugins** で **UMG Outliner** を有効にし、必要に応じてエディタを再起動します。

## 使い方

### パネルを開いてウィジェットをピックする

1. PIE を開始し、確認したい UI を画面に表示します。
2. レベルエディタのツールバーにある Play ボタン横のドロップダウン（またはエディタの **Tools** メニュー）から **UMG Outliner** を開きます。**UMG Details** と **UMG Animations** も同じメニューから開け、3 つとも自由にドッキングできます。
3. ツールバーの **Picking Mode** をクリックし、ゲームビューポート内のウィジェットにカーソルを合わせると、ツリー上で該当ノードが選択されます。**Esc** キーを押すかツリー上の任意の行をクリックするとピッキングモードを終了します。

![Picking Mode を使ってゲームビューポートからウィジェットを選択する様子](Assets/picking-mode.gif)

### 検索フィルタと PIE ワールドの切り替え

上部の検索ボックスにウィジェット名または表示テキストを入力すると、ツリーをリアルタイムに絞り込めます（テキスト検索は `UTextBlock`、`URichTextBlock`、`UEditableText`、`UEditableTextBox`、`UMultiLineEditableText`、`UMultiLineEditableTextBox` に対応）。検索ボックスのプレースホルダーには、直前の更新にかかった時間（ms）も表示されます。

マルチプレイヤー PIE では、歯車メニューの **Choose World** から対象ワールドを切り替えられます。**Auto** は Standalone を優先し、なければ最もインデックスの小さい Client を選びます。Dedicated Server はビューポートを持たないためサブシステムを生成しません。

![UMG Outliner でウィジェットツリーをフィルタした状態](Assets/filtering.png)

### ツリー行の表示内容

ツリーの各行には、実行時の状態がそのまま表示されます。

- 赤文字のウィジェット名: 基底の Slate ウィジェットで `IsVolatile()` が有効であることを示します。毎フレーム再描画されている箇所や Invalidation を壊しているウィジェットの発見に役立ちます。
- インラインタグ: テキストプレビュー（**Preview Text Content** がオンの場合）、`Transparent`（表示状態だが `RenderOpacity` がほぼ 0）、継承以外の `Clipping` および `FlowDirectionPreference`、`WidgetComponent` の描画空間（`World` / `Screen`）と所有 Actor 名が表示されます。タグにカーソルを合わせると詳細を確認できます。
- ホバー時のアセットリンク: `UserWidget` の行にカーソルを合わせると右側にブループリントアセットのリンクが現れ、クリックするとコンテンツブラウザで該当アセットを選択します。
- ダブルクリック: その行を展開または折りたたみます。

### 可視性（目）アイコン

各行の右端にある目のアイコンは、そのウィジェット自身の `ESlateVisibility` を表します。ホバーすると正確な列挙値が表示され、クリックすると表示・非表示を切り替えられます。クリック時は元の表示/非表示状態を優先して復元し、復元先がない場合は表示時に `SelfHitTestInvisible`、非表示時に `Collapsed` へ切り替えます。`WidgetComponent` 配下のウィジェットでは、切り替え後に `RequestRenderUpdate()` も自動で呼ばれます。

**Widget Visibility Icon Colorization** を有効にすると、5 種類の可視性が色分けされます。

![ウィジェットツリー右端の 5 種類の可視性アイコン](Assets/visibility-icons.png)

| アイコン | UMG の可視性 | 挙動 |
| --- | --- | --- |
| 赤い目 | `Visible` | 表示され、ヒットテストの対象になります。 |
| 緑の目 | `SelfHitTestInvisible` | 表示されます。自身はヒットテストをスキップし、子ウィジェットは対象のままです。 |
| 青い目 | `HitTestInvisible` | 表示されます。自身とすべての子ウィジェットがヒットテスト対象外になります。 |
| オレンジの斜線付き目 | `Hidden` | 非表示ですが、レイアウト上の領域は確保されたままです。 |
| 白い斜線付き目 | `Collapsed` | 非表示で、レイアウト上の領域も占有しません。 |

### プロパティの確認・編集とコンテキストメニュー

ツリーでウィジェットを選択すると **UMG Details** に詳細が表示されます。ヘッダーにはクラスアイコン、読み取り専用のウィジェット名、`Is Variable` の状態、クラスソースを開くリンクが並びます。折りたたみ可能な **Transform** セクションでは `DesiredSize`、`LocalSize`、`LocalPosition`、`ViewportPosition`、`ScreenPosition`、`Scale`、`Geometry (TickSpace)` をリアルタイムに確認できます。下のプロパティビューでの編集は実行中の PIE インスタンスに即座に反映され（`WidgetComponent` の場合は再描画も自動要求）、プロジェクトのアセット自体は変更されません。

**UMG Outliner** の行を右クリックすると、以下の操作を呼び出せます。

- **Selection / TreeView**: `Clear Selection`、`Expand (Recursive)`、`Collapse (Recursive)`、`Collapse All`。
- **Widget**: `Copy Widget Name`、`Copy Widget Class Name`、`Copy Widget Path`（ルート以外）、`Set Widget Visibility`、`Call Widget Function`（`ForceLayoutPrepass`、`InvalidateLayoutAndVolatility`）、`Widget Debug > Copy Widget Name Comparison Index`（C++ デバッガで `NamePrivate.ComparisonIndex.Value == 12345` のような条件付きブレークポイントを設定する際に便利です）。
- **Scene**（登録済み `WidgetComponent` ウィジェット）: レベルエディタ上で `Select Owner Actor` または `Select Owner Component` を選択。
- **Asset**（ブループリント由来の `UserWidget`）: コンテンツブラウザで開く `Show Asset` と `Copy Asset Object Path`。

![可視性変更やデバッグ操作を含むウィジェットの右クリックメニュー](Assets/widget-context-menu.png)

### アニメーションのプレビュー

1. **UMG Outliner** で `UserWidget`（またはその子ウィジェット）を選択します。
2. **UMG Animations** でアニメーションを名前検索できます。項目を右クリックするとアニメーション名をコピーできます。
3. アニメーションをクリックすると読み取り専用の Sequencer タイムラインに読み込まれます。ダブルクリックすると実行中のウィジェット上で再生され、再生ヘッドをドラッグすれば任意のフレームを確認できます。

![PIE 実行中のウィジェットで 2 つの UMG アニメーションをプレビューする様子](Assets/animation-preview.gif)

## ツールバーと設定

**UMG Outliner** のツールバーには、検索ボックス、クリアボタン（ツリーが空でないときに表示）、手動更新ボタン、**Auto Refresh** トグル、**Picking Mode** トグル、歯車メニューが配置されています。永続化される設定は **Editor Settings > Plugins > UMG Outliner** からも確認・変更できます。

![Choose World を展開した状態の歯車メニュー](Assets/outliner-settings.png)

| オプション | 既定値 | 説明 |
| --- | --- | --- |
| **Choose World** | Auto | 調査対象の PIE ワールドを選択します。 |
| **Auto Refresh** | オン | **UMG Outliner** タブがフォアグラウンドにあるとき、ビューポートへのウィジェット追加/削除や `RequestRefresh()` を契機にツリーを自動更新します。ツールバーにも同じトグルがあります。 |
| **Refresh Every Frame** | オフ | **Auto Refresh** がオンのあいだ、毎フレームツリーを更新します。 |
| **Include Widgets from WidgetComponents** | オン | 登録済みのスクリーンスペースおよびワールドスペース `WidgetComponent` のウィジェットをツリーに含めます。 |
| **Preview Text Content** | オン | テキストウィジェットの内容をツリー行にインライン表示します。 |
| **Widget Visibility Icon Colorization** | オン | `ESlateVisibility` に応じて目のアイコンを色分けします。 |
| **Widget Visualization** | オン | 選択中のウィジェットをゲームビューポート上で枠表示します。 |
| **Widget Path Visualization** | オフ | 選択中のウィジェットに加えて親階層も枠表示します（**Widget Visualization** が必要）。 |
| **Enable Widget Statistics** | オン | 下部の **Statistics** バーを表示し、ツリー全体および選択中ブランチの `RootWidget` / `ChildWidget`、`Widget`、`UserWidget`、`CanvasPanel` 数を集計します。バーの折りたたみ矢印と連動します。 |
| **Total Visibility Statistics** | オフ | `Total` の集計に可視ウィジェット数を括弧付きで追加します（**Enable Widget Statistics** が必要）。 |
| **Selected Visibility Statistics** | オフ | `Selected` の集計に可視ウィジェット数を括弧付きで追加します（**Enable Widget Statistics** が必要）。 |
| **Widget Debug Info** | オフ | 各行の右側に Slate の永続描画レイヤー `LayerId\|OutgoingLayerId` を表示します（ホバーで `bParentEnabled` を確認可能）。 |

歯車メニューにはこのほか、**Copy Widgets Tree (ASCII Tree)**（ウィジェット名、クラス名、可視性、`RenderOpacity` を含む ASCII ツリーをコピー）と **Open Widget Reflector** があります。

### ビルドスイッチ: Widget Reflector ピッカー

[`UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER`](Source/UMGOutlinerEditor/Public/UMGOutlinerWidgetPicker.h) は既定で `0` になっており、PIE ビューポートによるピッキングを使用します。

- **UE 5.5**: このマクロを `1` にしてプラグインを再ビルドすると、Widget Reflector ベースのピッキングを使用できます（UE 5.5.4 Win64 で動作確認済み）。
- **UE 5.8 以降**: Widget Reflector ピッキングは利用できないため、`0` のままにしてください。

## ウィジェット取得元と C++ 連携

既定では、`UWidgetBlueprintLibrary::GetAllWidgetsOfClass()` を使って選択中 PIE ワールドのビューポートに追加されたトップレベルの `UUserWidget` を収集します。`AddToViewport()` や `AddToPlayerScreen()` で追加された UI はルートノードとして自動的に表示されます。

独自の Slate コンテナ上に UI を構築している場合や `WidgetComponent` のウィジェットも確認したい場合は、[`UUMGOutlinerSubsystem`](Source/UMGOutlinerEditor/Public/UMGOutlinerSubsystem.h) から連携できます。

### モジュール設定

モジュールの `.Build.cs` で、エディタビルド時のみ `UMGOutlinerEditor` への依存を追加します。

```csharp
if (Target.bBuildEditor)
{
    PrivateDependencyModuleNames.Add("UMGOutlinerEditor");
}
```

プラグイン側で `WITH_UMGOUTLINER=1` が定義されるため、`#include "UMGOutlinerSubsystem.h"` と呼び出し箇所を `#ifdef WITH_UMGOUTLINER` で囲んでください。`UUMGOutlinerSubsystem::Get()` には `UWorld*` または `UGameInstance*` を渡せます。

### 独自 Slate ルートコンテナの登録

UI マネージャがルートコンテナをマウントしたあと、`SetRootWidgets()` で登録します。

```cpp
#ifdef WITH_UMGOUTLINER
if (UUMGOutlinerSubsystem* UMGOutliner = UUMGOutlinerSubsystem::Get(GetWorld()))
{
    UMGOutliner->SetRootWidgets({HudRoot, MenuRoot});
}
#endif
```

- UI システムが管理する `TSharedPtr<SWidget>` のルートコンテナを渡します（`HudRoot` と `MenuRoot` は例です）。プラグイン内部では弱参照のみ保持します。
- 渡した順にスキャンされます。親コンテナと子コンテナの両方を渡した場合、そのブランチは親コンテナ側からまとめて展開されます。
- 呼び出すたびにその `UGameInstance` のルート一覧が置き換わり、自動で更新がリクエストされます。空配列 `{}` を渡すと既定のビューポートスキャンに戻ります。
- ルートが `UWidget` の場合は、生成後に `GetCachedWidget()` で取得した `SWidget` を渡してください。
- その後コンテナ内で子ウィジェットの追加・削除・並び替えを行ったタイミングで `UMGOutliner->RequestRefresh()` を呼びます。**Auto Refresh** がオンで **UMG Outliner** タブがフォアグラウンドにあれば、次の更新でツリーが再構築されます。

### WidgetComponent の登録

1. `UWidgetComponent` 派生クラスの `BeginPlay()` で `UUMGOutlinerSubsystem::RegisterWidgetComponent(this)` を呼びます。
2. `EndPlay()` で `UUMGOutlinerSubsystem::UnregisterWidgetComponent(this)` を呼びます。
3. 歯車メニューの **Include Widgets from WidgetComponents** がオンになっていることを確認します。

登録・解除のいずれでもツリーの更新が自動でリクエストされます。

## ライセンス

[MIT](LICENSE)
