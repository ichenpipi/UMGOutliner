# UMG Outliner

[English](README.md) | [简体中文](README.zh-CN.md) | 繁體中文 | [日本語](README.ja.md) | [한국어](README.ko.md)

UMG Outliner 是一款 Unreal 編輯器外掛，用來在 PIE（Play In Editor）執行期間即時檢視與除錯 UMG Widget。

- GitHub：<https://github.com/ichenpipi/UMGOutliner>
- Fab：<https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002>

![遊戲檢視埠旁的 Widget 樹、屬性面板與動畫時間軸](Assets/overview.png)

## 核心功能

- 在 **UMG Outliner** 中瀏覽任意 PIE 世界的即時 Widget 階層，涵蓋 `UUserWidget`、`UPanelWidget`、`UListView` 目前存活的 Entry、已註冊的 `WidgetComponent` 以及專案自訂的 Slate 根容器，並支援依名稱或文字內容篩選。
- 開啟 **Picking Mode**，將滑鼠移到遊戲檢視埠中的 Widget 上即可在樹狀清單中自動選取，並在檢視埠中框選標示（可選擇連同父層路徑一起描邊）。
- 在 **UMG Details** 檢視執行期的尺寸、座標與幾何資訊，快速跳轉類別原始碼，並直接修改執行中 PIE 實例的屬性（不會更動專案資產）。
- 在 **UMG Animations** 搜尋 `UserWidget` 的動畫，透過唯讀 Sequencer 時間軸檢視軌道、即時播放，或拖曳播放頭預覽任意影格。
- 內建日常除錯常用工具：一鍵切換可見性、行內標紅 Volatile Widget 與裁切標籤、複製名稱/路徑/ASCII 樹/`FName` ComparisonIndex、跳轉藍圖資產與所屬 Actor，以及手動呼叫 `ForceLayoutPrepass` / `InvalidateLayoutAndVolatility`。

## 安裝

支援 **Unreal Engine 5.5+**，編輯器模組支援 Windows（Win64）與 macOS。

### 從 Fab 安裝

1. 前往 [Fab](https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002) 取得 **UMG Outliner**，透過 Epic Games Launcher 安裝到對應的引擎版本。
2. 開啟專案，前往 **Edit > Plugins** 勾選 **UMG Outliner**，依提示重新啟動編輯器。

### 從原始碼安裝

從原始碼編譯需要與目前 Unreal Engine 版本相容的 C++ 編譯工具鏈。

1. 關閉 Unreal 編輯器。
2. 複製此儲存庫（或點選 **Code > Download ZIP** 下載解壓縮），放進專案的 `Plugins/UMGOutliner` 目錄，確認 `UMGOutliner.uplugin` 直接位於該資料夾內。
3. 開啟專案，若編輯器提示重新建置外掛，點選確認編譯。
4. 前往 **Edit > Plugins** 啟用 **UMG Outliner**，依提示重新啟動編輯器。

## 使用方式

### 開啟面板與拾取 Widget

1. 啟動 PIE，開啟要除錯的介面。
2. 從關卡編輯器工具列 Play 按鈕旁的下拉選單（或編輯器 **Tools** 選單）開啟 **UMG Outliner**。**UMG Details** 與 **UMG Animations** 也在同一個選單中，三個面板都能自由停靠。
3. 點擊工具列上的 **Picking Mode**，將游標移到遊戲檢視埠中的 Widget 上即可自動定位。按下 **Esc** 或點擊樹狀清單中的任意一列可結束拾取。

![使用拾取模式選取遊戲檢視埠中的 Widget](Assets/picking-mode.gif)

### 篩選 Widget 與切換 PIE 世界

在頂部搜尋框輸入 Widget 名稱或文字內容即可即時過濾樹狀清單（文字比對支援 `UTextBlock`、`URichTextBlock`、`UEditableText`、`UEditableTextBox`、`UMultiLineEditableText` 與 `UMultiLineEditableTextBox`）。搜尋框提示文字也會顯示最近一次重新整理的耗時（毫秒）。

多人連線 PIE 環境下，可從齒輪選單的 **Choose World** 手動切換目標世界。**Auto** 模式會優先選擇 Standalone，否則選擇索引最小的 Client；Dedicated Server 沒有檢視埠，不會建立子系統。

![UMG Outliner 中篩選後的 Widget 樹](Assets/filtering.png)

### 樹狀清單行內資訊

每一列都會直接呈現幾項實用的執行期狀態：

- 名稱顯示紅色：底層 Slate Widget 的 `IsVolatile()` 為 true，方便一眼找出每幀強制重繪或破壞 Invalidation 快取的 Widget。
- 行內標籤：依需要顯示文字預覽（開啟 **Preview Text Content** 時）、`Transparent`（可見但 `RenderOpacity` 接近 0）、非繼承的 `Clipping` 與 `FlowDirectionPreference`，以及 `WidgetComponent` 的渲染空間（`World` / `Screen`）與所屬 Actor 名稱。游標移到標籤上方可查看完整數值。
- 懸停資產連結：游標移到 `UserWidget` 該列時，右側會顯示對應的藍圖資產連結，點擊即可在 Content Browser 中定位。
- 連點兩下：展開或收合該列。

### 可見性眼睛圖示

每列最右側的眼睛圖示代表該 Widget 本身的 `ESlateVisibility`。游標移上去可查看精確列舉值，點擊則切換顯示或隱藏：會優先恢復 Widget 原本的顯示或隱藏狀態；若無對應原始狀態，顯示時預設設為 `SelfHitTestInvisible`，隱藏時預設設為 `Collapsed`。針對 `WidgetComponent` 下的 Widget，切換後也會自動呼叫 `RequestRenderUpdate()`。

開啟 **Widget Visibility Icon Colorization** 後，會以五種顏色區分各可見性模式：

![Widget 樹右側的五種可見性圖示](Assets/visibility-icons.png)

| 圖示 | UMG 可見性 | 行為說明 |
| --- | --- | --- |
| 紅色眼睛 | `Visible` | 可見，參與命中測試。 |
| 綠色眼睛 | `SelfHitTestInvisible` | 可見，跳過自身命中測試，子 Widget 仍可互動。 |
| 藍色眼睛 | `HitTestInvisible` | 可見，自身與所有子 Widget 皆不參與命中測試。 |
| 橘色斜線眼睛 | `Hidden` | 隱藏，但仍佔用版面空間。 |
| 白色斜線眼睛 | `Collapsed` | 隱藏，且不佔用版面空間。 |

### 檢視修改屬性與右鍵選單

在樹狀清單選取任意 Widget 後，可在 **UMG Details** 檢視詳細資訊。頂部顯示類別圖示、唯讀名稱、`Is Variable` 狀態與類別原始碼連結；可收合的 **Transform** 區塊會即時列出 `DesiredSize`、`LocalSize`、`LocalPosition`、`ViewportPosition`、`ScreenPosition`、`Scale` 與 `Geometry (TickSpace)`。在下方屬性面板修改的數值會立即套用到執行中的 PIE 實例（若屬於 `WidgetComponent` 會自動請求重繪），不會影響專案資產。

對 **UMG Outliner** 中的任意一列按右鍵，可使用下列操作：

- **Selection / TreeView**：`Clear Selection`、`Expand (Recursive)`、`Collapse (Recursive)`、`Collapse All`。
- **Widget**：`Copy Widget Name`、`Copy Widget Class Name`、`Copy Widget Path`（非根節點）、`Set Widget Visibility`、`Call Widget Function`（`ForceLayoutPrepass`、`InvalidateLayoutAndVolatility`），以及 `Widget Debug > Copy Widget Name Comparison Index`（方便在 C++ 除錯器設定 `NamePrivate.ComparisonIndex.Value == 12345` 這類條件中斷點）。
- **Scene**（已註冊的 `WidgetComponent` Widget）：`Select Owner Actor`、`Select Owner Component`，直接於關卡編輯器的大綱與細節面板選取目標。
- **Asset**（藍圖產生的 `UserWidget`）：`Show Asset`（於 Content Browser 定位）與 `Copy Asset Object Path`。

![Widget 右鍵選單中的 Set Widget Visibility 選項](Assets/widget-context-menu.png)

### 預覽動畫

1. 在 **UMG Outliner** 中選取一個 `UserWidget` 或其任意子 Widget。
2. 在 **UMG Animations** 中可依名稱搜尋動畫，對項目按右鍵可複製動畫名稱。
3. 點擊動畫將其載入唯讀 Sequencer 時間軸；連點兩下直接在執行中的 Widget 上播放，或拖曳播放頭檢視任意影格。

![在 PIE 中於執行中的 Widget 上播放兩段 UMG 動畫](Assets/animation-preview.gif)

## 工具列與設定項目

**UMG Outliner** 工具列依序包含：搜尋框、清除按鈕（樹非空時顯示）、手動重新整理按鈕、**Auto Refresh** 開關、**Picking Mode** 開關與齒輪選單。所有持久儲存的設定也同步位於 **Editor Settings > Plugins > UMG Outliner**。

![設定選單中展開的 Choose World 選項](Assets/outliner-settings.png)

| 選項 | 預設值 | 說明 |
| --- | --- | --- |
| **Choose World** | Auto | 選擇要檢視的 PIE 世界。 |
| **Auto Refresh** | 開啟 | 面板位於前景時，檢視埠增刪 Widget 或收到 `RequestRefresh()` 時自動重建樹狀清單。工具列亦提供同步開關。 |
| **Refresh Every Frame** | 關閉 | 開啟 **Auto Refresh** 時每幀重建樹狀清單。 |
| **Include Widgets from WidgetComponents** | 開啟 | 將已註冊的螢幕空間與世界空間 `WidgetComponent` Widget 納入清單。 |
| **Preview Text Content** | 開啟 | 於樹狀清單行內顯示文字 Widget 的內容預覽。 |
| **Widget Visibility Icon Colorization** | 開啟 | 依 `ESlateVisibility` 為眼睛圖示上色。 |
| **Widget Visualization** | 開啟 | 在遊戲檢視埠中描邊標示目前選取的 Widget。 |
| **Widget Path Visualization** | 關閉 | 描邊時一併顯示選取 Widget 的所有父層（須先開啟 **Widget Visualization**）。 |
| **Enable Widget Statistics** | 開啟 | 顯示底部的 **Statistics** 統計列，列出整棵樹與選取分支的 `RootWidget` / `ChildWidget`、`Widget`、`UserWidget`、`CanvasPanel` 數量，與統計列旁的收合箭頭同步。 |
| **Total Visibility Statistics** | 關閉 | 於 `Total` 統計後方以括號附加可見數量（須先開啟 **Enable Widget Statistics**）。 |
| **Selected Visibility Statistics** | 關閉 | 於 `Selected` 統計後方以括號附加可見數量（須先開啟 **Enable Widget Statistics**）。 |
| **Widget Debug Info** | 關閉 | 於行尾顯示 Slate 的持久繪製層級 `LayerId\|OutgoingLayerId`，懸停可查看 `bParentEnabled`。 |

齒輪選單同時提供 **Copy Widgets Tree (ASCII Tree)**（複製包含名稱、類別、可見性與 `RenderOpacity` 的文字樹）與 **Open Widget Reflector**。

### 編譯開關：Widget Reflector 拾取

[`UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER`](Source/UMGOutlinerEditor/Public/UMGOutlinerWidgetPicker.h) 預設為 `0`，使用 PIE 檢視埠拾取。

- **UE 5.5**：可改為 `1` 並重新編譯外掛，改用 Widget Reflector 拾取（已於 UE 5.5.4 Win64 驗證）。
- **UE 5.8 以上**：不支援 Widget Reflector 拾取，請維持 `0`。

## Widget 來源與 C++ 整合

預設情況下，外掛透過 `UWidgetBlueprintLibrary::GetAllWidgetsOfClass()` 收集所選 PIE 世界中已加入檢視埠的頂層 `UUserWidget`。經由 `AddToViewport()` 或 `AddToPlayerScreen()` 加入的介面會自動成為根節點。

若專案將 UI 掛載在自訂的 Slate 容器中，或需要檢視 `WidgetComponent` 裡的介面，可透過 [`UUMGOutlinerSubsystem`](Source/UMGOutlinerEditor/Public/UMGOutlinerSubsystem.h) 整合。

### 模組設定

在專案模組的 `.Build.cs` 中，僅於編輯器建置時加入 `UMGOutlinerEditor` 相依：

```csharp
if (Target.bBuildEditor)
{
    PrivateDependencyModuleNames.Add("UMGOutlinerEditor");
}
```

外掛模組會匯出 `WITH_UMGOUTLINER=1`，請用 `#ifdef WITH_UMGOUTLINER` 包住 `#include "UMGOutlinerSubsystem.h"` 與相關呼叫。`UUMGOutlinerSubsystem::Get()` 可接受 `UWorld*` 或 `UGameInstance*`。

### 整合自訂 Slate 根容器

UI 管理器掛載好根容器後，呼叫 `SetRootWidgets()` 進行註冊：

```cpp
#ifdef WITH_UMGOUTLINER
if (UUMGOutlinerSubsystem* UMGOutliner = UUMGOutlinerSubsystem::Get(GetWorld()))
{
    UMGOutliner->SetRootWidgets({HudRoot, MenuRoot});
}
#endif
```

- 傳入 UI 系統持有的 `TSharedPtr<SWidget>` 根容器（`HudRoot`、`MenuRoot` 為範例名稱），外掛內部僅保留弱參考。
- 掃描順序與傳入順序一致；若同時傳入父容器與子容器，該分支會從父容器開始統一展開。
- 每次呼叫皆會取代該 `UGameInstance` 的根清單並自動請求重新整理；傳入空陣列 `{}` 可恢復預設檢視埠掃描。
- 若根節點為 `UWidget`，可在建立完成後呼叫 `GetCachedWidget()` 取得底層 `SWidget` 再傳入。
- 後續若在自訂容器內動態新增、移除或調整子 Widget 順序，請呼叫 `UMGOutliner->RequestRefresh()`。只要 **Auto Refresh** 開啟且 **UMG Outliner** 面板位於前景，下一次更新便會重建目前所選世界的樹狀清單。

### 註冊 WidgetComponent

1. 在 `UWidgetComponent` 子類別的 `BeginPlay()` 中呼叫 `UUMGOutlinerSubsystem::RegisterWidgetComponent(this)`。
2. 在 `EndPlay()` 中呼叫 `UUMGOutlinerSubsystem::UnregisterWidgetComponent(this)`。
3. 確認齒輪選單中的 **Include Widgets from WidgetComponents** 已勾選。

註冊與取消註冊皆會自動觸發重新整理。

## 授權條款

[MIT](LICENSE)
