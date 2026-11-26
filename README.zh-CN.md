# UMG Outliner

[English](README.md) | 简体中文

UMG Outliner 是一个 Unreal 编辑器插件，用于查看和调试 PIE 中的 UMG 控件。

GitHub：[https://github.com/ichenpipi/UMGOutliner](https://github.com/ichenpipi/UMGOutliner)

![游戏视口旁的控件树、属性面板和动画时间轴](Assets/overview.png)

## 功能一览

- 在 **UMG Outliner** 浏览当前 PIE 世界的控件层级，按名称或文本内容筛选，递归展开或折叠分支。可显示已登记的 `WidgetComponent` 中的控件，也可接入项目自己的 Slate 容器。
- 开启 **Picking Mode** 后，将鼠标移到游戏视口中的控件上即可选中它。**Widget Visualization** 为选中的控件描边。开启 **Widget Path Visualization** 后，也会为它的父级控件描边。
- 在 **UMG Details** 查看控件尺寸和位置，修改运行中控件的可编辑属性。也可以在树中调整可见性。
- 查看控件统计，复制 ASCII 控件树、控件名称、类名或路径。有对应资产或组件时，可定位资产、组件及其所属 Actor。右键菜单还提供 `ForceLayoutPrepass` 和 `InvalidateLayoutAndVolatility`。
- 在 **UMG Animations** 按名称搜索动画，在运行中的控件上播放，或拖动只读 Sequencer 时间轴预览。

## 安装

支持 **Unreal Engine 5.5+**。编辑器模块面向 Windows（Win64）和 macOS。从源码安装需要与当前 Unreal Engine 版本兼容的 C++ 编译工具链。

1. 关闭 Unreal 编辑器。克隆仓库，或通过 **Code > Download ZIP** 下载并解压源码。将插件放到项目的 `Plugins/UMGOutliner` 目录，确认 `UMGOutliner.uplugin` 直接位于该目录下。
2. 打开项目。如果编辑器提示重新编译插件，按提示编译。
3. 在 **编辑 > 插件** 中启用 **UMG Outliner**，按提示重启编辑器。

## 使用

### 快速上手

1. 启动 PIE，打开要调试的界面。
2. 在关卡编辑器播放按钮旁的下拉菜单中打开 **UMG Outliner** 面板。
3. 开启 **Picking Mode**，将鼠标移到游戏视口中的控件上，控件树会自动选中它。按 **Esc** 退出拾取。

![使用拾取模式选中游戏视口中的控件](Assets/picking-mode.gif)

**UMG Details** 和 **UMG Animations** 也可以从同一个菜单打开。

### 找到控件

需要切换 PIE 世界时，在齿轮菜单的 **Choose World** 中选择要查看的世界。

在搜索框中输入控件名称或文本内容，筛选所选世界的控件树。

![UMG Outliner 中筛选后的控件树](Assets/filtering.png)

### 查看和修改属性

在树中选中控件，打开 **UMG Details** 查看大小、位置和可编辑属性。右键控件，选择 **Set Widget Visibility** 调整可见性。改动作用于当前运行的控件。

![控件右键菜单中的 Set Widget Visibility 选项](Assets/widget-context-menu.png)

### 小眼睛图标

控件树每行右侧的小眼睛表示该控件自身的可见性。

- 将鼠标移到图标上，查看具体的可见性设置。
- 单击图标，切换控件的显示和隐藏。

开启 **Widget Visibility Icon Colorization** 后，图标还会用颜色区分五种可见性设置。

![控件树右侧的五种可见性图标](Assets/visibility-icons.png)

| 图标 | UMG 可见性 | 含义 |
| --- | --- | --- |
| 红色眼睛 | `Visible` | 可见，参与命中测试。 |
| 绿色眼睛 | `SelfHitTestInvisible` | 可见。命中测试跳过控件本身，子控件仍可参与。 |
| 蓝色眼睛 | `HitTestInvisible` | 可见。命中测试跳过控件及其子控件。 |
| 橙色带斜线的眼睛 | `Hidden` | 隐藏，仍占用布局空间。 |
| 白色带斜线的眼睛 | `Collapsed` | 隐藏，不占用布局空间。 |

### 预览动画

1. 在控件树中选中一个 UserWidget 或它的子控件。
2. 在 **UMG Animations** 里单击一段动画，就能在只读 Sequencer 时间轴上看到它。
3. 双击动画，在运行中的控件上播放。也可以拖动播放头，查看动画在不同时间点的效果。

![在 PIE 中为运行中的控件播放两段 UMG 动画](Assets/animation-preview.gif)

## 设置与开关

**Picking Mode** 在工具栏上。其余选项在 **UMG Outliner** 面板的齿轮菜单内。

![设置菜单中展开的 Choose World 选项](Assets/outliner-settings.png)

| 选项 | 默认值 | 用途 |
| --- | --- | --- |
| **Picking Mode** | 关闭 | 悬停游戏视口中的控件以选中它。按 **Esc** 退出。 |
| **Choose World** | Auto | 自动选择或手动指定要查看的 PIE 世界。 |
| **Auto Refresh** | 开启 | 面板在前台时，往游戏视口添加控件、从视口移除控件，或者发出刷新请求，都会刷新控件树。 |
| **Refresh Every Frame** | 关闭 | 开启 **Auto Refresh** 后，每帧刷新控件树。 |
| **Include Widgets from WidgetComponents** | 开启 | 显示已登记的屏幕空间和世界空间 `WidgetComponent` 中的控件。 |
| **Preview Text Content** | 开启 | 在控件树行内显示文本控件的内容。 |
| **Widget Visibility Icon Colorization** | 开启 | 用颜色区分控件自身的可见性。 |
| **Widget Visualization** | 开启 | 在游戏视口中描边选中的控件。 |
| **Widget Path Visualization** | 关闭 | 描边时同时显示选中控件的父控件。需要开启 **Widget Visualization**。 |
| **Enable Widget Statistics** | 开启 | 显示整棵树和选中分支的控件统计。 |
| **Total Visibility Statistics** | 关闭 | 在总统计中追加可见控件的数量。 |
| **Selected Visibility Statistics** | 关闭 | 在选中分支的统计中追加可见控件的数量。 |
| **Widget Debug Info** | 关闭 | 在控件树行内显示调试信息。 |

两项可见性统计都需要开启 **Enable Widget Statistics**。齿轮菜单还提供 **Copy Widgets Tree (ASCII Tree)** 和 **Open Widget Reflector** 命令。

### 编译开关

[`UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER`](Source/UMGOutlinerEditor/Public/UMGOutlinerWidgetPicker.h) 默认关闭（`0`），UMG Outliner 使用 PIE 视口拾取。

- **UE 5.5** 可选用 Widget Reflector 拾取。将开关设为 `1` 并重新编译插件即可启用。此方案已在 UE 5.5.4（Win64）上验证。
- **UE 5.8 及以上版本**无法使用 Widget Reflector 拾取。开关须保持为 `0`。

## 控件来源

### 默认视口扫描

默认情况下，UMG Outliner 用 `UWidgetBlueprintLibrary::GetAllWidgetsOfClass()` 查找当前选中的 PIE 世界中已添加到视口的顶层 `UUserWidget`。通过 `UUserWidget::AddToViewport()` 或 `UUserWidget::AddToPlayerScreen()` 添加的控件会成为树的根节点，子控件按层级列在下面。

### C++ 接入

在模块的 `.Build.cs` 中，为编辑器构建添加 `UMGOutlinerEditor` 依赖。插件会提供 `WITH_UMGOUTLINER`。用 `#ifdef WITH_UMGOUTLINER` 包住 `#include "UMGOutlinerSubsystem.h"` 和相关调用。

`UUMGOutlinerSubsystem::Get()` 可以传入 `UWorld` 或 `UGameInstance` 指针。[C++ 接口](Source/UMGOutlinerEditor/Public/UMGOutlinerSubsystem.h)

#### 接入项目的 UI 框架

如果项目把 UI 放在自定义 Slate 容器里，等容器准备好后，在 UI 管理器里调用 `UUMGOutlinerSubsystem::SetRootWidgets()`。

```cpp
#ifdef WITH_UMGOUTLINER
if (UUMGOutlinerSubsystem* UMGOutliner = UUMGOutlinerSubsystem::Get(GetWorld()))
{
    UMGOutliner->SetRootWidgets({HudRoot, MenuRoot});
}
#endif
```

- `HudRoot` 和 `MenuRoot` 是示例变量名。请传入项目 UI 管理器持有的 Slate 根容器。UMG Outliner 对这些容器保留弱引用。
- 插件按传入顺序扫描根容器。同时传入父容器和子容器时，从父容器开始扫描这一分支。
- 每次调用 `UUMGOutlinerSubsystem::SetRootWidgets()` 都会替换当前游戏实例的根容器列表。传入空数组可恢复默认视口扫描。

如果项目的根是 `UWidget`，可以在控件构建完成后用 `UWidget::GetCachedWidget()` 取到 Slate 控件，再把它放进根容器列表。

在项目容器中增删子控件或调整子控件的顺序后，调用 `UUMGOutlinerSubsystem::RequestRefresh()`。开启 **Auto Refresh** 且 **UMG Outliner** 面板位于前台时，下一次更新会刷新 **Choose World** 所选 PIE 世界的控件树。也可以点面板上的刷新按钮手动刷新一次。

#### 接入 WidgetComponent

1. 在子类重写的 `UWidgetComponent::BeginPlay()` 中，把 `this` 传给 `UUMGOutlinerSubsystem::RegisterWidgetComponent()`。
2. 在同一子类重写的 `UWidgetComponent::EndPlay()` 中，把 `this` 传给 `UUMGOutlinerSubsystem::UnregisterWidgetComponent()`。
3. 确认齿轮菜单中的 **Include Widgets from WidgetComponents** 已开启。控件树会列出已登记组件中的 UMG 控件。

## 许可证

[MIT](LICENSE)
