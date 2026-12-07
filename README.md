# Interactive 3D Virtual Exhibition

## 1. 사용 언어 · 라이브러리

| 항목 | 버전 |
|---|---|
| C++ | C++17 |
| 그래픽스 API | OpenGL 4.1 Core Profile, GLSL 410 |
| GLFW | 3.4 (FetchContent) |
| GLAD | glad 0.1.36 으로 생성한 OpenGL 4.1 Core 로더 (`external/glad/`) |
| GLM | 1.0.1 (FetchContent) |
| Dear ImGui | 1.91.8 (FetchContent) |
| CMake | 3.20 이상 (프리셋을 쓰려면 3.21 이상) |
| clang-format / clang-tidy | 23.1.3 |

허용된 라이브러리(GLFW, GLAD, GLM, Dear ImGui) 외에는 쓰지 않는다.

## 2. 환경 셋팅

| OS | 설치할 것 |
|---|---|
| Windows (MSVC) | Visual Studio 2022 이상 → **"C++를 사용한 데스크톱 개발"** 워크로드. 오른쪽 목록에서 **Windows 11 SDK** 와 **Windows용 C++ CMake 도구** 가 체크돼 있어야 한다. 일반 터미널에서도 `cmake` 를 쓰려면 `winget install Kitware.CMake` |
| Windows (MinGW) | MinGW-w64 GCC, Ninja, CMake 를 PATH 에 추가 (w64devkit 또는 MSYS2) |
| Linux (Ubuntu/Debian) | `sudo apt install build-essential cmake git libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxext-dev libgl-dev` |
| macOS | `xcode-select --install`, `brew install cmake` |

처음 configure 할 때 라이브러리를 내려받으므로 인터넷이 필요하다.

> Windows 에서는 프로젝트를 짧은 경로(예: `C:\dev\...`)에 둔다. 내려받은 라이브러리가 깊은 폴더에 풀려
> 260자 경로 제한에 걸리면 configure 가 실패한다.

린트 도구(clang-format, clang-tidy 23.1.3)는 아래 스크립트 하나로 설치한다. 세 OS 공통이고 CMake 만 있으면 된다
(pip · 관리자 권한 · PATH 수정 불필요). `FinalProject/` 폴더에서 실행한다.

```bash
cmake -P scripts/install-lint-tools.cmake
```

- 받은 도구는 `.tools/llvm/bin/` 에 풀리고 CMake 가 자동으로 찾는다. git 에는 올라가지 않는다.
- 다시 설치하려면 `-DFORCE=ON` 을 앞에 붙이고, 지우려면 `.tools` 폴더를 지운다.

## 3. 빌드 · 테스트

`FinalProject/` 폴더에서 실행한다. `<preset>` 자리에 자기 환경의 프리셋 이름을 넣는다.

| 프리셋 | 환경 | 실행 파일 |
|---|---|---|
| `windows-msvc` | Visual Studio (MSVC) | `build\windows-msvc\bin\Debug\VirtualExhibition.exe` |
| `windows-mingw` | MinGW GCC + Ninja | `build\windows-mingw\bin\VirtualExhibition.exe` |
| `linux` | GCC + Makefiles | `./build/linux/bin/VirtualExhibition` |
| `macos` | Apple Clang + Makefiles | `./build/macos/bin/VirtualExhibition` |

```bash
cmake --preset <preset>
```

```bash
cmake --build --preset <preset>
```

```bash
ctest --preset <preset>
```

- 기본은 Debug 빌드다. Release 는 `cmake --preset <preset> -DCMAKE_BUILD_TYPE=Release`
  (`windows-msvc` 는 `cmake --build --preset windows-msvc --config Release`).
- 테스트는 `tests/` 에 `<이름>Test.cpp` 를 추가하면 자동으로 포함된다. 쓰는 법은 `tests/TestFramework.h` 맨 위 주석에 있다.

실행 중 조작 (ImGui 창 위에서 시작한 클릭과 휠은 패널이 쓴다):

| 입력 | 동작 |
|---|---|
| 오른쪽 버튼 드래그 | 시점 돌리기 |
| 왼쪽 버튼 드래그 | 부품을 집어 옮기기 |
| W A S D | 바라보는 방향 기준으로 바닥과 평행하게 걷기 |
| Shift + W A S D | 빠르게 걷기 |
| Q / Z | 눈높이 올리기 / 내리기 (Shift 와 함께 누르면 빠르게). 바닥 1.5 m 위부터 천장 조명 아래까지 |
| X | 엔진 외피 X-ray 켜기 / 끄기 |
| F1 | ImGui 패널 보이기 / 숨기기 |
| Esc | 종료 |

Assembly 패널:

| 기능 | 동작 |
|---|---|
| Assembly Progress | 전체 조립 슬롯 중 조립된 슬롯의 수와 진행률 표시 |
| Remaining Parts | 아직 조립되지 않은 부품 목록 표시 |
| Exploded View | 0~1 사이의 슬라이더로 분해 정도 조절 |
| Auto Assemble | 중앙 엔진 단상에서 부품을 순차적으로 자동 조립 |
| Disassemble All | 모든 부품을 분해하고 초기 전시 위치로 복원 |
| X-ray casing | 엔진 외피(블록 · 헤드 · 헤드 캡 · 오일팬)를 반투명하게 해 내부를 보여 줌 (X 키와 같음) |
| Start Engine / Stop Engine | 엔진 구동 시작 · 정지 |
| RPM | 엔진 회전 속도 조절 (10~180 RPM) |

- 분해도 표시 중에는 부품 드래그를 제한한다.
- 분해도는 렌더링 위치에만 적용되며 실제 조립 상태는 유지된다.
- 자동 조립은 Collision 설정에 따라 BVH 최종 위치 충돌 검사를 수행한다.
- 자동 조립 및 전체 분해에는 0.3초 보간 애니메이션을 적용한다.
- 조립이 완료되고 Exploded View 가 0일 때 엔진을 구동할 수 있다.
- 엔진은 직렬 4기통으로 구성된다.
- 피스톤 및 커넥팅 로드 4세트, 밸브 및 스프링 16세트,
  캠샤프트 2개, 점화 플러그 4개를 사용한다.
- 같은 종류의 부품은 하나의 조립 단위로 관리한다.
- 전체 조립 슬롯은 10개이다.
- 엔진 구동 중에는 부품 드래그 및 조립 · 분해를 제한한다.
- 엔진 구동을 정지하면 기존 조립 상태로 돌아간다.
- X-ray 는 외피의 정면을 투명하게, 윤곽을 진하게 남긴다. 켜고 끌 때 0.35초 동안 서서히 바뀌고, 엔진 구동 중에도 쓸 수 있다.

코드 검사:

| 하고 싶은 것 | 명령 |
|---|---|
| 코드 서식 자동 정리 | `cmake --build --preset <preset> --target format` |
| 정리 안 된 곳 검사 | `cmake --build --preset <preset> --target format-check` |
| 빌드하면서 clang-tidy 검사 | `cmake --preset <preset> -DVE_CLANG_TIDY=ON` 후 평소처럼 빌드 (`windows-msvc` 는 Visual Studio 코드 분석으로 돌고, 결과가 오류 목록에도 나온다) |

## 4. 모듈 구조

```mermaid
graph TD
    app["app<br/>실행 파일 VirtualExhibition<br/>App(메인 루프), main"]
    exhibition["exhibition<br/>room/ · exhibits/ · ui/"]
    engine["engine<br/>platform/ · gfx/ · scene/ · render/ · interaction/"]
    core["core<br/>GL 없는 기반 코드 · math/ · geometry/"]
    tests["tests<br/>unit_tests"]

    app --> exhibition
    exhibition --> engine
    exhibition --> core
    engine --> core
    tests -.-> exhibition

    core -.-> glm[(GLM)]
    engine -.-> glad[(GLAD)]
    engine -.-> glfw[(GLFW)]
    engine -.-> imgui[(Dear ImGui)]
```

| 모듈 (CMake 타깃) | 하는 일 | 하위 폴더 [담당] |
|---|---|---|
| `app` (`VirtualExhibition`) | 모든 모듈을 조립하는 메인 루프 | [코어] |
| `exhibition` (`ve_exhibition`) | 전시관 내용 | `room/` 방·전시대·조명 [A], `exhibits/` 전시물·데이터 로더·엔진 구동 [B], `ui/` ImGui 패널 [B] |
| `engine` (`ve_engine`) | 화면에 그리고 조작하는 공통 기능 | `platform/` 창·입력·ImGui 초기화, `gfx/` OpenGL 래퍼, `scene/` Transform·Entity·Camera, `interaction/` 피킹·조립 규칙 [코어], `render/` 렌더러·PBR [코어]·그림자 [A] |
| `core` (`ve_core`) | GL·GLFW 없는 기반 코드 (수학, FrameTimer, 입력 상태, 에셋 경로) | `math/` Aabb, `geometry/` MeshData·기본 도형·OBJ 로더 [코어] |

- 상위 모듈은 하위 모듈만 쓴다.
  - 반대 방향으로 의존하면 configure 가 실패한다 (`cmake/ProjectModules.cmake`).
  - `core` 에서 GL·GLFW 헤더를 include 하면 컴파일 에러가 난다.
- 모듈마다 `src/<모듈>/CMakeLists.txt` 가 있다. 하위 폴더는 정리와 담당 구분용이고, 그 안의 파일은 자동으로 빌드에 포함된다.
- include 는 모듈 이름부터 쓴다: `#include "engine/platform/Window.h"`
- 셰이더는 `assets/shaders/`, 모델(OBJ)은 `assets/models/` 에 둔다. 코드에서는 `assetPath("models/piston.obj")`
  (`core/AssetPath.h`) 로 경로를 만든다. 기준 폴더는 CMake 가 넣어 주므로 어디서 실행해도 같은 파일을 찾는다.
- 전시할 부품 목록은 `exhibition/exhibits/Exhibits.cpp` 의 `exhibitSpecs()` 에 있다. OBJ 경로, 색, 바닥 위 자리를
  한 줄씩 적으면 시작할 때 읽어서 바닥(y = 0)에 놓는다. 읽지 못한 파일은 1 m 상자로 대신 그린다.
- 좌표계는 오른손 좌표계이고 Y축이 위, 길이 1 = 1 m 이다. 삼각형은 앞면에서 볼 때 정점이 반시계 순서로 놓인다
  (`core/geometry/MeshData.h`).
