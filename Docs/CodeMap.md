# 코드 지도 (파일별 역할)

> **나뉜 파일**: `PlayerActor`·`LuciusActor`·`NoctisActor`·`GodActor`·`KinisActor`는 로직 `X.cpp`와 그리기 `XDraw.cpp`(`OnDraw`/`Draw*`)로 나뉘어 있고, 둘 이상이 쓰는 상수는 `XInternal.h`에 있다. 대사 표는 `Dialogue.cpp`, 이야기 로직(`Resolve`/`Finish`)은 `DialogueLogic.cpp`. `Scene`은 `Scene*.cpp` 8개.

`CLAUDE.md`에서 옮김. 파일을 찾을 때만 읽는다 (`grep -n "이름" Docs/CodeMap.md`). 새 파일을 만들거나 역할이 바뀌면 여기를 고친다.

```
SimpleGame/
├─ SimpleGame.cpp          GLFW 진입점: 창·컨텍스트·vsync, 화면 크기 맞춤, 콜백 등록, 메인 루프(PollEvents → Idle → SwapBuffers)
├─ GameState.h/.cpp        파일들이 함께 쓰는 전역(창 크기, 렌더러, `g_Scene`, 화면들, 키 눌림 상태)을 한 곳에서 정의하고 `extern`으로 공유, 여러 파일이 부르는 함수의 프로토타입
├─ GameFlow.cpp            화면 열고 닫기(`IsOverlayOpen`/`CloseOverlays`/월드맵·게시판), 저장·자동 저장, 새 게임·이어하기, 타이틀·엔딩 진행
├─ GameInput.cpp           키·마우스 처리: 화면이 열렸을 때(`OverlayKey`)와 아닐 때, GLFW 키 코드를 글자/특수 키로 바꿔 기존 핸들러에 전달(`TypedKey`/`OnKey`)
├─ GameFrame.cpp           한 프레임: 월드·화면 그리기(`RenderScene`), 입력 모아 업데이트(`Idle`)
├─ 엔진/렌더링
│  ├─ Renderer             인스턴싱 배치 렌더러 (프레임당 드로우콜 4~6회), 쿼드마다 빛남·캐릭터 표시
│  ├─ PostProcess          화면 밖 버퍼 → 블룸(빛 표시된 픽셀만) → 캐릭터 외곽선·림라이트 → 색보정
│  ├─ Shader, MeshCache    셰이더 로드, VBO 캐시
│  ├─ Models               3D 로우폴리 모델(`Assets/Models`, `Tools/ModelGen`이 만듦): 시작할 때 OBJ·MTL을 읽어 메시 하나의 GPU 버퍼에, 오브젝트 이름으로 찾기(`Find`). 못 찾으면 아무것도 안 올리고 액터는 예전 코드 그림으로. 1타일 = 1.25m, 위로 1m = 31.35px(`Tuning::Model`)
│  ├─ Shaders/Mesh         모델: 아이소 투영(모델 X→열, Z→행, Y→위), 면 법선 조명(윗면 1 / 오른쪽 0.70 / 왼쪽 0.44), 안개·번쩍임·빛남·외곽선 표시, 땅 밑은 버림
│  ├─ Shaders/             SolidRect(색 + 보조 버퍼), Fullscreen, BloomExtract, Blur, Composite, Text
│  ├─ Font, TextRenderer   GDI로 그린 글자 아틀라스(쓰는 글자만 그때그때) + 인스턴싱 텍스트. UTF-8, 한글, 정렬·그림자·줄바꿈
│  ├─ Profiler             단계별 ms, 드로우콜·쿼드 수 1초마다 로그
│  └─ Monitor, JsonWriter, MonitorPage  모니터링(F4, 기본 꺼짐): 127.0.0.1:7777의 작은 웹 서버(Winsock `ws2_32`, 스레드 없이 매 프레임 비차단), "/" = 모니터 페이지(exe 안의 HTML), "/events" = SSE로 0.5초마다 JSON 스냅숏(`Scene::WriteSnapshot` — 지금 지역, 종류·소속별 몬스터 수, NPC별 종류·양식·위치·지금 대사·대화 중·신의 영향·오류 반응, 마을별 신전·NPC·몬스터·가 봄·의뢰 수). 수치는 `Tuning::Monitor`
├─ 월드/씬
│  ├─ Actor, SceneGraph    부모-자식 트리, 지연 생성/삭제, ForEach<T>
│  ├─ Scene*.cpp           `Scene` 클래스 하나의 구현을 8개 파일로 나눔 (공유 상수·include는 `SceneInternal.h`)
│  │   ├─ Scene.cpp          생성자, 접근자, `CurrentAtmosphere`(경계 분위기 섞기), `MakeContext`, `Update`, `RecordPopulation`
│  │   ├─ SceneBuild.cpp     `NewGame`/`Continue`, 도착·부활 자리, 월드 만들기(`BuildWorld`/`BuildIsolated`/`BuildSettlement`), `EnterRegion`/`SetCurrent`
│  │   ├─ SceneRegions.cpp   가까워지면 몬스터·보스를 놓고 멀어지면 치움(`UpdatePlaces`/`Activate`/`Deactivate`/`RefillAll`), 봉쇄(`UpdateSeals`), `SpawnMonsters`
│  │   ├─ SceneInteract.cpp  `AvailableInteraction`, 문·신전·대화·결투·이동 시작, 암전(`UpdateFade`/`FadeTimes`)
│  │   ├─ SceneCutscene.cpp  컷신 재생, 필살기 시작(`BeginLimit`), 카메라(`SettleCamera`), 컷신 신호(`PlayCue`)
│  │   ├─ SceneEnding.cpp    엔딩을 인게임으로 들려줌(`StartEnding`/`StageSegment`/`UpdateReel`)
│  │   ├─ SceneRender.cpp    `Render`, `RenderText`(이름 배너·목표·왕의 말), `DrawFade`, `DrawErosionTint`
│  │   ├─ SceneMinimap.cpp   미니맵(`RenderMinimap`), 보스 막대(`RenderBossBar`)
│  │   └─ SceneMonitor.cpp   모니터 스냅숏(`WriteSnapshot`)
│  ├─ DrawList             깊이 정렬 큐 + 박스·테이퍼 박스·바닥 고리/띠·그림자·발광 도형, 안개, 재질 상태(SetGlow/SetFigure/SetFlash)
│  ├─ Impact               히트 스톱, 화면 흔들림
│  ├─ Cutscene, Cutscenes  컷신 재생기(컷마다 카메라 위치·줌, 레터박스, 검게/하얗게 번짐, 자막, 세계 시간 그대로/느리게/멈춤, 신호(cue)·대화 대기, F·Space·Enter 1초 눌러 넘기기)와 컷신 데이터 표(시험, 신의 개입, 필살기 컷인 3종). 컷마다 얼굴 띠(`portrait`)·흑백(`gray`)도 지정. 기준점은 웨이스톤 또는 지정한 지점(`Scene::PlayCutscene(id, x, y)`)
│  ├─ EndingReel, ReelActor  엔딩 5종의 장면 순서 표(지역·컷신·세울 것·주인공 걷기/앉기)와 배치(`Set`/`Arrive`). `ReelActor`는 장면 전용 배우(소품·킹/퀸 말·무릎 꿇은 왕·흰 표식·졸병·신의 손, `Step`에 맞춰 움직임). 끝나면 `EndingScreen` 결말 카드
│  ├─ Restoration          엔딩에서 잿빛이 걷힌 땅: 퍼진 범위와 타일의 빛/어둠 판정. `TerrainActor`·`PropsActor`·`CurrentAtmosphere`가 읽음
│  ├─ WorldGrid            아이소 좌표 변환, 노이즈 지형, 높이. 지금 맵의 크기·시드, 지역 격자(SetZones/ZoneAt — 지역 밖은 걸을 수도 쏠 수도 없음, 지형 단계는 지역별), 건물 충돌(AddBlocker / RemoveBlocker / Move — 이미 무언가에 끼어 있으면 자유롭게 빠져나옴)
│  ├─ Regions              지역 35곳(이름 있는 21곳 + 새 마을 5곳 + 이름 없는 판 9곳) + 신의 영역(지도에 없음, IsOffMap)의 표(크기·지형·몬스터·격자 위치·신전·볼거리 Feature), 지역별 분위기(AtmosphereOf). 월드 배치(5×7 격자, 60타일 판을 맞붙임, 잿빛 지대 둘레만 막힘): Center/Bounds/DistanceOutside, 타일 → 지역(RegionAt), 이어짐(AreLinked = 맞닿고 막히지 않음), 월드맵 위치(MapPosition)
│  ├─ Settlement           마을·수도 배치 생성 (광장, 신전·제단, 게시판, 집, 수도의 성문 탑·거리·대신전·성·카펫·성 문)
│  └─ Progress.h           지역을 넘어 남는 진행 기록 (가본 곳, 부활 지점, 쓰러뜨린 보스, 왕의 인정)
├─ 액터
│  ├─ PlayerActor          이동, 달리기, 회피(구르기·섬광 이동·그림자 돌진), 돌진(Lunge), 커서 쪽 회전, 공격 동작(Act), 후드 방랑자 모델·폼 아우라, 폼 객체에 입력 전달
│  ├─ MonsterActor         기사·마법사 × 빛·어둠 4종의 행동: 상태 머신, 공격 준비·범위 표시, 밀림(Shove), 사망 시 파편
│  ├─ MonsterModels        4종의 모델 (자세: 걷기, 준비, 타격, 돌진)
│  ├─ EnemyProjectileActor 적 투사체 (직선 / 유도)
│  ├─ CurseFieldActor      어둠의 마법사 저주 장판
│  ├─ ProjectileActor      빛 탄
│  ├─ ParticleActor        흡수 파편(끌려와서 흡수됨)
│  ├─ BurstActor           교대 스킬 폭발 고리
│  ├─ BeamActor            관통 광선 / 돌진 베기 궤적
│  ├─ LightningActor       낙뢰 (범위 표시 후 피해, 대상: 몬스터 또는 플레이어)
│  ├─ SparkActor           타격 불꽃, 폼 전환 불꽃, 구르기 먼지
│  ├─ TerrainActor         보이는 범위의 지형만 그림 (체스판 무늬 AddBoard — 보스 자리·진입로, 신의 영역은 판 전체). 지역 밖은 그리지 않음(안개)
│  ├─ LandmarkActor        이름 없는 판의 볼거리: 야영지·쓰러진 킹 조각상·전쟁터 잔해·잿빛 웅덩이·무너진 신전 기둥·은신처·순례자 쉼터
│  ├─ LandmarkModels       위 볼거리를 모델로 그림 (`DrawModels`, `PlaceMesh`), 모델이 없으면 false → 예전 그림
│  ├─ ArenaActor           벽으로 둘러싼 보스 자리: 벽(블로커), 문턱 기둥, 진입로 조각상, 멀리서 보이는 킹 조각상, 전투 중 입구 봉쇄
│  ├─ TracesActor, Traces  빛·어둠의 흔적(금빛/보랏빛 균열, 등불, 후광 석상, 깃발 조각, 빛 입자 / 덩굴·가시, 잔불, 결정, 그림자 입자 / 두 색 잔해, 번갈아 깜빡이는 균열). 타일 해시로 계산(저장 없음), 지역별 농도(`Regions::Info::traceDensity`)와 기울기(`lightShare`), 지역 안 얼룩(`LightLean`). 가운데부터 그리고 화면당 상한(`Tuning::Trace`)
│  ├─ PropsActor, Props    나무, 바위, 기둥, 벽, 탑, 집 (지역별 밀도 SetDensity, 빈터 AddClearing — 웨이스톤·마을·보스 자리·진입로). Props가 타일마다 무엇이 있는지 계산 — 그리기와 충돌(큰 것만)이 같은 계산을 씀
│  ├─ AfterimageActor      돌진·섬광 이동의 잔상
│  ├─ BladeFieldActor, BladeActor  어둠폼 Q 칼날 솟음 범위와 솟는 칼날
│  ├─ SettlementActor      마을 건물 4양식 (빛·어둠·경계인·잿빛 폐허), 광장, 제단(수도는 큰 제단), 성·성문 탑·카펫
│  ├─ SettlementModels.cpp SettlementActor의 모델 그리기: 집·신전·게시판·제단을 `Models`로(충돌 크기 `footprint`에 `FitScale`로 맞춤, 모델 없으면 false → 예전 코드 그림)
│  ├─ ThroneRoomActor      성 내부 알현실(따로 불러오는 맵 `LumenCastle`/`TenebraeCastle`): 체스판 바닥, 벽·문, 기둥, 카펫, 단과 왕좌, 깃발·창(빛)/화로(어둠). 왕 자리(Layout)·들어오는 곳·나가는 문
│  ├─ GodMarkActor         신의 흰 표식(제단의 마름모와 같은 모양, 회전) — 신의 개입 때 왕 위에, `DrawMark`는 신의 얼굴에도 씀
│  └─ WaystoneActor        이동 지점 돌기둥
├─ 보스
│  ├─ EnemyActor           공격이 닿는 모든 적의 공통 틀 (TakeHit, Shove, Pierce, BodyRadius) — 몬스터와 보스
│  ├─ BossActor            보스 공통: 잠듦/깨어남, 원위치 복귀, 광폭화, 막힘 먼지, 처치 처리(Defeated), 길이 막히면 옆으로 돌아감(StepAlong)
│  ├─ BossModel, BossModelDraw  신의 말 모델: `BossModel`이 말별 메시 묶음과 자세(`Pose`)를, `BossModelDraw.cpp`가 잠식된 말(균열·파편·쓰러짐)·킹의 결계/방벽·신의 말(결계 색·표식)·졸병 폰·룩의 돌기둥과 성벽을 그림(모델 없으면 손그림)
│  ├─ BossRig, BossRigDraw  인물 보스(루키우스·녹티스·키니스) 관절 모델과 증인의 등불·올가미·그림자: 보스는 `BossRig::Pose`(걷기·준비·타격·무릎·`Move`)만 채우고 자세는 `BossRigDraw.cpp`가 각도로 만듦(모델 없으면 각 액터의 `DrawBody`). 키니스 NPC도 같은 모델
│  ├─ GodModel             신의 모델(몸·머리·표식, 어깨→팔꿈치→손목을 매 프레임 조준·늘리는 팔, 손, 결계 오라), 결계핵과 흰 표식 모델. 결계 색은 금색 모델에 틴트
│  ├─ Bosses               지역별 보스 배치 표, 보스 자리(Arena — 잠식된 말·신의 말·키니스 공용), 체스판이 새겨진 보스 자리(HasBoard/BoardCenter, 9×9칸)
│  ├─ TaintedPieceActor    잠식된 신의 말 공통: 흑백 돌·균열 모델 문법(받침대+기둥+머리), 판 칸 판정·범위 표시, 넘어져 구르는 최후, 소속별 보상
│  ├─ TaintedPawnActor     잠식된 폰 (전진·앞 대각선 공격·막아서기·승격) + PawnSoldierActor (졸병 폰)
│  ├─ TaintedBishopActor   잠식된 비숍 (대각선 순간이동, 칸 색별 빛 광선/어둠 구체, 직선 한 칸으로 색 바꾸기, 대각선 격자 공격)
│  ├─ TaintedRookActor     잠식된 룩 (가로·세로 돌진, 성벽 세우기, 기둥에 부딪히면 기절) + ArenaStoneActor (돌기둥·성벽)
│  ├─ GodPieceActor        신의 말 (룩/나이트, 결계)
│  ├─ KingPieceActor, QueenPieceActor  킹·퀸 듀오전(영향 이탈 뒤 알현실): `TaintedPieceActor`의 온전한 말(whole — 균열 없음, 판 = 알현실 바닥). 퀸 = 8방향 연속 돌진·별 모양 탄, 살아 있는 동안 킹 무적 / 킹 = 한 칸 걸음·3×3 내려찍기·체크(가로·세로 칸줄 불)·나라 속성 보호막(빛의 킹은 어둠폼으로만). 킹이 쓰러지면 `LightPairBroken`/`DarkPairBroken`. `still`이면 체크메이트 엔딩용 조각상
│  ├─ WitnessLampActor     루키우스의 증인 등불(결투 기믹, 광탄으로 끔)
│  ├─ NoctisLikenessActor  녹티스의 분신(결투 기믹 그림자 셈, 그림자 없음, 치면 묶임)
│  ├─ KingActor            왕 공통: 결투 신청·폼 고정·패배 시 살려 줌·도망·항복·축복·대사 (자동 벨룸 송환은 없음 — 추궁 시 신의 개입은 `Scene`)
│  ├─ LuciusActor          빛의 왕 (창 연사, 심판, 빛의 고리, 성역 방벽, 증인의 등불 — 체력 60% 아래, 10초 안에 세 등불을 끄지 못하면 판결, 기둥 뒤는 안전)
│  ├─ NoctisActor          어둠의 왕 (반격 자세, 베기, 돌진, 덫, 분신, 구체, 그림자 셈 — 체력 60% 아래, 그림자 있는 진짜를 쳐야 함)
│  ├─ SnareActor           녹티스의 숨겨진 덫
│  └─ ShadeActor           녹티스의 그림자 분신
├─ 전투
│  ├─ FormMoves.h          폼 공격 인터페이스 (Attack / Skill(E) / Special(Q) / Enter(교대 스킬) / Limit(필살기 R))
│  ├─ LightFormMoves       빛폼: 광탄, 관통 광선, 광역 낙뢰, 빛 폭발
│  ├─ DarkFormMoves        어둠폼: 연속 베기(횡베기·휘두르기·(추가 베기)·내려찍기), 돌진 베기, 칼날 솟음, 어둠 폭발, 피흡
│  ├─ Growth               강화 단계별 기술 해금 판정과 알림 문구 (단계는 Tuning::Growth)
│  ├─ AshFormMoves         잿빛폼(진엔딩에서 수락 뒤 유일한 폼): 4단 낫 콤보(마지막 궤적이 다시 터짐), 대시 베기(우클릭), 흘려 베기(Space), 풀어내기(E), 소거(Q, 탄 지우기)
│  └─ Combat               피해량 계산(위력 비례·왕의 축복 포함), 범위 판정(부채꼴/원/직선, 적→플레이어 포함), 가장 가까운 적 찾기, 피흡, 필살기 게이지용 준 피해 집계(`NoteLanded`/`TakeLanded`)와 필살기 번호(`BeginLimitBlow` — 보스는 필살기 한 번에 최대 체력 20%까지만)
├─ 상태/UI
│  ├─ PlayerStatus         그릇, 누적치, 균형도·침식, 체력, 폼(결투 중 잠금), 쿨타임, 왕의 축복
│  ├─ Cooldown.h           남은 시간 + 전체 시간 (HUD 진행도 표시용)
│  ├─ Hud                  다이아몬드 게이지 + 균형 바늘, 체력바, 강화 표시, 폼·E·Q 쿨타임, 필살기 R 게이지
│  └─ Titles               이명 목록 계산(처음부터 "신에게 선택받은 자", 왕마다 하나씩, 영향 이탈 시 "판을 벗어난 자"로 교체)과 판을 벗어난 자의 효과 판정
├─ UI 화면               WorldMapScreen(월드맵 — 5×7 판 격자·소속 색·잿빛 지대 둘레·내 위치, M으로 보기, 웨이스톤에서 빠른 이동), TemplePanel(신전 균형 점검), StatusScreen(스테이터스 창, Tab), QuestBoard(게시판 의뢰 창 — 수락·보고), QuestLog(의뢰 기록, J), TitleScreen, NameEntryScreen, EndingScreen
├─ 이야기
│  ├─ Story.h              스토리 플래그 열거형 (`Progress::story[]`에 저장)
│  ├─ Dialogue             모든 대사의 표(한 파일), 상황별 대사 선택(Resolve), 대사가 끝날 때의 플래그 변화(Finish), 엔딩 표
│  ├─ DialogueBox          대화창 (한 글자씩, 선택지, 끊김·오류 연출), DialogueLog (대화 기록, L)
│  ├─ NpcActor, Npcs       마을 사람·사제·키니스·행상의 모습과 읽을 것(이정표·쪽지·등불, `IsReadable` → "F 읽기"), 지역별 배치 표(이름 없는 판 포함), 의뢰가 내놓는 것(`SpawnErrands` — 지역이 놓일 때 등불·행상과 둘러싼 잿빛 무리)
│  ├─ NpcActorDraw, NpcLooks  사람·이정표·쪽지·등불을 모델로 그림(`NpcActor::DrawModel`, 플레이어 쪽으로 돌고 숨 쉼). `NpcLooks`는 사람별 모습(파츠·색)을 시작 때 메시 하나로 합침 — 표 `NpcLooks.Table.inc`는 `Tools/ModelGen/npc_looks.py`가 `NpcPresets.json`에서 생성(직접 고치지 말 것). `Models::Compose`/`Commit`이 재칠한 합성 메시를 만듦
│  ├─ HeroModel, PlayerModelDraw  주인공 모델: `HeroModel`이 부위를 관절 원점으로 만들고(`Models::Rebase`), `PlayerActor::DrawModel`이 걷기·기울임·팔 뻗기·망토·폼별 무기를 각도로 그림(손그림 몸은 모델이 없을 때만)
│  ├─ MonsterRig, MonsterRigDraw  일반 몬스터 4종 모델: 부위를 관절 원점으로 만들고(`MonsterRig::Build`) 손그림과 같은 `MonsterModels::Pose`로 걷기·준비 동작·타격·돌진을 각도로 그림(모델 없으면 `MonsterModels` 손그림)
│  ├─ Quests               메인 목표(진행 기록·스토리 플래그로 계산, 저장 안 함, 엔딩 조건·결탁 추궁·킹퀸전은 안내 안 함)와 게시판 의뢰 10개의 표(소탕·탐험·구출·전달, 보상 공개). 처치 집계(`NoteKill` → `Tally`), 달성(`Fulfil` — 대사 끝에서), 보고·보상(`Claim`)
│  ├─ Prologue             리미나 습격 진행
│  ├─ StoryEvents          키니스 첫 대면, 구원·엿듣기, 재충돌, 키니스 최종전과 엔딩 진행
│  ├─ KinisActor           최종 보스 키니스 (대화 전엔 무적, 쓰러져도 유언을 위해 남음)
│  ├─ GodActor             신 「   」(진엔딩): 판 모서리 너머의 흰 거인과 두 손, 빛→어둠→흰 세 결계(핵을 E로 깨면 틈), 내리찍기·쓸기·탄 부채꼴·놀이판·저주 장판·탄 고리
│  ├─ WardCoreActor        신의 결계의 핵 (잿빛 풀어내기로만 깨짐)
│  ├─ HangulInput, Utf8.h  두벌식 한글 조합, UTF-8 변환
│  └─ SaveGame             저장 파일(SaveData.txt, 키=값 텍스트) 읽기/쓰기, 진행 정도(Milestones)
├─ Tuning.h                게임 수치 전부
├─ Palette.h               공용 색 (빛·어둠·잿빛, 경고색, HUD, 외곽선)
├─ InputMap.h              키 배치
├─ Form.h                  Form::Light / Form::Dark
└─ Alignment.h, Random.h   소속 색상, 난수 유틸
```
