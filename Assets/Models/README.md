# 3D 로우폴리 모델 에셋

`Tools/ModelGen/build.py`가 만든다 (`python Tools/ModelGen/build.py`, 미리보기 생략은 `--no-preview`).
모양을 고치려면 `Tools/ModelGen/`의 스크립트를 고치고 다시 돌린다. 이 폴더의 OBJ·JSON은 직접 고치지 않는다.

## 규약
- 오른손 좌표계, **Y 위, 모델 앞쪽 = +Z**, 단위 미터
- 플랫 셰이딩(면마다 법선), 텍스처·UV 없음. 색은 `usemtl` 슬롯 이름 → `Materials.mtl`
- NPC 파츠의 원점은 모두 같다 (두 발 사이 바닥점). 겹쳐 놓기만 하면 조립된다
- 월드 모델의 원점은 바닥 중심, 문이 있는 쪽이 +Z
- 오브젝트(`o`) 이름이 곧 메시 이름. 한 OBJ 파일에 같은 종류가 여러 오브젝트로 들어 있다

## 파일
| 파일 | 내용 |
|---|---|
| `NPC/NPC_Body.obj` | 남/여 몸 (Head, Torso, ArmL, ArmR, LegL, LegR) |
| `NPC/NPC_Hair.obj` | 짧은/긴 머리 × 남/여 |
| `NPC/NPC_Mark.obj` | 소속 표식: 빛(후광) / 어둠(뿔) / 잿빛(깨진 고리·파편) |
| `NPC/NPC_Outfit.obj` | 옷 / 갑옷 / 마법사옷 × 남/여 (Torso, ArmL, ArmR, LegL, LegR) |
| `NPC/NPC_Headgear.obj` | 후드, 투구, 주교관, 왕관, 모자, 머리띠 |
| `NPC/NPC_Beard.obj` | 짧은/긴 수염 |
| `NPC/NPC_Prop.obj` | 지팡이, 단장, 등불, 배낭, 망치 |
| `Hero/Hero_Body.obj` | 주인공 몸: Hood, Torso, Cloak, CloakHemDark(-X), CloakHemLight(+X), ArmL/R, LegL/R |
| `Hero/Hero_Forms.obj` | 폼별 무기(원점 = 손잡이)와 아우라: Light(광탄 파편+구슬) / Dark(그림자 검) / Ash(낫) |
| `HeroParts.json` | 주인공 파츠 목록, 관절, 폼별 무기·아우라 이름, 다시 칠할 재질 |
| `Monster/Monster_<종류>.obj` | 일반 몬스터 4종(LightKnight, DarkKnight, LightMage, DarkMage), 부위별 오브젝트 + 무기(원점 = 손잡이) |
| `MonsterParts.json` | 몬스터별 부위 목록, 관절, 무기·시전 위치, 키·떠 있는 높이 |
| `Boss/Boss_Tainted<말>.obj` | 잠식된 폰·비숍·룩: 받침대·기둥·목 고리·머리, 균열 8개(체력 순서대로), 잿빛 껍질(Ash), 떠 있는 파편(Shards) |
| `Boss/Boss_PawnSoldier.obj`, `Boss_Stones.obj` | 졸병 폰, 룩의 돌기둥·부러진 기둥·성벽 |
| `Boss/Boss_GodRook.obj`, `Boss_GodKnight.obj` | 신의 말: 결계 색 틈(`Seams`)·바닥 고리(`WardRing`, 재질 gp_ward를 바꿔 칠함), 머리 위 흰 표식(`Mark`) |
| `Boss/Boss_<Light/Dark><King/Queen>.obj` | 킹·퀸 말(크기 반영됨): 나라 색 띠·상감(`Band`, `Trim`), 킹은 바닥 고리와 퀸의 방벽(`Guard`) |
| `Boss/Boss_Lucius.obj`, `Boss_Noctis.obj` | 두 왕: 부위별(다리는 허벅지·정강이, 무릎 꿇기용), 창·검(원점 = 손잡이), 후광·왕관·망토, 녹티스의 시전 구슬(`CastOrb`) |
| `Boss/Boss_WitnessLamp.obj`, `Boss_Snare.obj`, `Boss_Shade.obj` | 증인의 등불(공중), 녹티스의 덫, 그림자 분신 |
| `Boss/Boss_Kinis.obj` | 키니스(잿빛·은빛만): 로브·누더기 밑단·두건, 눈·균열(`Cracks`), 검, 깨진 고리, 파편, 웅덩이, 창 구슬 (NPC 프리셋 `kinis`의 임시 외형 대신 이 모델 사용) |
| `Boss/Boss_God.obj` | 신: 얼굴 없는 머리, 근육질 흰 몸(허리 아래는 땅속 1m), 흰 표식, 허리에 손을 얹은 팔(`ArmsRest`), 공격용 팔 조각(`UpperArm`/`Forearm`)과 내리치는 손(`Hand`), 결계 오라 |
| `Boss/Boss_WardCore.obj`, `Boss_GodMark.obj` | 신의 결계의 핵, 흰 표식 단독 |
| `BossParts.json` | 보스별 부위, 균열 순서, 승격 왕관 |
| `Env/*.obj` | 나무·바위·폐허·집·신전·제단·수도·알현실·마을 소품·볼거리·보스 자리 |
| `NpcParts.json` | 슬롯 목록(인덱스 순서), 메시 이름 규칙, 관절 위치, 팔레트·피부·머리색 |
| `NpcPresets.json` / `.md` | **NPC별 파츠 인덱스** (게임이 읽을 정보) |
| `EnvModels.json` | 월드 모델별 파일·크기·삼각형 수 |
| `Preview/*.png` | 소프트웨어 렌더 미리보기 (확인용) |

## NPC 조립
성별(몸) → 머리 → 소속 표식 → 옷, 그리고 선택으로 머리장식·수염·소품.
`NpcPresets.json`의 `parts` 값은 `NpcParts.json`의 `slots` 목록 인덱스이고 `-1`은 없음.
`meshes`에는 그 NPC가 쓰는 메시 이름이 그리는 순서대로 들어 있다.

색은 `npc_*` 슬롯을 NPC마다 바꿔 칠한다: `colors.palette`(빛/어둠/잿빛/경계인/섞임),
`colors.skin`, `colors.hairColor`. `npc_accent`만 발광. `height`는 몸 크기 배율(어린이 0.62, 노인 0.95).
몸·옷은 관절(`joints`)을 중심으로 부위별로 돌릴 수 있다. 소품은 `HandGrip`이 원점(배낭만 몸 원점).
