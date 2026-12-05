# UMG Outliner

[English](README.md) | [简体中文](README.zh-CN.md) | [繁體中文](README.zh-TW.md) | [日本語](README.ja.md) | 한국어

UMG Outliner는 PIE(Play In Editor) 실행 중 UMG 위젯을 실시간으로 조회하고 디버깅할 수 있는 언리얼 에디터 플러그인입니다.

- GitHub: <https://github.com/ichenpipi/UMGOutliner>
- Fab: <https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002>

![게임 뷰포트 옆에 배치된 위젯 트리, 디테일 패널, 애니메이션 타임라인](Assets/overview.png)

## 주요 기능

- **UMG Outliner**에서 원하는 PIE 월드의 실시간 위젯 계층을 탐색합니다. `UUserWidget`, `UPanelWidget`, 활성 `UListView` 엔트리, 등록된 `WidgetComponent`, 커스텀 Slate 루트 컨테이너를 모두 지원하며 위젯 이름이나 텍스트 내용으로 필터링할 수 있습니다.
- **Picking Mode**를 켜고 게임 뷰포트의 위젯 위에 마우스를 올리면 트리에서 해당 위젯이 바로 선택됩니다. 선택된 위젯은 뷰포트에 외곽선으로 표시되며, 부모 위젯 경로까지 함께 표시할 수도 있습니다.
- **UMG Details**에서 런타임 크기, 좌표, 지오메트리 정보를 확인하고 클래스 소스로 이동할 수 있습니다. 속성 수정은 에셋을 건드리지 않고 실행 중인 PIE 인스턴스에만 즉시 반영됩니다.
- **UMG Animations**에서 `UserWidget` 애니메이션을 이름으로 검색하고 읽기 전용 Sequencer 타임라인에서 트랙을 확인하거나, 라이브 위젯에서 바로 재생하고 플레이헤드를 드래그해 원하는 프레임을 미리 볼 수 있습니다.
- 클릭 한 번으로 가시성 전환, Volatile 위젯 및 클리핑 상태 인라인 표시, 이름/경로/ASCII 트리/`FName` ComparisonIndex 복사, 블루프린트 에셋 및 소유 Actor 이동, `ForceLayoutPrepass` / `InvalidateLayoutAndVolatility` 호출 등 디버깅에 필요한 보조 기능을 제공합니다.

## 설치

**Unreal Engine 5.5+**를 지원합니다. 에디터 모듈 지원 플랫폼은 Windows(Win64)와 macOS입니다.

### Fab에서 설치

1. [Fab](https://www.fab.com/listings/7ce8734e-c8f7-47f5-b577-426730fee002)에서 **UMG Outliner**를 받아 Epic Games Launcher를 통해 사용하는 엔진 버전에 설치합니다.
2. 프로젝트를 열고 **Edit > Plugins**에서 **UMG Outliner**를 활성화한 뒤 에디터를 재시작합니다.

### 소스에서 설치

소스에서 빌드하려면 현재 언리얼 엔진 버전과 호환되는 C++ 빌드 툴체인이 필요합니다.

1. 언리얼 에디터를 종료합니다.
2. 이 저장소를 클론하거나 **Code > Download ZIP**으로 내려받아 압축을 푼 뒤, 프로젝트의 `Plugins/UMGOutliner` 경로에 배치합니다. `UMGOutliner.uplugin` 파일이 해당 폴더 바로 아래에 있어야 합니다.
3. 프로젝트를 열고 플러그인 리빌드 안내가 나오면 빌드를 진행합니다.
4. **Edit > Plugins**에서 **UMG Outliner**를 활성화하고 필요 시 에디터를 재시작합니다.

## 사용법

### 패널 열기와 위젯 피킹

1. PIE를 실행하고 확인할 UI를 띄웁니다.
2. 레벨 에디터 툴바의 Play 버튼 옆 드롭다운(또는 에디터 **Tools** 메뉴)에서 **UMG Outliner**를 엽니다. **UMG Details**와 **UMG Animations**도 같은 메뉴에 있으며 세 패널 모두 자유롭게 도킹할 수 있습니다.
3. 툴바의 **Picking Mode**를 누르고 게임 뷰포트의 위젯에 마우스를 올리면 트리에서 자동으로 선택됩니다. **Esc** 키를 누르거나 트리 행을 클릭하면 피킹 모드가 종료됩니다.

![Picking Mode로 게임 뷰포트에서 위젯을 선택하는 모습](Assets/picking-mode.gif)

### 위젯 필터링과 PIE 월드 전환

상단 검색창에 위젯 이름이나 표시된 텍스트를 입력하면 트리가 실시간으로 필터링됩니다(텍스트 검색은 `UTextBlock`, `URichTextBlock`, `UEditableText`, `UEditableTextBox`, `UMultiLineEditableText`, `UMultiLineEditableTextBox` 지원). 검색창 안내 문구에는 마지막 새로고침 소요 시간(ms)도 표시됩니다.

멀티플레이어 PIE에서는 톱니바퀴 메뉴의 **Choose World**에서 대상 월드를 바꿀 수 있습니다. **Auto**는 Standalone을 우선 선택하고, 없으면 인덱스가 가장 작은 Client를 선택합니다. Dedicated Server는 뷰포트가 없어 서브시스템을 생성하지 않습니다.

![UMG Outliner에서 필터링된 위젯 트리](Assets/filtering.png)

### 트리 행 정보 읽기

트리의 각 행은 자주 확인하는 런타임 상태를 바로 보여줍니다.

- 빨간색 위젯 이름: 하위 Slate 위젯의 `IsVolatile()`이 true인 상태입니다. 매 프레임 다시 그려지거나 Invalidation 캐시를 깨는 위젯을 빠르게 찾을 수 있습니다.
- 인라인 태그: 텍스트 미리보기(**Preview Text Content**가 켜져 있을 때), `Transparent`(보이지만 `RenderOpacity`가 거의 0인 경우), 상속이 아닌 `Clipping` 및 `FlowDirectionPreference`, `WidgetComponent`의 렌더링 공간(`World` / `Screen`)과 소유 Actor 이름을 표시합니다. 태그에 마우스를 올리면 상세 값을 볼 수 있습니다.
- 호버 시 에셋 링크: `UserWidget` 행에 마우스를 올리면 오른쪽에 블루프린트 에셋 링크가 나타나며, 클릭하면 콘텐츠 브라우저에서 해당 에셋으로 이동합니다.
- 더블클릭: 해당 행을 펼치거나 접습니다.

### 가시성(눈) 아이콘

각 행 오른쪽 끝의 눈 아이콘은 해당 위젯 자체의 `ESlateVisibility`를 나타냅니다. 마우스를 올리면 정확한 열거형 값이 표시되고, 클릭하면 보이기/숨기기를 전환합니다. 클릭 시 위젯의 원래 표시/숨김 상태를 우선 복원하며, 원래 상태가 없는 경우에는 표시할 때 `SelfHitTestInvisible`, 숨길 때 `Collapsed`로 설정합니다. `WidgetComponent` 소속 위젯은 전환 시 `RequestRenderUpdate()`도 자동으로 호출합니다.

**Widget Visibility Icon Colorization**을 켜면 다섯 가지 가시성이 색상으로 구분됩니다.

![위젯 트리 오른쪽의 다섯 가지 가시성 아이콘](Assets/visibility-icons.png)

| 아이콘 | UMG 가시성 | 동작 |
| --- | --- | --- |
| 빨간색 눈 | `Visible` | 표시되며 히트 테스트 대상에 포함됩니다. |
| 초록색 눈 | `SelfHitTestInvisible` | 표시됩니다. 자기 자신은 히트 테스트를 건너뛰고 자식 위젯은 그대로 유지합니다. |
| 파란색 눈 | `HitTestInvisible` | 표시됩니다. 자기 자신과 모든 자식 위젯이 히트 테스트에서 제외됩니다. |
| 주황색 빗금 눈 | `Hidden` | 숨겨지지만 레이아웃 공간은 계속 차지합니다. |
| 흰색 빗금 눈 | `Collapsed` | 숨겨지며 레이아웃 공간도 차지하지 않습니다. |

### 속성 확인·수정과 컨텍스트 메뉴

트리에서 위젯을 선택하면 **UMG Details**에 상세 정보가 열립니다. 상단에는 클래스 아이콘, 읽기 전용 이름, `Is Variable` 상태, 클래스 소스 바로가기 링크가 표시됩니다. 접고 펼 수 있는 **Transform** 영역에서는 `DesiredSize`, `LocalSize`, `LocalPosition`, `ViewportPosition`, `ScreenPosition`, `Scale`, `Geometry (TickSpace)`를 실시간으로 확인할 수 있습니다. 아래 속성 뷰에서 수정한 값은 실행 중인 PIE 인스턴스에 즉시 적용되며(`WidgetComponent`의 경우 렌더링 갱신도 자동 요청), 프로젝트 에셋은 변경되지 않습니다.

**UMG Outliner**의 행을 우클릭하면 다음 작업을 실행할 수 있습니다.

- **Selection / TreeView**: `Clear Selection`, `Expand (Recursive)`, `Collapse (Recursive)`, `Collapse All`.
- **Widget**: `Copy Widget Name`, `Copy Widget Class Name`, `Copy Widget Path`(루트 위젯 제외), `Set Widget Visibility`, `Call Widget Function`(`ForceLayoutPrepass`, `InvalidateLayoutAndVolatility`), `Widget Debug > Copy Widget Name Comparison Index`(C++ 디버거에서 `NamePrivate.ComparisonIndex.Value == 12345` 같은 조건부 중단점을 걸 때 유용합니다).
- **Scene**(등록된 `WidgetComponent` 위젯): 레벨 에디터에서 `Select Owner Actor` 또는 `Select Owner Component` 선택.
- **Asset**(블루프린트 기반 `UserWidget`): 콘텐츠 브라우저에서 찾는 `Show Asset` 및 `Copy Asset Object Path`.

![가시성 설정과 디버깅 메뉴가 포함된 위젯 우클릭 메뉴](Assets/widget-context-menu.png)

### 애니메이션 미리보기

1. **UMG Outliner**에서 `UserWidget` 또는 그 하위 위젯을 선택합니다.
2. **UMG Animations**에서 이름으로 애니메이션을 검색할 수 있으며, 항목을 우클릭해 애니메이션 이름을 복사할 수 있습니다.
3. 애니메이션을 클릭하면 읽기 전용 Sequencer 타임라인에 로드됩니다. 더블클릭하면 실행 중인 위젯에서 바로 재생되고, 플레이헤드를 드래그하면 원하는 프레임의 상태를 확인할 수 있습니다.

![PIE 실행 중 위젯에서 두 개의 UMG 애니메이션을 미리 보는 모습](Assets/animation-preview.gif)

## 툴바와 설정

**UMG Outliner** 툴바에는 검색창, 지우기 버튼(트리가 비어 있지 않을 때 표시), 수동 새로고침 버튼, **Auto Refresh** 토글, **Picking Mode** 토글, 톱니바퀴 메뉴가 있습니다. 저장되는 설정은 **Editor Settings > Plugins > UMG Outliner**에서도 확인할 수 있습니다.

![Choose World가 펼쳐진 톱니바퀴 설정 메뉴](Assets/outliner-settings.png)

| 옵션 | 기본값 | 설명 |
| --- | --- | --- |
| **Choose World** | Auto | 조회할 PIE 월드를 선택합니다. |
| **Auto Refresh** | 켜짐 | **UMG Outliner** 탭이 포그라운드에 있을 때 뷰포트 위젯 추가/제거 또는 `RequestRefresh()` 호출 시 트리를 자동으로 다시 구성합니다. 툴바에도 같은 토글이 있습니다. |
| **Refresh Every Frame** | 꺼짐 | **Auto Refresh**가 켜진 상태에서 매 프레임 트리를 갱신합니다. |
| **Include Widgets from WidgetComponents** | 켜짐 | 등록된 스크린 공간 및 월드 공간 `WidgetComponent`의 위젯을 트리에 포함합니다. |
| **Preview Text Content** | 켜짐 | 텍스트 위젯의 내용을 트리 행에 인라인으로 표시합니다. |
| **Widget Visibility Icon Colorization** | 켜짐 | `ESlateVisibility` 값에 따라 눈 아이콘에 색상을 입힙니다. |
| **Widget Visualization** | 켜짐 | 선택한 위젯의 외곽선을 게임 뷰포트에 표시합니다. |
| **Widget Path Visualization** | 꺼짐 | 선택한 위젯과 함께 부모 위젯들까지 외곽선으로 표시합니다(**Widget Visualization** 필요). |
| **Enable Widget Statistics** | 켜짐 | 하단 **Statistics** 바를 표시해 전체 트리와 선택 분기의 `RootWidget` / `ChildWidget`, `Widget`, `UserWidget`, `CanvasPanel` 수를 보여줍니다. 바의 접기 화살표와 동기화됩니다. |
| **Total Visibility Statistics** | 꺼짐 | `Total` 통계 옆 괄호 안에 보이는 위젯 수를 추가합니다(**Enable Widget Statistics** 필요). |
| **Selected Visibility Statistics** | 꺼짐 | `Selected` 통계 옆 괄호 안에 보이는 위젯 수를 추가합니다(**Enable Widget Statistics** 필요). |
| **Widget Debug Info** | 꺼짐 | 각 행 오른쪽에 Slate의 지속 렌더링 레이어 `LayerId\|OutgoingLayerId`를 표시합니다(마우스를 올리면 `bParentEnabled` 확인 가능). |

톱니바퀴 메뉴에는 **Copy Widgets Tree (ASCII Tree)**(위젯 이름, 클래스, 가시성, `RenderOpacity`가 포함된 텍스트 트리 복사)와 **Open Widget Reflector**도 포함되어 있습니다.

### 빌드 스위치: Widget Reflector 피커

[`UMGOUTLINER_USE_WIDGET_REFLECTOR_PICKER`](Source/UMGOutlinerEditor/Public/UMGOutlinerWidgetPicker.h)는 기본값이 `0`이며 PIE 뷰포트 피킹을 사용합니다.

- **UE 5.5**: 이 매크로를 `1`로 바꾸고 플러그인을 다시 빌드하면 Widget Reflector 기반 피킹을 사용할 수 있습니다(UE 5.5.4 Win64에서 검증).
- **UE 5.8+**: Widget Reflector 피킹은 사용할 수 없으므로 `0`으로 유지하세요.

## 위젯 소스와 C++ 연동

기본적으로 플러그인은 `UWidgetBlueprintLibrary::GetAllWidgetsOfClass()`로 선택된 PIE 월드 뷰포트의 최상위 `UUserWidget`을 수집합니다. `AddToViewport()`나 `AddToPlayerScreen()`으로 추가한 위젯은 자동으로 루트 노드로 표시됩니다.

커스텀 Slate 컨테이너로 UI를 관리하거나 `WidgetComponent` 위젯을 함께 조회하려면 [`UUMGOutlinerSubsystem`](Source/UMGOutlinerEditor/Public/UMGOutlinerSubsystem.h)을 통해 연동할 수 있습니다.

### 모듈 설정

모듈의 `.Build.cs`에서 에디터 빌드일 때만 `UMGOutlinerEditor` 의존성을 추가합니다.

```csharp
if (Target.bBuildEditor)
{
    PrivateDependencyModuleNames.Add("UMGOutlinerEditor");
}
```

플러그인 모듈은 `WITH_UMGOUTLINER=1`을 정의합니다. `#include "UMGOutlinerSubsystem.h"`와 관련 호출을 `#ifdef WITH_UMGOUTLINER`로 감싸세요. `UUMGOutlinerSubsystem::Get()`은 `UWorld*` 또는 `UGameInstance*`를 받을 수 있습니다.

### 커스텀 Slate 루트 컨테이너 등록

UI 매니저가 루트 Slate 컨테이너를 마운트한 뒤 `SetRootWidgets()`로 등록합니다.

```cpp
#ifdef WITH_UMGOUTLINER
if (UUMGOutlinerSubsystem* UMGOutliner = UUMGOutlinerSubsystem::Get(GetWorld()))
{
    UMGOutliner->SetRootWidgets({HudRoot, MenuRoot});
}
#endif
```

- UI 시스템이 관리하는 `TSharedPtr<SWidget>` 루트 컨테이너를 전달합니다(`HudRoot`, `MenuRoot`는 예시 이름입니다). 플러그인 내부에서는 약참조만 유지합니다.
- 전달한 순서대로 스캔합니다. 부모 컨테이너와 자식 컨테이너를 함께 넘기면 해당 분기는 부모 컨테이너부터 한 번에 펼칩니다.
- 호출할 때마다 해당 `UGameInstance`의 루트 목록이 교체되며 새로고침이 자동 요청됩니다. 빈 배열 `{}`을 넘기면 기본 뷰포트 스캔으로 돌아갑니다.
- 루트가 `UWidget`이라면 생성 후 `GetCachedWidget()`으로 얻은 `SWidget`을 전달하세요.
- 이후 컨테이너 안에서 자식 위젯을 추가, 제거 또는 순서 변경할 때 `UMGOutliner->RequestRefresh()`를 호출합니다. **Auto Refresh**가 켜져 있고 **UMG Outliner** 탭이 포그라운드에 있으면 다음 갱신 시 현재 선택된 월드의 트리를 다시 구성합니다.

### WidgetComponent 등록

1. `UWidgetComponent` 파생 클래스의 `BeginPlay()`에서 `UUMGOutlinerSubsystem::RegisterWidgetComponent(this)`를 호출합니다.
2. `EndPlay()`에서 `UUMGOutlinerSubsystem::UnregisterWidgetComponent(this)`를 호출합니다.
3. 톱니바퀴 메뉴의 **Include Widgets from WidgetComponents**가 켜져 있는지 확인합니다.

등록과 해제 모두 트리 새로고침을 자동으로 요청합니다.

## 라이선스

[MIT](LICENSE)
