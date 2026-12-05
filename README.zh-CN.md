# UMG Outliner

[English](README.md) | 简体中文 | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

UMG Outliner 是一款 Unreal 编辑器插件，用来在 PIE（Play In Editor）运行期间实时查看和调试 UMG 控件。

- GitHub：<https://github.com/ichenpipi/UMGOutliner>
- Fab：<https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002>

![游戏视口旁的控件树、属性面板和动画时间轴](Assets/overview.png)

## 核心功能

- 在 **UMG Outliner** 里查看任意 PIE 世界的实时控件层级，覆盖 `UUserWidget`、`UPanelWidget`、`UListView` 当前存活的 Entry、已注册的 `WidgetComponent` 以及项目自定义的 Slate 根容器，支持按控件名或文本内容筛选。
- 开启 **Picking Mode**，鼠标悬停到游戏视口中的控件上即可在控件树中定位，并在视口里框选高亮（可选连同父级链路一起描边）。
- 在 **UMG Details** 查看运行时尺寸、坐标与几何信息，跳转类源码，并直接修改运行中 PIE 实例的属性（不改动项目资产）。
- 在 **UMG Animations** 搜索 `UserWidget` 的动画，在只读 Sequencer 时间轴上查看轨道、直接播放，或拖动时间轴预览任意时刻。
- 提供日常排查常用的小工具：一键切显隐、行内标红 Volatile 控件与裁剪标记、复制名称/路径/ASCII 树/`FName` ComparisonIndex、定位蓝图资产与所属 Actor，以及手动触发 `ForceLayoutPrepass` / `InvalidateLayoutAndVolatility`。

## 安装

支持 **Unreal Engine 5.5+**，编辑器模块兼容 Windows（Win64）和 macOS。

### 从 Fab 安装

1. 在 [Fab](https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002) 获取 **UMG Outliner**，通过 Epic Games Launcher 安装到对应引擎版本。
2. 打开项目，在 **Edit > Plugins**（编辑 > 插件）中勾选 **UMG Outliner**，按提示重启编辑器。

### 从源码安装

从源码编译需要与当前 Unreal Engine 版本匹配的 C++ 编译工具链。

1. 关闭 Unreal 编辑器。
2. 克隆仓库（或点击 **Code > Download ZIP** 下载解压），放到项目的 `Plugins/UMGOutliner` 目录下，确认 `UMGOutliner.uplugin` 直接位于该目录内。
3. 打开项目，编辑器提示重新编译插件时点确认。
4. 在 **Edit > Plugins** 中启用 **UMG Outliner**，按提示重启编辑器。

## 使用说明

### 打开面板与拾取控件

1. 运行 PIE，打开需要排查的 UI。
2. 从关卡编辑器播放按钮旁的下拉菜单（或编辑器 **Tools** 菜单）打开 **UMG Outliner**。**UMG Details** 和 **UMG Animations** 也在同一菜单里，三个面板都可以自由停靠。
3. 点击工具栏上的 **Picking Mode**，把鼠标移到游戏视口中的控件上即可自动选中。按 **Esc** 或点击控件树中的任意一行可退出拾取。

![使用拾取模式选中游戏视口中的控件](Assets/picking-mode.gif)

### 筛选控件与切换 PIE 世界

在顶部搜索框中输入控件名或文本内容即可实时过滤控件树（文本匹配支持 `UTextBlock`、`URichTextBlock`、`UEditableText`、`UEditableTextBox`、`UMultiLineEditableText` 和 `UMultiLineEditableTextBox`）。搜索框占位提示还会显示最近一次刷新的耗时（毫秒）。

多人联机 PIE 下，可在齿轮菜单的 **Choose World** 中手动切换目标世界。**Auto** 模式会优先选 Standalone，否则选索引最小的 Client；Dedicated Server 没有视口，不会创建子系统。

![UMG Outliner 中筛选后的控件树](Assets/filtering.png)

### 读懂控件树行内信息

控件树的每一行都直接带出了一些高频排查状态：

- 名称标红：底层 Slate 控件的 `IsVolatile()` 为 true，方便一眼找出每帧强制重绘或破坏 Invalidation 缓存的控件。
- 行内标签：按需展示文本预览（开启 **Preview Text Content** 时）、`Transparent`（可见但 `RenderOpacity` 接近 0）、非继承的 `Clipping` 和 `FlowDirectionPreference`，以及 `WidgetComponent` 的渲染空间（`World` / `Screen`）和所属 Actor 名称。鼠标悬停在标签上可查看详细值。
- 悬停资产链接：鼠标移到 `UserWidget` 所在行时，右侧会出现对应的蓝图资产链接，单击即可在 Content Browser 中定位。
- 双击节点：展开或折叠当前行。

### 可见性小眼睛图标

每行最右侧的小眼睛反映该控件自身的 `ESlateVisibility`。悬停可看具体枚举值，单击即可切换显隐：优先恢复控件初始的显示或隐藏状态；若初始状态不可用，显示时默认设为 `SelfHitTestInvisible`，隐藏时默认设为 `Collapsed`。对于 `WidgetComponent` 下的控件，切换后还会自动触发 `RequestRenderUpdate()`。

开启 **Widget Visibility Icon Colorization** 后，五种可见性以颜色区分：

![控件树右侧的五种可见性图标](Assets/visibility-icons.png)

| 图标 | UMG 可见性 | 行为说明 |
| --- | --- | --- |
| 红色眼睛 | `Visible` | 可见，参与命中测试。 |
| 绿色眼睛 | `SelfHitTestInvisible` | 可见，跳过自身命中测试，子控件仍可响应。 |
| 蓝色眼睛 | `HitTestInvisible` | 可见，自身和所有子控件都不参与命中测试。 |
| 橙色斜线眼睛 | `Hidden` | 隐藏，但仍占用布局空间。 |
| 白色斜线眼睛 | `Collapsed` | 隐藏，且不占用布局空间。 |

### 查看修改属性与右键菜单

在控件树中选中任意控件，即可在 **UMG Details** 查看详情。顶部展示控件图标、只读名称、`Is Variable` 状态和类源码跳转链接；可折叠的 **Transform** 区域实时列出 `DesiredSize`、`LocalSize`、`LocalPosition`、`ViewportPosition`、`ScreenPosition`、`Scale` 和 `Geometry (TickSpace)`。在下方属性面板中做的修改会即时生效到当前 PIE 实例（若属于 `WidgetComponent` 会自动请求重绘），不会改动工程资产。

右键控件树中的某一行，可调用以下快捷操作：

- **Selection / TreeView**：`Clear Selection`、`Expand (Recursive)`、`Collapse (Recursive)`、`Collapse All`。
- **Widget**：`Copy Widget Name`、`Copy Widget Class Name`、`Copy Widget Path`（非根节点）、`Set Widget Visibility`、`Call Widget Function`（`ForceLayoutPrepass`、`InvalidateLayoutAndVolatility`），以及 `Widget Debug > Copy Widget Name Comparison Index`（方便在 C++ 调试器里写 `NamePrivate.ComparisonIndex.Value == 12345` 这类条件断点）。
- **Scene**（已注册的 `WidgetComponent` 控件）：`Select Owner Actor`、`Select Owner Component`，直接定位到关卡大纲与细节面板。
- **Asset**（蓝图生成的 `UserWidget`）：`Show Asset`（在 Content Browser 中定位）和 `Copy Asset Object Path`。

![控件右键菜单中的 Set Widget Visibility 选项](Assets/widget-context-menu.png)

### 预览控件动画

1. 在 **UMG Outliner** 中选中一个 `UserWidget` 或它的任意子控件。
2. 在 **UMG Animations** 中可按名称搜索动画，右键条目可复制动画名。
3. 单击动画将其加载到只读 Sequencer 时间轴；双击直接在运行中的控件上播放，也可以拖动播放头查看任意帧的状态。

![在 PIE 中为运行中的控件播放两段 UMG 动画](Assets/animation-preview.gif)

## 工具栏与设置项

**UMG Outliner** 工具栏依次包含：搜索框、清空按钮（树非空时显示）、手动刷新按钮、**Auto Refresh** 开关、**Picking Mode** 开关和齿轮菜单。所有持久化选项也同步保存在 **Editor Settings > Plugins > UMG Outliner** 中。

![设置菜单中展开的 Choose World 选项](Assets/outliner-settings.png)

| 选项 | 默认值 | 说明 |
| --- | --- | --- |
| **Choose World** | Auto | 选择要查看的 PIE 世界。 |
| **Auto Refresh** | 开启 | 面板在前台时，视口增删控件或收到 `RequestRefresh()` 时自动重建控件树。工具栏上也有同步开关。 |
| **Refresh Every Frame** | 关闭 | 开启 **Auto Refresh** 的前提下每帧重建控件树。 |
| **Include Widgets from WidgetComponents** | 开启 | 将已注册的屏幕空间与世界空间 `WidgetComponent` 控件纳入控件树。 |
| **Preview Text Content** | 开启 | 在控件树行内直接预览文本控件的内容。 |
| **Widget Visibility Icon Colorization** | 开启 | 按 `ESlateVisibility` 枚举值为小眼睛图标着色。 |
| **Widget Visualization** | 开启 | 在游戏视口中框选高亮当前选中的控件。 |
| **Widget Path Visualization** | 关闭 | 描边时连同选中控件的所有父级一起高亮（需先开启 **Widget Visualization**）。 |
| **Enable Widget Statistics** | 开启 | 显示底部的 **Statistics** 统计栏，展示整棵树和当前选中分支的 `RootWidget` / `ChildWidget`、`Widget`、`UserWidget`、`CanvasPanel` 数量，与统计栏标题旁的折叠箭头同步。 |
| **Total Visibility Statistics** | 关闭 | 在 `Total` 统计后用括号追加可见数量（需先开启 **Enable Widget Statistics**）。 |
| **Selected Visibility Statistics** | 关闭 | 在 `Selected` 统计后用括号追加可见数量（需先开启 **Enable Widget Statistics**）。 |
| **Widget Debug Info** | 关闭 | 在行末显示 Slate 持久化绘制层级 `LayerId\|OutgoingLayerId`，悬停可看 `bParentEnabled`。 |

齿轮菜单底部还提供 **Copy Widgets Tree (ASCII Tree)**（复制带控件名、类名、可见性和 `RenderOpacity` 的文本树）以及 **Open Widget Reflector**。

### 编译开关：Widget Reflector 拾取

[`UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER`](Source/UMGOutlinerEditor/Public/UMGOutlinerWidgetPicker.h) 默认为 `0`，使用 PIE 视口拾取。

- **UE 5.5**：可以改成 `1` 并重新编译，切换为基于 Widget Reflector 的拾取方式（已在 UE 5.5.4 Win64 上验证）。
- **UE 5.8 及以上**：不再支持 Widget Reflector 拾取，请保持为 `0`。

## 控件来源与 C++ 接入

默认情况下，插件通过 `UWidgetBlueprintLibrary::GetAllWidgetsOfClass()` 收集所选 PIE 世界中已添加到视口的顶层 `UUserWidget`，经由 `AddToViewport()` 或 `AddToPlayerScreen()` 挂载的界面会自动作为根节点展示。

如果项目使用自定义的 Slate 根容器管理 UI，或者需要查看 `WidgetComponent` 中的界面，可通过 [`UUMGOutlinerSubsystem`](Source/UMGOutlinerEditor/Public/UMGOutlinerSubsystem.h) 接入。

### 模块配置

在项目模块的 `.Build.cs` 中，仅针对编辑器构建添加 `UMGOutlinerEditor` 依赖：

```csharp
if (Target.bBuildEditor)
{
    PrivateDependencyModuleNames.Add("UMGOutlinerEditor");
}
```

插件模块会定义 `WITH_UMGOUTLINER=1`，用 `#ifdef WITH_UMGOUTLINER` 包裹 `#include "UMGOutlinerSubsystem.h"` 及相关调用即可。`UUMGOutlinerSubsystem::Get()` 支持传入 `UWorld*` 或 `UGameInstance*`。

### 接入自定义 Slate 根容器

UI 管理器挂载好根容器后，调用 `SetRootWidgets()` 登记：

```cpp
#ifdef WITH_UMGOUTLINER
if (UUMGOutlinerSubsystem* UMGOutliner = UUMGOutlinerSubsystem::Get(GetWorld()))
{
    UMGOutliner->SetRootWidgets({HudRoot, MenuRoot});
}
#endif
```

- 传入项目 UI 管理器持有的 `TSharedPtr<SWidget>` 根容器（`HudRoot`、`MenuRoot` 仅为示例变量名），插件内部只保留弱引用。
- 扫描顺序与传入顺序一致；如果同时传入父容器和子容器，该分支会从父容器开始统一展开。
- 每次调用都会覆盖当前 `UGameInstance` 的根列表，并自动请求一次刷新；传入空数组 `{}` 即可切回默认视口扫描。
- 若根节点是 `UWidget`，可在控件构建完成后通过 `GetCachedWidget()` 取出底层 `SWidget` 再传入。
- 后续在自定义容器中动态增删或调整子控件顺序时，调用 `UMGOutliner->RequestRefresh()`。只要 **Auto Refresh** 开启且 **UMG Outliner** 面板在前台，下一次更新就会重建当前所选世界的控件树。

### 接入 WidgetComponent

1. 在 `UWidgetComponent` 子类的 `BeginPlay()` 中调用 `UUMGOutlinerSubsystem::RegisterWidgetComponent(this)`。
2. 在 `EndPlay()` 中调用 `UUMGOutlinerSubsystem::UnregisterWidgetComponent(this)`。
3. 确认齿轮菜单里的 **Include Widgets from WidgetComponents** 已勾选。

注册与反注册都会自动触发控件树刷新。

## 许可证

[MIT](LICENSE)
