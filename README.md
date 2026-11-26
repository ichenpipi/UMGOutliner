# UMG Outliner

English | [简体中文](README.zh-CN.md)

UMG Outliner is an Unreal Editor plugin for inspecting UMG widgets during Play In Editor (PIE).

GitHub: [https://github.com/ichenpipi/UMGOutliner](https://github.com/ichenpipi/UMGOutliner)

![The widget tree, details panel, and animation timeline alongside the game viewport](Assets/overview.png)

## Features

- Browse the selected PIE world's widget hierarchy in **UMG Outliner**. Filter by name or text, and expand or collapse branches recursively. Inspect widgets from registered `WidgetComponent` instances and custom Slate containers.
- Enable **Picking Mode** and hover over a widget in the game viewport to select it. **Widget Visualization** outlines the selected widget. Enable **Widget Path Visualization** to include its ancestor widgets.
- Use **UMG Details** to inspect size and position and edit properties on live widgets. Change widget visibility from the tree.
- View widget counts and copy the ASCII tree, widget names, class names, or paths. Jump to a widget's asset, component, or owning actor when available. Run `ForceLayoutPrepass` or `InvalidateLayoutAndVolatility` from the context menu.
- Search for animations by name in **UMG Animations**. Play them on live widgets or scrub the read-only Sequencer timeline.

## Installation

Supports **Unreal Engine 5.5+**. The editor module targets Windows (Win64) and macOS. Installing from source requires a C++ toolchain compatible with your Unreal Engine version.

1. Close Unreal Editor. Clone this repository or use **Code > Download ZIP** and extract the files. Place the plugin in `Plugins/UMGOutliner` in your project, with `UMGOutliner.uplugin` directly inside that folder.
2. Open the project and rebuild the plugin if Unreal prompts you to.
3. Enable **UMG Outliner** under **Edit > Plugins**, then restart the editor if prompted.

## Usage

### Quick start

1. Start PIE and bring up the UI you want to inspect.
2. Open the **UMG Outliner** tab from the dropdown next to Play in the Level Editor.
3. Enable **Picking Mode** and hover over a widget in the game viewport to select it in the tree. Press **Esc** to exit picking mode.

![Selecting a widget in the game viewport with Picking Mode](Assets/picking-mode.gif)

The same dropdown opens **UMG Details** and **UMG Animations**.

### Find a widget

To switch PIE worlds, select a world under **Choose World** in the gear menu.

Use the search box to filter the selected world's widget tree by widget name or text content.

![Filtered widget tree in UMG Outliner](Assets/filtering.png)

### Inspect and change properties

Select a widget in the tree and open **UMG Details** to see its size, position, and editable properties. Right-click the widget and choose **Set Widget Visibility**. Changes apply to the live widget.

![Widget context menu with Set Widget Visibility](Assets/widget-context-menu.png)

### Visibility icons

The eye icon at the end of each row shows the widget's own visibility.

- Hover over the icon to see the exact visibility setting.
- Click the icon to show or hide the widget.

Enable **Widget Visibility Icon Colorization** to distinguish the five settings by color.

![The five visibility icons on the right side of the widget tree](Assets/visibility-icons.png)

| Icon | UMG visibility | Meaning |
| --- | --- | --- |
| Red eye | `Visible` | Visible and hit-testable. |
| Green eye | `SelfHitTestInvisible` | Visible. Hit testing skips the widget itself and can still reach its children. |
| Blue eye | `HitTestInvisible` | Visible. Hit testing skips the widget and its children. |
| Orange crossed-out eye | `Hidden` | Hidden and still takes up layout space. |
| White crossed-out eye | `Collapsed` | Hidden and takes up no layout space. |

### Preview an animation

1. Select a UserWidget or one of its child widgets in the tree.
2. In **UMG Animations**, click an animation to load it into the read-only Sequencer timeline.
3. Double-click the animation to play it on the live widget, or drag the playhead to preview it at a specific time.

![Playing two UMG animations on a running widget during PIE](Assets/animation-preview.gif)

## Settings and switches

**Picking Mode** is on the toolbar. The other options are in the **UMG Outliner** gear menu.

![The UMG Outliner settings menu with Choose World expanded](Assets/outliner-settings.png)

| Option | Default | What it does |
| --- | --- | --- |
| **Picking Mode** | Off | Select a widget by hovering over it in the game viewport. Press **Esc** to exit. |
| **Choose World** | Auto | Pick a PIE world automatically or choose one manually. |
| **Auto Refresh** | On | Refresh the tree when a widget is added to or removed from the game viewport, or when a refresh is requested. The tab must be in the foreground. |
| **Refresh Every Frame** | Off | Refresh the widget tree each frame while **Auto Refresh** is on. |
| **Include Widgets from WidgetComponents** | On | Include widgets from registered screen-space and world-space `WidgetComponent` instances. |
| **Preview Text Content** | On | Show text widget content in the tree rows. |
| **Widget Visibility Icon Colorization** | On | Color the icons by each widget's own visibility setting. |
| **Widget Visualization** | On | Outline the selected widget in the game viewport. |
| **Widget Path Visualization** | Off | Include the selected widget's parents in the outline. Requires **Widget Visualization**. |
| **Enable Widget Statistics** | On | Show counts for the whole tree and the selected branch. |
| **Total Visibility Statistics** | Off | Add visible widget counts to the overall statistics. |
| **Selected Visibility Statistics** | Off | Add visible widget counts to the selected branch's statistics. |
| **Widget Debug Info** | Off | Show debug information in the tree rows. |

Both visibility counts require **Enable Widget Statistics**. The gear menu also provides **Copy Widgets Tree (ASCII Tree)** and **Open Widget Reflector**.

### Build switch

[`UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER`](Source/UMGOutlinerEditor/Public/UMGOutlinerWidgetPicker.h) is off by default (`0`), so UMG Outliner uses PIE viewport picking.

- On **UE 5.5**, you can use Widget Reflector picking. Set the switch to `1` and rebuild the plugin to enable it. This option was verified on UE 5.5.4 (Win64).
- On **UE 5.8 and later**, Widget Reflector picking is unavailable. Keep the switch at `0`.

## Widget sources

### Default viewport scan

By default, UMG Outliner uses `UWidgetBlueprintLibrary::GetAllWidgetsOfClass()` to find top-level `UUserWidget` instances in the viewport of the selected PIE world. Widgets added with `UUserWidget::AddToViewport()` or `UUserWidget::AddToPlayerScreen()` appear as roots, with their child widgets listed underneath.

### C++ integration

In your module's `.Build.cs`, add `UMGOutlinerEditor` as a dependency for editor builds. The plugin provides `WITH_UMGOUTLINER`. Guard the `#include "UMGOutlinerSubsystem.h"` and the related calls with `#ifdef WITH_UMGOUTLINER`.

`UUMGOutlinerSubsystem::Get()` accepts a `UWorld` or `UGameInstance` pointer. [C++ API](Source/UMGOutlinerEditor/Public/UMGOutlinerSubsystem.h)

#### Integrating with your UI framework

If your project hosts UI in its own Slate containers, call `UUMGOutlinerSubsystem::SetRootWidgets()` from your UI manager once the containers are mounted.

```cpp
#ifdef WITH_UMGOUTLINER
if (UUMGOutlinerSubsystem* UMGOutliner = UUMGOutlinerSubsystem::Get(GetWorld()))
{
    UMGOutliner->SetRootWidgets({HudRoot, MenuRoot});
}
#endif
```

- `HudRoot` and `MenuRoot` are example variable names. Pass the Slate root containers held by your UI manager. UMG Outliner keeps weak references to them.
- The plugin scans roots in the order you pass them. If you pass both a parent and a child container, the scan starts at the parent for that branch.
- Each call to `UUMGOutlinerSubsystem::SetRootWidgets()` replaces the root list for that game instance. Pass an empty array to return to the default viewport scan.

If your root is a `UWidget`, call `UWidget::GetCachedWidget()` after the widget is built and include the returned Slate widget in the root list.

Call `UUMGOutlinerSubsystem::RequestRefresh()` after adding, removing, or reordering child widgets in your containers. With **Auto Refresh** enabled and the **UMG Outliner** tab in the foreground, the next update rebuilds the tree for the world selected in **Choose World**. Click the refresh button in the panel for a one-off update.

#### Include WidgetComponents

1. In your override of `UWidgetComponent::BeginPlay()`, pass `this` to `UUMGOutlinerSubsystem::RegisterWidgetComponent()`.
2. In your override of `UWidgetComponent::EndPlay()`, pass `this` to `UUMGOutlinerSubsystem::UnregisterWidgetComponent()`.
3. Make sure **Include Widgets from WidgetComponents** is on in the gear menu. The tree shows the registered components' UMG widgets.

## License

[MIT](LICENSE)
