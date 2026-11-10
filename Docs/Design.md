# 시스템 설계 상세

`CLAUDE.md`에서 옮김. 해당 시스템을 고칠 때만 그 절을 읽는다 (`grep -n "^- \*\*" Docs/Design.md`로 절 목록). 게임 내용은 `GDD.md`.

- **게임 루프**: 입력 → 업데이트 → 렌더 순서 고정
- **몬스터 AI**: 상태 패턴 기반 FSM (Roam / Chase / Windup / Charge / Recover, 사망은 체력 검사 후 `Destroy()`로 처리). 모든 공격은 Windup(준비)을 거침
  - 몬스터 종류: 잿빛에 침식된 기사(근거리), 마법사(원거리) × 원래 소속 빛/어둠 = 4종 기본
  - 기존 몬스터 3종(Brute/Stalker/Crawler)과 무작위 소속 방식은 폐기됨 (4단계). 종류마다 소속 고정
  - 기존 `MonsterActor`의 상태 머신(배회→추격→공격→사망)과 사망 시 흡수 파편 흐름은 **재사용**하고, 종류별 차이(모델, 공격 방식, 모션)만 새로 구현
  - 기사는 근접 공격, 마법사는 원거리 공격. 적 투사체는 별도 클래스 `EnemyProjectileActor`(플레이어의 `ProjectileActor`와 분리), 낙뢰는 `LightningActor`를 대상만 바꿔 공용, 장판은 `CurseFieldActor`
  - 몬스터가 플레이어를 때리는 판정은 `Combat::StrikePlayerArc` / `StrikePlayerRadius`
  - 소속별로 공격 패턴과 애니메이션 세트를 다르게 구성 → 몬스터 데이터에 `m_Alignment`, `m_Kind` 필드 사용 (기존 `MonsterActor::Kind` 열거형을 `Kind::Knight` / `Kind::Mage`로 교체), 패턴은 데이터로 정의
- **전투**: 충돌 판정은 원형 충돌 (빛 탄 적중 반경 20px, 근접·범위 판정은 타일 단위 — 부채꼴/원/직선), 데미지 계산은 `Combat.h/.cpp` 한 곳에서만
- **성장 (레벨업 없음)**: 잿빛의 존재 처치 시 원래 소속(빛/어둠)에 따라 그릇(`light`/`dark`)과 누적치(`lightTotal`/`darkTotal`)가 함께 증가
  - 적 데이터에 원래 소속 필드 필요 (기존 `m_Alignment`가 이미 있으면 그대로 사용)
  - 두 그릇(`light`/`dark`)이 모두 `capacity`에 차면 능력 강화 단계 상승 (그릇만 비우고 누적치는 유지)
  - 누적치의 차이(`lightTotal - darkTotal`, 불균형)가 허용치를 넘으면 잿빛 침식 → 사망 처리
    - 허용치 = 그릇 용량 × 2.5 (`PlayerStatus::BalanceAllowance()`), 허용치의 50%부터 경고 (`WarningLevel()`)
    - 침식: 허용치를 넘는 동안 체력이 계속 깎임 (넘은 정도에 비례, 무적 무시). 허용치 안으로 돌아오면 멈춤
    - 침식이든 아니든, 허용치를 넘은 채 죽으면 부활 시 많은 쪽 누적치를 줄여 차이를 경고 시작점(허용치의 50%)으로 되돌림
    - 신의 영향에서 벗어나면(이명 "판을 벗어난 자") 허용치 제한이 풀림: `Scene`이 매 프레임 `PlayerStatus::balanceUnbound`를 `Titles::IsUnbound`로 맞추고, 그동안 `WarningLevel()`은 0, `IsEroding()`은 false, 부활 시 되돌림 없음
  - 기준치·허용치 등 수치는 `Tuning.h`에서 관리
- **폼 시스템**: 플레이어는 항상 빛폼 또는 어둠폼 상태 (빛 = 원거리, 어둠 = 근거리). 진엔딩에서 잿빛을 받아들이면 **빛폼·어둠폼을 잃고 잿빛폼 하나만 남음** (`Form::Ash`, `Alignment::Ashen`, `PlayerStatus::ashUnlocked` — 켜지면 폼은 잿빛으로 고정, `TrySwitchForm` 거부, `Scene`이 `balanceUnbound`도 켬)
  - 잿빛폼(낫 콤보 액션, 수치는 `Tuning::AshForm`, 위력은 누적치와 무관한 고정값): 좌클릭 = 4단 낫 콤보, 우클릭 = 대시 베기(회피 대신), Space = 흘려 베기(`PlayerStatus::parryTimer` 동안 맞으면 `TryDamage`가 막고 `parried`를 세움 → `AshFormMoves`가 반격), E = 풀어내기(관통, 결계·핵을 깸), Q = 소거(탄 지우기)
  - 신의 흰 힘은 `Alignment::Divine` (신 전용, 잿빛과 다름)
  - 폼별로 기본 공격·스킬·특수 스킬·이동 속도를 다르게 정의 → 폼별 구조로 분리해서 관리 (수치는 `Tuning.h`)
  - 공격 처리는 폼별 클래스/전략 패턴으로 분리 (원거리 = 투사체 생성, 근거리 = 범위 판정)
  - 폼 전환 시 **교대 스킬** 발동: 전환 방향(빛→어둠 / 어둠→빛)별로 다른 스킬 실행
  - **폼 전환 쿨타임 존재**: 쿨타임 중에는 Space 입력 무시, 전환에 성공할 때마다 교대 스킬 발동
  - 쿨타임 수치, 전환 중 무적 여부는 데이터로 조절 가능하게 구현
  - 쿨타임 남은 시간은 HUD에서 읽을 수 있도록 값 노출
  - 교대 스킬 진행 중 입력 처리 방식(취소 가능 여부)은 [확정 필요]
  - **폼별 스킬 구성** (상세는 `GDD.md` 5.3 참고)
    - 빛폼(원거리): 기본 = 광탄 연사, E = 관통 광선, Q = 광역 낙뢰(지정 위치, 느린 발동)
    - 어둠폼(근거리): 기본 = 연속 베기(3타, 강화 7부터 4타 — 타마다 범위·판정·이펙트가 다름), E = 돌진 베기, Q = 칼날 솟음(범위 안 적마다 칼날)
    - **기술 해금**: 강화 단계마다 열림 (`Growth`, `Tuning::Growth`) — 1 폼별 회피, 2 E·Q, 3 기본 공격 I, 4 교대 스킬, 5 E·Q 강화, 6 회피 강화, 7 기본 공격 II, 8 교대 스킬 강화
    - 교대 스킬: 빛→어둠 = 어둠 폭발(끌어당김), 어둠→빛 = 빛 폭발(넉백 + 짧은 무적)
  - **어둠폼 피흡**: 근접 직접 타격 피해에만 적용, 원거리·지속 피해 제외, 비율은 데이터로 관리. 보스 상대 회복 상한은 두지 않고, 대신 보스 **광폭화**(제한 시간 뒤 단계적 강화, `BossActor::FuryLevel`)로 시간 끌기를 막음
  - **스킬 위력 = 기본 위력 × (1 + 해당 힘 누적치 × 1%)** (빛 공격은 `PlayerStatus::lightTotal`, 어둠 공격은 `PlayerStatus::darkTotal` 참조. 그릇 값은 강화 때 비워지므로 쓰지 않음). 계산은 `Combat`의 피해량 함수에서만
  - **필살기(R)**: 별도 게이지가 차면 발동(수치는 `Tuning::Limit`). `Scene::BeginLimit`이 게이지를 쓰고 조준 방향을 저장한 뒤 폼별 컷인 컷신을 틀고, 마지막 신호 `CueLimit`에서 `PlayerStatus::limitRelease` → `PlayerActor`가 `FormMoves::Limit` 호출. 필살기의 모든 타격은 `Combat::BeginLimitBlow(번호)`~`EndLimitBlow` 사이에서 쳐서 게이지를 다시 채우지 않고, 보스(`BossActor::TakeHit`)는 같은 번호로 받은 피해를 최대 체력 20%에서 자름
  - **회피(우클릭)**: 처음엔 구르기(폼 공용), 강화 1부터 빛폼 섬광 이동 / 어둠폼 그림자 돌진. 무적 시간·쿨타임은 데이터로 관리
- **보스 유형**: 모두 `BossActor`를 상속 — 잠식된 신의 말(`TaintedPieceActor` → 폰·비숍·룩) / 신의 말(`GodPieceActor`) / 왕(`KingActor` → `LuciusActor`·`NoctisActor`) / 키니스(`KinisActor`) / 신(`GodActor`)
  - 잠식된 말: 원래 소속(`TaintedPieceActor::Origin` — 흰 말 빛 / 검은 말 어둠 / 섞임)을 가지며 처치 시 해당 힘 대량 흡수(섞임은 반반). 체스 이동 규칙이 패턴의 문법. 수치는 `Tuning::TaintedPiece`/`TaintedPawn`/`TaintedBishop`/`TaintedRook`
  - 보스 자리 바닥: `Bosses::HasBoard` 지역은 `TerrainActor::SetBoard`로 9×9 체스판 무늬(지형색에 섞음). 판 위에서만 움직이는 패턴은 `TaintedPieceActor::ClampToBoard`/`IsOnBoard`
  - 신의 말: 3장에서 빛/어둠 각각 1체. 처치 시 빛과 어둠이 **같은 양** 증가 (그릇과 누적치 모두, 소속 무관). 누적치 차이가 그대로라 균형도에는 영향 없음
- **왕과의 결투**: 결투 중에는 한쪽 폼으로 고정 → 폼 전환 입력(Space) 차단, 빛의 왕전은 빛폼, 어둠의 왕전은 어둠폼
  - 승리 조건: 결투에서 이기면 인정 (GDD 4.4, 힘 수치 비교는 따로 하지 않음)
  - 왕 보스 AI: 빛의 왕은 원거리 패턴 중심, 어둠의 왕은 근접 패턴 중심 + 플레이어 행동에 반응하는 페이즈/패턴 전환 (지략가 성격)
  - 구현: 폼 잠금은 `PlayerStatus::formLocked`, 결투 중에는 `Scene`이 사망 처리를 건너뛰고 `KingActor`가 패배를 처리(체력 30%로 살려 줌, 재도전 가능). 결투 중 침식 적용. 승리 시 축복(`lightBlessing` 빛 공격 +15% / `darkBlessing` 피흡 +3%p)과 `Progress::recognizedByLucius`/`recognizedByNoctis` 기록. 자동 텔레포트는 없음 — 무릎 꿇은 왕에게 바로 말을 걸 수 있음
  - **신의 개입 (첫 번째)**: 인정한 왕에게 "결탁에 대해 묻는다"를 고르면(`AskedLucius`/`AskedNoctis`) 대화가 끝난 직후 `Scene`이 플래그 변화를 보고 컷신 `Cutscenes::Intervention`(왕 기준점) 재생 → 흰 표식(`GodMarkActor`) → 하얗게 번짐 → 신호 `CueIntervene`에서 벨룸 평원을 만들고 `Cutscenes::Intervened` → "……뭐지?"(`Dialogue::Intervened`). 주인공은 누가 막았는지 모름
  - 보스는 일반 몬스터 FSM을 확장해 페이즈 단위 상태로 구현
- **마을 / 신전**: 맵 곳곳에 마을 배치, 각 마을은 여러 건물과 **신전(`Temple`)을 반드시 1개 이상** 포함
  - 마을 생성 시 신전 누락 여부 검증 (누락 시 경고 로그)
  - 신전 기능: 저장·체력 회복·균형 점검(현재 `PlayerStatus::lightTotal`, `PlayerStatus::darkTotal`, 균형도를 표시하는 UI)
  - 신전 사제 NPC 대사는 `escapedGodInfluence` 플래그로 분기: 이후 신 관련 질문에는 오류 반응(같은 대사 반복 + 분노)
  - 마을 건물 구성: 신전(필수), 주거지, 광장·게시판 (**상점 없음**, 재화·구매 시스템 구현하지 않음)
  - **소모품 없음**: 회복은 어둠폼 피흡과 신전 회복뿐
  - 왕과의 결투: **시작 시 체력 전회복** (두 왕 모두). 루키우스는 피흡이 없으므로 패턴 피해량·빈도로 난이도 조절, 녹티스는 피흡이 있되 체력 관리가 어렵도록 반격·함정·큰 피해 패턴을 활용
  - **장비 시스템 없음**: 장비 슬롯, 장비 스탯, 대장간은 구현하지 않음. 성장은 빛/어둠 흡수(그릇 + 누적치)로만 처리
- **지역 동선 / 맵 전환** (GDD 3.2 참고)
  - 리미나 → 크레푸스 → 벨룸 평원(허브). 벨룸 평원에서 솔라 / 녹스 / 잿빛의 중심지 방면으로 갈라짐
  - 솔라·녹스: 각각 마을 2곳 → 신의 말 관문 → 수도. **순서는 플레이어 선택**
  - 수도에서 벨룸 평원으로 보내는 것은 **추궁 시 신의 개입뿐** (결투 승리 후 자동 텔레포트는 B단계에서 삭제)
  - 구현 (D-4): 흔적의 빛·어둠 비율은 지역의 몬스터 비율(`lightShare`)과 같고, 지역 안에서는 금빛·보랏빛 얼룩으로 갈림(`Traces::LightLean`). 몬스터는 처음 시도의 절반 동안 자기 소속 얼룩에 자리를 잡음(`Scene::SpawnMonsters`). 수도·성·신의 영역에는 흔적 없음
  - 구현 (D-3): 메인 목표 한 줄은 미니맵 아래, 목표 지역은 미니맵(범위 밖이면 가장자리)과 월드맵(금빛 테두리)에 표시. 게시판(새 마을 5곳)에서 F → 의뢰 창에서 수락, 끝나면 같은 게시판에서 보고해야 보상. 의뢰 상태는 `Progress::questStage`/`questCount`(저장 키 `quests`), 몬스터가 쓰러질 때 `Quests::NoteKill(지역, 기사인지, 빛인지)`. 수치는 `Tuning::Quest`
  - 구현 (D-2): 수도 = 남쪽 성문 탑 → 거리 → 광장 → 대신전 → 북쪽 성. 성 문에서 F(`Scene::Interaction::Door`, `UseDoor`) → 성 내부(`Regions::IsCastle`, `IsOffMap`에 포함, 월드맵 위치는 `MapRegion` = 수도), 안쪽 문에서 F → 수도 성 문 앞. 왕(`Bosses`)과 왕비(`NpcActor::Kind::Queen`, 대사 없음)는 성 안에만 있음
  - 구현 (D-1): **하나로 이어진 월드** — 모든 지역이 같은 크기(60타일) 판으로 5×7 격자에 맞붙음(`Regions` 격자 위치, `cellCol`/`cellRow`). 잿빛 지대 둘레(잿빛 변경 쪽 제외)와 월드 바깥은 절벽·안개(`WorldGrid::ZoneAt` < 0). 신의 영역만 따로 불러오는 맵(`Scene::BuildIsolated`). 이동은 걸어서, 또는 돌기둥에서 월드맵 빠른 이동(같은 월드 안 순간이동)
  - 지역별 몬스터·보스는 `Scene::Activate`/`Deactivate`가 놓고 치움 — 지역 16타일 안으로 오면 놓고, 경계에서 40타일(`Tuning::Travel::kForgetReach`) 넘게 멀어지면 치움, 신전에서 쉬면 전체(`RefillAll`). 치울 대상은 `Actor::SetZone(지역)`으로 표시(보스가 만든 졸병·돌기둥도 같은 표시). 스토리가 놓은 인물·습격자는 `StoryEvents::kZone`, 프롤로그 습격자는 `Prologue::kRaidZone`
  - 스토리 이벤트는 지역에 들어설 때(`StoryEvents::Enter`)·떠날 때(`Leave` — 놓은 것을 모두 치움). 현재 지역은 플레이어가 선 타일의 지역(`Regions::RegionAt`)
  - 잿빛의 중심지 근처 마을 4곳(각 나라 2곳): 구원·엿듣기·이명 이벤트 장소. **진입 제한 없음** (수도 방문 없이 벨룸 평원에서 바로 이동 가능)
  - 왕의 인정 유도: 솔라·녹스 마을 NPC가 "왕의 인정을 받으면 버프(축복)를 받는다"는 대사를 출력 → 해당 왕의 인정 플래그가 false일 때만 출력 (인정 후에는 대사 분기로 숨김)
  - 왕별 플래그 `recognizedByLucius`, `recognizedByNoctis` (`Progress`에 있음. `hasKingRecognition`은 두 값이 모두 true일 때 = `Progress::HasKingRecognition()`). 버프는 왕별로 개별 적용 (루키우스 = 빛폼 강화, 녹티스 = 어둠폼 강화, 수치는 데이터로 관리)
  - 권유 대사는 엔딩 영향을 암시하지 않을 것
  - 맵(지역) 단위 데이터: 마을 목록, 몬스터 소속 분포(균형 시스템용), 신전 포함 여부를 지역 데이터로 관리
- **세이브**: 직접 구현한 단순 텍스트(`SaveGame`, `SaveData.txt`, 키=값, 스토리 플래그는 이름으로 저장) — 주인공 이름, 상태(그릇·누적치·체력·폼·축복), 진행 기록(가본 곳·부활 지점·보스·왕의 인정·스토리 플래그), 현재 지역. 신전에서 저장 + 지역 이동·진행 기록이 늘 때 자동 저장 (대화·결투 중, 쓰러짐, 최종전 대화 이후에는 안 함). 불러오면 그 지역의 웨이스톤(그곳 신전에서 쉬었다면 제단 앞)에서 시작
- **스토리 플래그 (진실 공개 단계, GDD 4.3 참고)**: 단계별로 각각 플래그 관리
  - `knowsCollusion` (최초의 잿빛의 존재와 첫 대면), `sawKingAnomaly` (왕의 오류 반응), `knowsOneGod` (엿듣기 이벤트), `escapedGodInfluence` (신의 영향 이탈 — 이명이 "판을 벗어난 자"로 바뀜), `knowsWorldTruth` (죽기 직전 대화)
  - 이명은 따로 플래그를 두지 않고 진행 기록에서 계산 (`Titles::Held`): 처음부터 "신에게 선택받은 자", `recognizedByLucius` → "가장 어두운 빛", `recognizedByNoctis` → "가장 밝은 어둠", `EscapedGodInfluence` → 첫 이명이 "판을 벗어난 자"로 바뀜. 옛 `TitleChosenByGod` 플래그는 `EscapedGodInfluence`로 합쳐 삭제됨 (옛 저장 파일의 이름은 불러올 때 무시)
- **신의 영향력**: 영향 아래의 NPC는 신 관련 질문에 오류 반응
  - 구현: NPC마다 상태 값을 두지 않고, `Dialogue::Resolve`가 `EscapedGodInfluence` 플래그를 보고 오류 대사(같은 대사 반복 + 분노)를 고름
  - 주인공이 `escapedGodInfluence` 이후에는 NPC의 오류 반응을 인지하는 연출 추가 가능
  - 최초의 잿빛의 존재는 2회 조우 (1차 = 벨룸 평원 대화 이벤트, 2차 = 키네라 최종전. 진엔딩 조건을 갖췄으면 대화 없이 전투)
  - **끊김 대사 모드** (조건 미충족자의 죽기 직전 대화, 왕의 오류 반응 등): 대사 텍스트에 끊김 구간을 표시하는 기능 필요
    - 끊김 구간에서도 **핵심 단어는 보존** (대사 데이터에 보존 단어 지정 필드)
    - 표시된 대사 조각은 **대사 로그에 저장**해 다시 읽을 수 있게 함
    - 오류 연출용 효과음·화면 효과는 왕의 오류 반응과 **같은 연출 리소스를 공용으로 사용**
- **스토리 진행**: 진행 단계와 선택은 플래그로 관리
  - 분기 플래그: `askedKingAboutCollusion` (왕에게 결탁을 물어봄 — 대화 선택지), `hasKingRecognition` (빛·어둠 두 왕 모두에게 인정받음), `escapedGodInfluence` (신의 영향 이탈)
  - `trueEndCondition = hasKingRecognition && escapedGodInfluence && 두 나라 킹·퀸 격파` (`StoryEvents::TrueEndReached`, 앞의 둘만 = `FreeOfGod`, 격파 = `Progress::HasBrokenBothPairs`)
  - **킹·퀸 (E단계)**: 영향 이탈 뒤 인정한 왕에게 말을 걸면 말이 끊기고(`KingLuciusRise`/`KingNoctisRise` → `LightPairRisen`/`DarkPairRisen`) 컷신 `Cutscenes::Transform`(흰 표식 → 하얗게 번짐 → 신호 `CueTransform`에서 왕·왕비 대신 `KingPieceActor`·`QueenPieceActor`) → 폼 자유 듀오전. 킹이 쓰러지면 `Cutscenes::Checkmate`(느려짐·「체크메이트」 → `CueRestorePair`에서 쓰러진 왕(`KingActor::SetFallen`)과 왕비(`NpcActor::SetFallen`)), 둘 다 오류 대사만. 보상은 빛·어둠 각 40. 쓰러지면 알현실 입구에서 재도전(이미 말인 채로)
  - **체크메이트 엔딩**: `FreeOfGod`인데 한 나라라도 킹·퀸이 남았으면 키니스는 대화 없이 전투 → 선택지 없는 유언(`KinisLastUnchosen`) → `Cutscenes::CheckmateEnd`(신호 `CueCheckmateRise`에서 남은 나라의 킹·퀸 조각상이 둘러쌈 → 「체크.」「체크메이트.」 → `CueCheckmateEnd`) → `Dialogue::Checkmate`
  - 선택 플래그 (선택 지점이 조건에 따라 다름):
    - `acceptAshOffer`: **보스전 전** 대화에서 보스의 제안(함께 잿빛이 되어 빛과 어둠을 없앰) 수락 여부 — `trueEndCondition == false`일 때만 대화 발생
    - `acceptAsh`: **보스 처치 후** 잿빛을 받아들일지 — `trueEndCondition == true`일 때만 선택지 발생
  - 엔딩 결정:

    | trueEndCondition | 선택 | 엔딩 |
    |---|---|---|
    | false | `acceptAshOffer == false` → 보스전 | 구원자 엔딩 (전쟁 재개) |
    | false | `acceptAshOffer == true` (보스전 없음) | 잿빛 엔딩 (주인공이 빛과 어둠을 버리고 잿빛의 존재가 됨) |
    | true | `acceptAsh == false` | 버려진 말 엔딩 (신에게 제거됨, 옛 이름 신의 계략 엔딩) |
    | true | `acceptAsh == true` | 진엔딩 (신과의 최종 전투) |
    | (인정·이탈만, 킹·퀸 남음) | 선택 없음 | 체크메이트 엔딩 |

  - 잿빛 엔딩의 변이는 게임 중 균형 붕괴로 인한 잿빛 침식(사망)과 **별개 처리** (스토리 이벤트로 연출)
  - `escapedGodInfluence`는 두 왕 추궁(`sawKingAnomaly`) + 구원 두 번 + 엿듣기(`knowsOneGod`) + 빛·어둠 누적치 합 400(`Tuning::Story::kChosenPower`)으로 얻음 → 추궁은 대화 선택지라 플레이어가 안 할 수 있음
  - 진엔딩 최종 보스: 신 (빛과 어둠을 버리고 잿빛 하나로 싸움 — 신의 힘을 버려야 신을 이긴다)
  - 잿빛 힘은 별도 게이지 없이 해금 여부(`PlayerStatus::ashUnlocked`)로 관리, `acceptAsh == true`일 때 획득 (키니스 처치 후 선택). 사용 방식은 수락 뒤 유일한 폼, 균형 규칙과는 **별개**(균형 게이지·침식 해제). 위력은 고정값

## 시각 개선 (완료)
- 색 팔레트(`Palette.h`), 블룸·외곽선·림라이트·색보정(`PostProcess`), 파티클·타격감, HUD 균형 표시, 지역별 안개·색보정까지 끝남 (5·7·11단계). 후처리·외곽선·타격 효과는 F1~F3으로 켜고 끔
- 모델은 코드로 생성되므로, 부위 구성·비율·실루엣을 고칠 때는 **기존 모델 생성 코드를 먼저 확인한 뒤** 진행
