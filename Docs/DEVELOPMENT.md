# 이 포크를 고칠 때

새 명령을 넣었는데 **"그런 도구가 없다"** 고 나오는 일이 반복됐습니다. 대부분 코드가 아니라 반영 절차를 건너뛴 탓입니다. 여기에 정리해 둡니다.

## 사본이 세 군데 있습니다

| 무엇 | 어디 | 역할 |
|---|---|---|
| Python 서버 | `Python/` | **라이브.** 프로젝트의 `.mcp.json`이 이 경로를 직접 가리킵니다 |
| C++ 플러그인 (라이브) | `<프로젝트>/Plugins/UnrealMCP` | 에디터가 실제로 빌드·로드하는 것 |
| C++ 플러그인 (미러) | `MCPGameProject/Plugins/UnrealMCP` | 저장소에 커밋되는 사본 |

**C++을 고치면 라이브와 미러를 손으로 맞춰야 합니다.** 한쪽만 고치면 클론한 사람에게는 기능이 아예 없거나, 내 에디터에만 없습니다.

```bash
diff -rq "<프로젝트>/Plugins/UnrealMCP/Source/UnrealMCP" \
         "MCPGameProject/Plugins/UnrealMCP/Source/UnrealMCP"
```

커밋 전에 이게 비어 있어야 합니다.

## 무엇을 고쳤느냐에 따라 재시작 대상이 다릅니다

| 고친 것 | 해야 할 일 |
|---|---|
| Python만 | **MCP 클라이언트(Claude Code 등) 재시작.** 에디터는 켜 둬도 됩니다 |
| C++ | 에디터 **완전히 종료** → 빌드 → 에디터 재시작 |
| 둘 다 | 위 둘 다 |

새 도구는 클라이언트가 시작할 때 한 번만 목록을 읽습니다. **Python을 고치고 클라이언트를 재시작하지 않으면 영원히 안 보입니다.** 가장 흔한 원인입니다.

### C++ 빌드

에디터를 **먼저 완전히 닫으세요.** DLL이 잠겨 있으면 링크가 실패합니다.

```bash
"<엔진경로>/Engine/Build/BatchFiles/Build.bat" \
    <프로젝트>Editor Win64 Development \
    -Project="<프로젝트 .uproject 전체경로>" -WaitMutex
```

에디터를 껐다 켜는 것만으로는 **재빌드되지 않습니다.** DLL이 있고 엔진 버전이 맞으면 언리얼은 소스가 더 새것인지 보지 않고 옛 DLL을 그대로 로드합니다. 헤더에 선언을 추가한 경우 Live Coding(Ctrl+Alt+F11)도 자주 실패합니다.

## 명령 하나를 추가하는 자리

C++ 쪽은 **세 곳**을 건드려야 합니다. 하나라도 빠지면 조용히 `Unknown command`가 됩니다.

1. `Public/Commands/UnrealMCP<영역>Commands.h` — 핸들러 선언
2. `Private/Commands/UnrealMCP<영역>Commands.cpp` — `HandleCommand`의 분기 + 핸들러 구현
3. `Private/UnrealMCPBridge.cpp` — 커맨드 이름을 해당 영역으로 보내는 분기

Python 쪽은 `Python/tools/<영역>_tools.py`에 `@mcp.tool()` 함수를 하나 더합니다. **데코레이터를 빼면 함수는 있는데 도구로는 안 보입니다.**

## 문서

`Docs/Tools/`의 손으로 쓴 md들은 포크 시점(2026-07)에 멈춰 있습니다. 믿지 마세요.

실제 목록은 소스에서 뽑습니다.

```bash
python Python/scripts/gen_tool_docs.py
```

`Docs/Tools/TOOL_REFERENCE.md`를 다시 만들고, **어긋난 것까지 같이 적어 줍니다**:

- 플러그인에는 있는데 Python 래퍼가 없는 커맨드 (= 부를 수 없음)
- `@mcp.tool()`이 빠진 Python 함수 (= 도구로 안 보임)

도구를 더하거나 지웠으면 이걸 돌리고 함께 커밋하세요.

## 릴리즈

버전은 두 군데에 있고 **둘 다** 올려야 합니다.

1. `UnrealMCP.uplugin` 의 `Version`(정수)과 `VersionName`(문자열) — **라이브와 미러 양쪽**
2. 주석 태그 `v<버전>-ue<엔진버전>` (예: `v1.4.0-ue5.5.4`)

3. GitHub 릴리즈

```bash
git tag -a v1.4.0-ue5.5.4 -m "v1.4.0"
git push monomable main --follow-tags
gh release create v1.4.0-ue5.5.4 --repo monomable/unreal-mcp \
    --title "v1.4.0" --notes-file <메모파일>
```

⚠️ **태그를 올려도 GitHub 릴리즈는 생기지 않습니다.** 릴리즈 목록에 안 보이면 이 단계를 빠뜨린 것입니다. 본문은 앞 릴리즈처럼 `## Added` / `## Changed` / `## Fixed` 로 쓰고 끝에 올린 플러그인 버전을 적습니다.

⚠️ **미러 동기화가 버전을 되돌린 적이 있습니다.** 라이브 쪽 `.uplugin` 은 올린 적이 없어서, 라이브를 미러로 복사하면 `VersionName` 이 옛 값으로 덮입니다. 실제로 `1.3` 이 `1.0` 으로 돌아갔고 두 릴리즈 동안 모르고 있었습니다. **버전은 양쪽 파일에 같이 적으세요.** 소스뿐 아니라 `.uplugin` 도 `diff` 로 확인하는 편이 좋습니다.

## 푸시

`main`이 **포크 원본(`origin`)을 추적**합니다. 그냥 `git push`를 치면 원본으로 갑니다.

```bash
git push monomable main
```
