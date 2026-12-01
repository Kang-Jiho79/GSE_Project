# CLAUDE.md

이 파일은 AI 코딩 도구가 이 프로젝트에서 작업할 때 참고하는 지침입니다. 규칙만 두고, 상세는 `Docs/`에 있습니다.
게임 내용(세계관, 스토리, 몬스터 등)은 `Docs/GDD.md`를 참고하세요.

## 프로젝트 요약
- 장르: 2.5D 액션 RPG, 쿼터뷰, PC
- 그래픽: OpenGL 자체 엔진 (GLFW 3.4 기반 — 정적 링크, `SimpleGame/Dependencies/GLFW/`에 헤더·x86/x64 lib·라이선스, 아이소 64×32 타일, 직교 투영, 1픽셀 = 1픽셀)
- 창 크기: 1600×900 (화면이 작으면 비율을 지켜 화면의 90% 안으로 줄임, `SimpleGame.cpp` main). 지역별 안개·빛 거리는 창 높이 640 기준으로 정해져 있고 창 높이에 비례해 늘어남
- 창 제목(프로토타입): "The Darkest Light - Prototype"
- 이 프로젝트는 **이미 구현된 기존 프로젝트**이며, GDD.md 설계를 이 위에 단계적으로 반영한다
- 기준: 브랜치 `iss01_Actor_SceneGraph_Renderer`, GDD v1.0 + 변경 요청서 v1.1 (`Docs/CHANGES.md`, 단계별 반영 중)

## 문서 안내 (토큰 절약: 필요한 문서만, 필요한 부분만 읽을 것)
- `Docs/CodeMap.md` 파일별 역할 / `Docs/Design.md` 시스템 설계 상세 (고치는 시스템의 절만) / `Docs/Progress.md` 구현 이력
- `Docs/CHANGES.md` 변경 요청서·결정·남은 일 / `Docs/GDD.md` 게임 내용 / `Docs/*Draft.md` 대사 초안
- 큰 액터는 로직 `X.cpp` / 그리기 `XDraw.cpp`로 나뉨 (`PlayerActor`, `LuciusActor`, `NoctisActor`, `GodActor`, `KinisActor`), 이야기 로직은 `DialogueLogic.cpp`, `Scene`은 `Scene*.cpp`. 큰 파일은 **통째로 읽지 말고** `grep -n "함수이름"`으로 줄 번호를 찾아 그 범위만 읽을 것

## 코드 지도
- 전체 파일별 역할: **`Docs/CodeMap.md`** (파일을 찾을 때 `grep`). 아래는 층별 요약
- 진입·입력·화면: `SimpleGame.cpp`(창·`main`) / `GameState`(공유 전역) / `GameFlow`(화면 열고 닫기·저장·새 게임) / `GameInput`(키·마우스) / `GameFrame`(한 프레임), `InputMap.h`, `*Screen`/`Panel`/`DialogueBox`/`Hud`
- 엔진: `Renderer`, `DrawList`(깊이 정렬 큐), `PostProcess`, `Models`(OBJ 로더), `Shader`, `TextRenderer`, `Profiler`, `Monitor`
- 월드: `Scene`(`Scene*.cpp` 8개: 본체·Build·Regions·Interact·Cutscene·Render·Minimap·Monitor — 함수 이름으로 `grep`), `SceneGraph`/`Actor`, `WorldGrid`, `Regions`, `Settlement`, `Props`, `Traces`
- 액터: 플레이어 `PlayerActor`, 몬스터 `MonsterActor`, 보스 `BossActor` 계열(`Bosses` 배치), 마을·건물 `*Actor`, NPC `NpcActor`/`Npcs`
- 전투: `Combat`, `*FormMoves`, `Growth`, `PlayerStatus`
- 이야기: `Dialogue`(모든 대사), `Story.h`, `StoryEvents`, `Quests`, `Cutscene`/`Cutscenes`, `SaveGame`
- 수치: `Tuning.h` / 색: `Palette.h` / 키: `InputMap.h`

## 코딩 규칙
- **기존 코드의 네이밍·구조·스타일을 그대로 따를 것** (새 규칙을 도입하지 말 것)
- 새 기능은 기존 구조(Actor / SceneGraph / DrawList / Renderer)에 맞춰 추가
- 한 파일(클래스)은 한 가지 역할만 담당
- 수치(체력, 공격력, 쿨다운 등)는 각 .cpp에 흩어 두지 말고 **`Tuning.h` 한 헤더에 상수로 모아** 관리 (데이터 파일·파서는 도입하지 않음. 이 문서의 "데이터로 관리"는 `Tuning.h` 상수를 뜻함)
- **이 문서의 `PlayerStatus::light`/`dark`, `m_Alignment`, `Alignment` 등은 기존 코드의 이름을 따른 것**이며 새 이름으로 바꾸지 않는다 (소속 값 추가가 필요하면 `Alignment.h`의 열거형에 추가)
- **빛/어둠 값은 두 종류로 구분한다** (혼동 주의)
  | 이름 | 의미 | 강화 시 | 쓰는 곳 |
  |---|---|---|---|
  | `PlayerStatus::light` / `dark` (기존) | 그릇 게이지. 다음 강화까지의 진행도, `capacity`가 상한 | 0으로 비움 | HUD 다이아몬드 게이지, 강화 판정 |
  | `PlayerStatus::lightTotal` / `darkTotal` (신규 추가) | 평생 누적 흡수량. 상한 없음 | **유지** | 스킬 위력 보정, 균형도, 신전 균형 점검 |
  - 흡수할 때는 두 값을 **함께** 올린다 (`AddLight`/`AddDark`에서 처리). 그릇이 넘쳐 버려지는 양도 누적치에는 포함
  - 균형도 = `lightTotal - darkTotal`. 기존 `tilt`는 균형도로 대체되어 삭제됨 (캐릭터 몸통 색도 균형도 기준)
- 셰이더 컴파일·링크 에러는 반드시 로그로 출력
- 소스는 UTF-8 (컴파일 옵션 `/utf-8`). 한글 문자열은 접두사 없이 그대로 쓴다 (`u8""`은 C++20에서 `char8_t`가 되므로 쓰지 않음)
- 매 프레임 동적 할당 최소화 (Profiler 로그로 드로우콜·쿼드 수 확인)
- **이동 속도는 타일/초 기준**: 플레이어·몬스터·적 투사체는 타일/초. 플레이어의 빛 탄(420px/s)과 흡수 파편만 아직 픽셀/초 (이름에 `Px`를 붙여 구분) → 새 코드는 타일/초로

## 렌더링 / 쿼터뷰 규칙
- 좌표계: 아이소 타일 좌표 (`WorldGrid`로 변환)
- 카메라: 고정 쿼터뷰, 직교 투영, 플레이어 추적. 컷신 중에는 컷신이 위치와 줌(0.5~2.5배)을 정함 (`Scene::SettleCamera`)
- 줌: `Renderer::SetWorldZoom`으로 **월드만** 확대·축소(화면 가운데 기준), HUD·창·글자 전에는 1로 되돌림. 액터가 받는 `ActorContext::windowSizeX/Y`는 "보이는 월드 크기"(창 ÷ 줌)라서 화면 밖 판정과 지형을 그리는 범위가 줌을 따름
- 깊이 버퍼 (G1): `DrawList::Submit`이 바닥(`SetGround`, 깊이 안 씀) → 모델(`AddMesh`, 인스턴싱, 깊이 씀) → 서 있는 도형(깊이 시험·씀) 순으로 그림. 도형과 모델 모두 깊이 = 땅 위 타일 깊이(col+row, 높이 무관) → `0.9 - 깊이/1100`. 그래서 도형끼리는 예전 정렬 그대로, 모델과는 픽셀 단위로 가림. HUD·창은 깊이 끔
- 깊이 처리: 타일 기준 깊이 정렬 (`DrawList`). 기준값: 지형·지형지물 = 타일의 col+row, 캐릭터(플레이어·몬스터·보스·NPC) = 서 있는 타일 + 0.6, 마을 건물 = 건물 **중심**의 col+row (가까운 모서리 기준이면 옆에 선 대상까지 덮음). 평평한 바닥(평지 타일·광장 포장·카펫)은 `DrawList::SetGround`로 표시해 **서 있는 모든 것보다 먼저** 그림(바닥끼리는 넣은 순서대로) — 그래야 건물 중심보다 앞쪽 바닥이 건물 밑동을 덮지 않음. 절벽 가장자리 타일과 벽은 지금처럼 깊이로 정렬
- 모든 이동·애니메이션은 deltaTime 기반으로 처리

## 입력 처리
| 입력 | 행동 |
|---|---|
| W A S D | 이동 (대각선 이동 시 벡터 정규화) |
| Shift | 달리기 (누르는 동안) |
| F | 상호작용 (웨이스톤·신전·결투·대화), 대화 넘기기 |
| L | 대화 기록 |
| J | 의뢰 기록 (메인 목표, 진행 중인 의뢰) |
| Tab | 스테이터스 창 (결투 중에는 열리지 않음) |
| M | 월드맵 (어디서든 보기만, 내 위치 표시. 웨이스톤에서 F로 열면 이동 가능) |
| Space | 폼 전환 (빛폼 ↔ 어둠폼) + 교대 스킬. 잿빛 수락 뒤에는 흘려 베기 |
| 좌클릭 | 기본 공격 (현재 폼 기준) |
| E | 스킬 (현재 폼 기준) |
| Q | 특수 스킬 (현재 폼 기준) |
| R | 필살기 (게이지가 가득 찼을 때, 현재 폼 기준) |
| 우클릭 | 회피 (처음엔 구르기, 강화 1부터 빛폼 섬광 이동 / 어둠폼 그림자 돌진). 잿빛 수락 뒤에는 대시 베기 |

- 입력 키는 폼과 무관하게 동일하고, **현재 폼(`Form::Light` / `Form::Dark`)에 따라 실행되는 행동이 달라짐**
- 키 매핑은 코드에 하드코딩하지 말고 한 곳(입력 매핑 테이블)에서 관리 → 추후 키 변경 기능 대비
- 쿼터뷰이므로 WASD 입력은 화면 기준 방향으로 변환해서 월드 이동 벡터로 사용
- 공격 방향은 **마우스 커서 방향**: 커서의 화면 중심 기준 오프셋을 `WorldGrid::InverseIso`로 타일 방향으로 변환해 사용 (이 엔진은 2D 아이소이므로 3D 광선 계산을 쓰지 않음)

- 디버그 키: C 피해 12, 1 빛 +5, 2 어둠 +5, 3 루멘 성 알현실로 이동, 4 테네브라에 성 알현실로 이동, 5 신의 영향 이탈 켜기/끄기, 6 모든 지역 개방 + 두 왕 인정, 7 빛·어둠 각 +50, 8 잿빛 수락 켜기/끄기(켜면 잿빛폼만), 0 필살기 게이지 가득, 9 신의 영역으로 이동(잿빛 수락 처리), F1 후처리, F2 외곽선, F3 타격 효과, F4 모니터링(브라우저로 http://127.0.0.1:7777), F5 시험 컷신, F6 엔딩 컷신 미리보기(누를 때마다 다음 엔딩, 저장 안 함)

## 용어 (코드 네이밍에 사용)
| 게임 용어 | 코드 표기 예시 |
|---|---|
| 빛의 피조물 | `Alignment`의 빛 값 (기존 코드) |
| 어둠의 피조물 | `Alignment`의 어둠 값 (기존 코드) |
| 경계에서 태어난 자 | `Borderborn` (필요 시 `Alignment.h`에 추가, `AlignmentColor::Core`/`Glow`에도 색 추가) |
| 잿빛의 존재 | `Ashen` (필요 시 `Alignment.h`에 추가, `AlignmentColor::Core`/`Glow`에도 색 추가) |
| 루멘 / 테네브라에 | `Lumen` / `Tenebrae` |
| 빛의 왕 / 어둠의 왕 | 루키우스 `Lucius` / 녹티스 `Noctis` |
| 최초의 잿빛의 존재 | 키니스 `Kinis` |
| 신 | `TheGod` (표시 이름은 「   」) |
| 신의 흰 힘 (빛+어둠) | `Alignment::Divine` |
| 신전 | `Temple` (모든 마을에 필수 배치) |

## 작업 시 지켜 줄 것
- 기존 구조와 네이밍을 따를 것
- 새 파일을 만들기 전에 비슷한 역할의 코드가 있는지 먼저 확인
- 큰 변경은 먼저 계획을 말하고 확인받은 뒤 진행
- **빌드와 실행은 사용자가 직접 한다** (빌드·실행하지 말 것). 코드 수정 후에는 문법·참조 오류가 없는지 코드 검토로 확인
- 파일을 옮기거나 나눌 때는 내용을 다시 쓰지 말고 줄 범위를 스크립트로 옮길 것 (이름·시그니처·동작은 그대로)
- 단계가 끝나면 `Docs/Progress.md`에 한 줄, 결정은 `Docs/CHANGES.md`에 남길 것 (`CLAUDE.md`에는 규칙만 둔다)

## 하지 말 것
- 외부 라이브러리 임의 추가
- 빌드 산출물(`Debug/`, `Release/`, `x64/`, `SimpleGame/x64/`) 수정
- 동작 중인 코드의 대규모 리팩터링 (요청 시에만)
