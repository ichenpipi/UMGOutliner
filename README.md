# UMG Outliner

English | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

UMG Outliner is an Unreal Editor plugin for inspecting and debugging live UMG widgets during Play In Editor (PIE).

- GitHub: <https://github.com/ichenpipi/UMGOutliner>
- Fab: <https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002>

![Widget tree, details panel, and animation timeline alongside the game viewport](Assets/overview.png)

## What it does

- Browse the live widget hierarchy for any PIE world in **UMG Outliner**, including `UUserWidget`, `UPanelWidget`, active `UListView` entries, registered `WidgetComponent` instances, and custom Slate root containers. Filter by widget name or text content.
- Pick widgets directly in the game viewport with **Picking Mode** and outline the selected widget (plus its parent chain if needed).
- Inspect live transform and geometry metrics, jump to the widget's class source, and edit properties on the running PIE instance in **UMG Details** without modifying assets.
- Search a `UserWidget`'s animations, inspect tracks on a read-only Sequencer timeline, play them live, or scrub the playhead in **UMG Animations**.
- Toggle visibility in one click, spot volatile widgets and clipping settings inline, copy names, paths, ASCII trees, or `FName` comparison indices, jump to Blueprint assets or owning Actors, and invoke `ForceLayoutPrepass` or `InvalidateLayoutAndVolatility`.

## Installation

Requires **Unreal Engine 5.5+**. The editor module supports Windows (Win64) and macOS.

### From Fab

1. Get **UMG Outliner** on [Fab](https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002) and install it to your engine via the Epic Games Launcher.
2. Open your project, go to **Edit > Plugins**, enable **UMG Outliner**, and restart the editor.

### From source

Installing from source requires a C++ toolchain matching your Unreal Engine version.

1. Close Unreal Editor.
2. Clone this repository (or use **Code > Download ZIP** and extract it) into `Plugins/UMGOutliner` inside your project, so `UMGOutliner.uplugin` sits directly inside that folder.
3. Open your project and let Unreal rebuild the plugin if prompted.
4. Go to **Edit > Plugins**, enable **UMG Outliner**, and restart the editor if prompted.

## Usage

### Open the panels and pick widgets

1. Start PIE and open the UI you want to inspect.
2. Open **UMG Outliner** from the dropdown next to the Play button in the Level Editor toolbar (or from the editor **Tools** menu). **UMG Details** and **UMG Animations** live in the same menu; all three are dockable tabs.
3. Click **Picking Mode** on the toolbar and hover over a widget in the game viewport to locate it in the tree. Press **Esc** (or select any row in the tree) to exit Picking Mode.

![Picking a widget in the game viewport](Assets/picking-mode.gif)

### Filter widgets and switch PIE worlds

Use the search box to filter the tree by widget name or displayed text (supports `UTextBlock`, `URichTextBlock`, `UEditableText`, `UEditableTextBox`, `UMultiLineEditableText`, and `UMultiLineEditableTextBox`). The search box placeholder also reports the last refresh duration in milliseconds.

In multiplayer PIE, open the gear menu and pick a target under **Choose World**. **Auto** prefers Standalone, then the lowest-index Client. Dedicated Server instances have no viewport and do not create the subsystem.

![Filtered widget tree in UMG Outliner](Assets/filtering.png)

### Read the tree rows

Each row surfaces runtime state directly in the hierarchy:

- Red widget name: the underlying Slate widget has `IsVolatile()` enabled, which helps identify widgets forcing per-frame repaints or breaking invalidation.
- Inline tags: text content previews (when **Preview Text Content** is on), `Transparent` (visible with near-zero `RenderOpacity`), non-inherited `Clipping` and `FlowDirectionPreference` values, and `World` / `Screen` plus the owning Actor label for `WidgetComponent` widgets. Hover over the tags to inspect full details.
- Asset link on hover: hovering over a `UserWidget` row shows its Blueprint asset link on the right; click it to sync the Content Browser to that asset.
- Double-click: expands or collapses that row.

### Visibility icons

The eye icon at the right edge of each row reflects the widget's own `ESlateVisibility`. Hover over it to see the exact value, or click it to toggle visibility. Clicking restores the widget's initial visible or hidden state when available, and otherwise falls back to `SelfHitTestInvisible` (when showing) or `Collapsed` (when hiding). For `WidgetComponent` widgets, toggling also calls `RequestRenderUpdate()`.

With **Widget Visibility Icon Colorization** enabled, five colors distinguish each visibility mode:

![Five color-coded visibility icons in the widget tree](Assets/visibility-icons.png)

| Icon | UMG visibility | Behavior |
| --- | --- | --- |
| Red eye | `Visible` | Visible and hit-testable. |
| Green eye | `SelfHitTestInvisible` | Visible. Skips hit testing on the widget itself; children remain hit-testable. |
| Blue eye | `HitTestInvisible` | Visible. Skips hit testing on the widget and all its children. |
| Orange crossed-out eye | `Hidden` | Hidden, but still occupies layout space. |
| White crossed-out eye | `Collapsed` | Hidden and occupies no layout space. |

### Inspect properties and use the context menu

Select any widget to inspect it in **UMG Details**. The header shows the widget's icon, read-only name, `Is Variable` status, and a link to open its class source. The collapsible **Transform** section displays live `DesiredSize`, `LocalSize`, `LocalPosition`, `ViewportPosition`, `ScreenPosition`, `Scale`, and `Geometry (TickSpace)`. Property edits apply immediately to the running PIE instance (and refresh `WidgetComponent` rendering automatically) without changing project assets.

Right-click a row in **UMG Outliner** for quick actions:

- **Selection / TreeView**: `Clear Selection`, `Expand (Recursive)`, `Collapse (Recursive)`, `Collapse All`.
- **Widget**: `Copy Widget Name`, `Copy Widget Class Name`, `Copy Widget Path` (non-root widgets), `Set Widget Visibility`, `Call Widget Function` (`ForceLayoutPrepass`, `InvalidateLayoutAndVolatility`), and `Widget Debug > Copy Widget Name Comparison Index` (useful for C++ conditional breakpoints such as `NamePrivate.ComparisonIndex.Value == 12345`).
- **Scene** (for registered `WidgetComponent` widgets): `Select Owner Actor` and `Select Owner Component` in the Level Editor.
- **Asset** (for Blueprint `UserWidget` instances): `Show Asset` in the Content Browser and `Copy Asset Object Path`.

![Widget context menu with visibility and debug actions](Assets/widget-context-menu.png)

### Preview animations

1. Select a `UserWidget` (or any child widget inside it) in **UMG Outliner**.
2. In **UMG Animations**, filter animations by name or right-click an item to copy its name.
3. Click an animation to load it into the read-only Sequencer timeline. Double-click to play it on the live widget, or scrub the playhead to inspect a specific frame.

![Previewing two UMG animations on a live widget during PIE](Assets/animation-preview.gif)

## Toolbar and settings

The **UMG Outliner** toolbar includes the search box, a **Clear** button (shown when the tree is non-empty), a manual **Refresh** button, the **Auto Refresh** toggle, the **Picking Mode** toggle, and the gear menu. Persistent options are also available under **Editor Settings > Plugins > UMG Outliner**.

![UMG Outliner gear menu with Choose World expanded](Assets/outliner-settings.png)

| Option | Default | Description |
| --- | --- | --- |
| **Choose World** | Auto | Select which PIE world to inspect. |
| **Auto Refresh** | On | Rebuilds the tree when widgets are added to or removed from the viewport, or when `RequestRefresh()` is called, while the **UMG Outliner** tab is in the foreground. Also on the toolbar. |
| **Refresh Every Frame** | Off | Rebuilds the tree every frame when **Auto Refresh** is on. |
| **Include Widgets from WidgetComponents** | On | Includes widgets from registered screen-space and world-space `WidgetComponent` instances. |
| **Preview Text Content** | On | Displays text widget content inline in tree rows. |
| **Widget Visibility Icon Colorization** | On | Color-codes visibility eye icons by `ESlateVisibility`. |
| **Widget Visualization** | On | Outlines the selected widget in the game viewport. |
| **Widget Path Visualization** | Off | Also outlines ancestor widgets in the viewport. Requires **Widget Visualization**. |
| **Enable Widget Statistics** | On | Shows the bottom **Statistics** bar (`RootWidget` / `ChildWidget`, `Widget`, `UserWidget`, and `CanvasPanel` counts for the whole tree and the selected branch). Syncs with the bar's collapse arrow. |
| **Total Visibility Statistics** | Off | Appends visible counts in parentheses to the `Total` row. Requires **Enable Widget Statistics**. |
| **Selected Visibility Statistics** | Off | Appends visible counts in parentheses to the `Selected` row. Requires **Enable Widget Statistics**. |
| **Widget Debug Info** | Off | Displays Slate's persistent `LayerId\|OutgoingLayerId` on each row (hover for `bParentEnabled`). |

The gear menu also includes **Copy Widgets Tree (ASCII Tree)** (copies the hierarchy with widget name, class, visibility, and `RenderOpacity`) and **Open Widget Reflector**.

### Build switch: Widget Reflector picker

[`UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER`](Source/UMGOutlinerEditor/Public/UMGOutlinerWidgetPicker.h) defaults to `0`, using PIE viewport picking.

- **UE 5.5**: You can set this macro to `1` and rebuild the plugin to use Widget Reflector picking instead (verified on UE 5.5.4 Win64).
- **UE 5.8+**: Widget Reflector picking is unavailable; leave it at `0`.

## Widget sources and C++ integration

By default, UMG Outliner collects top-level `UUserWidget` instances in the selected PIE world via `UWidgetBlueprintLibrary::GetAllWidgetsOfClass()`. Widgets added with `AddToViewport()` or `AddToPlayerScreen()` appear as roots with their hierarchies underneath.

If your project mounts UI inside custom Slate containers or uses `WidgetComponent` instances, connect them through [`UUMGOutlinerSubsystem`](Source/UMGOutlinerEditor/Public/UMGOutlinerSubsystem.h).

### Module setup

Add `UMGOutlinerEditor` only for editor builds in your module's `.Build.cs`:

```csharp
if (Target.bBuildEditor)
{
    PrivateDependencyModuleNames.Add("UMGOutlinerEditor");
}
```

The module exports `WITH_UMGOUTLINER=1`. Wrap `#include "UMGOutlinerSubsystem.h"` and all calls in `#ifdef WITH_UMGOUTLINER`. `UUMGOutlinerSubsystem::Get()` accepts either a `UWorld*` or a `UGameInstance*`.

### Custom Slate root containers

After your UI manager mounts its root Slate containers, register them with `SetRootWidgets()`:

```cpp
#ifdef WITH_UMGOUTLINER
if (UUMGOutlinerSubsystem* UMGOutliner = UUMGOutlinerSubsystem::Get(GetWorld()))
{
    UMGOutliner->SetRootWidgets({HudRoot, MenuRoot});
}
#endif
```

- Pass the root `TSharedPtr<SWidget>` containers managed by your UI system (`HudRoot` and `MenuRoot` are placeholders). UMG Outliner stores weak references to them.
- Containers are scanned in the order provided. If you pass both a parent and a child container, scanning starts at the parent for that branch.
- Each call replaces the root list for that `UGameInstance` and automatically requests a refresh. Pass an empty array `{}` to switch back to the default viewport scan.
- If your root is a `UWidget`, call `GetCachedWidget()` after it is constructed and pass the resulting `SWidget`.
- Whenever your UI manager adds, removes, or reorders children inside those containers later, call `UMGOutliner->RequestRefresh()`. When **Auto Refresh** is on and the **UMG Outliner** tab is in the foreground, the next update rebuilds the tree for the active world.

### Registering WidgetComponents

1. In your `UWidgetComponent` subclass's `BeginPlay()`, call `UUMGOutlinerSubsystem::RegisterWidgetComponent(this)`.
2. In `EndPlay()`, call `UUMGOutlinerSubsystem::UnregisterWidgetComponent(this)`.
3. Keep **Include Widgets from WidgetComponents** enabled in the gear menu.

Both calls automatically request a tree refresh.

## License

[MIT](LICENSE)
