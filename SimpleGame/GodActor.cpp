#include "stdafx.h"
#include "GodActor.h"
#include "GodMarkActor.h"
#include "WardCoreActor.h"
#include "EnemyProjectileActor.h"
#include "CurseFieldActor.h"
#include "SparkActor.h"
#include "SceneGraph.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Combat.h"
#include "Impact.h"
#include "Palette.h"
#include "Random.h"
#include "Tuning.h"
#include <cmath>
#include <cstdlib>
#include "GodActorInternal.h"

namespace
{
	const int kShiftSparks = 24;
	const float kShiftSparkSpeed = 240.f;
	const float kSparkLift = 60.f;

	// What it throws at him, ward by ward - growing with each.
	const int kWardBlows0[] = { 0, 1, 2 };          // Place, Sweep, Volley
	const int kWardBlows1[] = { 0, 3, 1, 4, 2 };    // Place, Board, Sweep, Mire, Volley
	const int kWardBlows2[] = { 5, 0, 3, 1, 2, 4 }; // Ring, Place, Board, Sweep, Volley, Mire

	SparkActor::Style SparkStyleFor(Alignment alignment)
	{
		return (alignment == Alignment::Dark) ? SparkActor::Style::Dark : SparkActor::Style::Light;
	}
}

GodActor::GodActor(int region)
	: BossActor("「   」", Tuning::God::kMaxHealth, region, Tuning::God::kWakeRange, Tuning::God::kLeashRange,
		Tuning::God::kFuryTime)
{
}

float GodActor::BodyRadius() const
{
	return Tuning::God::kBodyRadius;
}

float GodActor::TakeHit(float damage)
{
	if (!m_Provoked)
	{
		return 0.f;
	}
	return BossActor::TakeHit(damage);
}

const char* GodActor::Hint() const
{
	if (m_State == State::Shift)
	{
		return "결계가 바뀐다";
	}
	if (IsGapOpen())
	{
		return "틈이 열렸다 · 숙인 얼굴을 베어라";
	}
	switch (m_Phase)
	{
	case 0:
	{
		return "빛의 결계 · 핵을 풀어내라 (E)";
	}
	case 1:
	{
		return "어둠의 결계 · 핵을 풀어내라 (E)";
	}
	default:
	{
		return "흰 결계 · 핵을 풀어내라 (E)";
	}
	}
}

void GodActor::Provoke()
{
	m_Provoked = true;
	RequestWake();
}

bool GodActor::HasFallen() const
{
	return m_Fallen;
}

int GodActor::PhaseFor(float healthFraction) const
{
	if (healthFraction > 2.f / 3.f)
	{
		return 0;
	}
	if (healthFraction > 1.f / 3.f)
	{
		return 1;
	}
	return 2;
}

Alignment GodActor::WardAlignment() const
{
	return (m_Phase == 0) ? Alignment::Light : ((m_Phase == 1) ? Alignment::Dark : Alignment::Divine);
}

bool GodActor::IsGapOpen() const
{
	return m_GapTimer > 0.f;
}

void GodActor::CenterTile(float& col, float& row) const
{
	WorldGrid::InverseIso(WorldX(), WorldY(), col, row);
	col -= Tuning::God::kStandOffset;
	row -= Tuning::God::kStandOffset;
}

void GodActor::FacePoint(float& x, float& y) const
{
	float col, row;
	CenterTile(col, row);
	WorldGrid::IsoPosition(col + Tuning::God::kFaceOffset, row + Tuning::God::kFaceOffset, x, y);
}

float GodActor::Resist(float damage)
{
	// Nothing reaches it while its ward stands, nor while it turns over.
	if (!IsGapOpen() || m_State == State::Shift)
	{
		return 0.f;
	}

	// And no blow carries it past the next ward.
	if (m_Phase < 2)
	{
		float health = HealthFraction() * Tuning::God::kMaxHealth;
		float wardEdge = Tuning::God::kMaxHealth * (2 - m_Phase) / 3.f;
		if (damage > health - wardEdge)
		{
			damage = health - wardEdge;
		}
	}
	return damage;
}

void GodActor::RaiseWard(const ActorContext& ctx)
{
	ClearCores();
	float centerCol, centerRow;
	CenterTile(centerCol, centerRow);

	int first = 0;
	for (int i = 0; i < m_Phase; i++)
	{
		first += Tuning::God::kCoresPerWard[i];
	}
	m_CoreCount = Tuning::God::kCoresPerWard[m_Phase];
	for (int i = 0; i < m_CoreCount && i < kMaxCores; i++)
	{
		const float* spot = Tuning::God::kCoreSpots[first + i];
		float x, y;
		WorldGrid::IsoPosition(centerCol + spot[0], centerRow + spot[1], x, y);
		std::unique_ptr<WardCoreActor> core(new WardCoreActor(WardAlignment()));
		core->SetLocalPosition(x, y);
		m_Cores[i] = core.get();
		ctx.graph->Spawn(std::move(core));
	}
	m_WardUp = true;
}

void GodActor::ClearCores()
{
	for (int i = 0; i < kMaxCores; i++)
	{
		if (m_Cores[i] != nullptr)
		{
			m_Cores[i]->Destroy();
			m_Cores[i] = nullptr;
		}
	}
	m_CoreCount = 0;
	m_WardUp = false;
}

int GodActor::CoresLeft() const
{
	int left = 0;
	for (int i = 0; i < m_CoreCount; i++)
	{
		if (m_Cores[i] != nullptr && !m_Cores[i]->IsBroken())
		{
			left++;
		}
	}
	return left;
}

void GodActor::OpenGap(const ActorContext& ctx)
{
	ClearCores();
	m_GapTimer = Tuning::God::kGapTime;
	m_State = State::Hover;
	m_StateTime = 0.f;
	ctx.impact->Shake(Tuning::God::kGapShake);
	float x, y;
	FacePoint(x, y);
	SparkActor::Burst(*ctx.graph, x, y, SparkStyleFor(WardAlignment()), kShiftSparks, kShiftSparkSpeed, kSparkLift);
}

void GodActor::OnUpdate(const ActorContext& ctx)
{
	m_Clock += ctx.deltaTime;
	UpdateHands(ctx.deltaTime);

	// Bowed while its ward is broken, and slumped over the board once beaten.
	float bowGoal = (IsGapOpen() || m_Fallen) ? 1.f : 0.f;
	float step = Tuning::God::kBowRate * ctx.deltaTime;
	m_Bow = (m_Bow < bowGoal) ? ((m_Bow + step > bowGoal) ? bowGoal : m_Bow + step)
		: ((m_Bow - step < bowGoal) ? bowGoal : m_Bow - step);

	if (m_Fallen)
	{
		m_FallenTime += ctx.deltaTime;
		return;
	}
	if (!m_Provoked)
	{
		return;
	}
	BossActor::OnUpdate(ctx);
}

void GodActor::Defeated(const ActorContext& ctx)
{
	ClearCores();
	m_GapTimer = 0.f;
	m_Fallen = true;
	m_FallenTime = 0.f;
	ctx.impact->HitStop(Tuning::Boss::kDefeatStop);
	ctx.impact->Shake(Tuning::Boss::kDefeatShake);
}

void GodActor::Reward(const ActorContext& ctx)
{
}

void GodActor::OnReset(const ActorContext& ctx)
{
	ClearCores();
	m_GapTimer = 0.f;
	m_State = State::Hover;
	m_StateTime = 0.f;
	m_Cooldown = 1.5f;
	m_BlowCount = 0;
	m_StrikeFlash = 0.f;
	m_Phase = PhaseFor(HealthFraction());
}

void GodActor::RestingPlace(int hand, float& col, float& row) const
{
	float centerCol, centerRow;
	CenterTile(centerCol, centerRow);
	float sway = sinf(m_Clock * kHandSwayRate + hand * kPi) * kHandSway;
	col = centerCol + kHandRest[hand][0] + sway;
	row = centerRow + kHandRest[hand][1] + sway;
}

void GodActor::UpdateHands(float deltaTime)
{
	for (int hand = 0; hand < kHands; hand++)
	{
		float goalCol, goalRow;
		RestingPlace(hand, goalCol, goalRow);
		// Bowed, its palms rest flat on the board.
		float goalLift = IsGapOpen() ? 0.f : kHandRestLift;

		bool active = (hand == m_ActiveHand) && !m_Fallen && m_Provoked && !IsGapOpen();
		if (active && (m_Blow == Blow::Place || m_Blow == Blow::Sweep))
		{
			if (m_State == State::Windup)
			{
				goalCol = m_TargetCol;
				goalRow = m_TargetRow;
				goalLift = (m_Blow == Blow::Place) ? kHandRaisedLift : kHandSweepLift;
			}
			else if (m_State == State::Recover)
			{
				// Down on the board, or carried on along the sweep.
				goalCol = m_TargetCol;
				goalRow = m_TargetRow;
				goalLift = 0.f;
				if (m_Blow == Blow::Sweep)
				{
					goalCol += m_SweepCol * kSweepTravel;
					goalRow += m_SweepRow * kSweepTravel;
					goalLift = kHandSweepLift;
				}
			}
		}

		// Fallen, the hands drop to the board and lie there.
		if (m_Fallen)
		{
			goalCol = m_HandCol[hand];
			goalRow = m_HandRow[hand];
			goalLift = 0.f;
		}

		if (!m_HandsPlaced)
		{
			m_HandCol[hand] = goalCol;
			m_HandRow[hand] = goalRow;
			m_HandLift[hand] = goalLift;
			continue;
		}

		float follow = kHandChase * deltaTime;
		if (follow > 1.f)
		{
			follow = 1.f;
		}
		m_HandCol[hand] += (goalCol - m_HandCol[hand]) * follow;
		m_HandRow[hand] += (goalRow - m_HandRow[hand]) * follow;
		m_HandLift[hand] += (goalLift - m_HandLift[hand]) * follow;
	}
	m_HandsPlaced = true;
}

void GodActor::Fight(const ActorContext& ctx)
{
	m_StateTime += ctx.deltaTime;
	if (m_Cooldown > 0.f)
	{
		m_Cooldown -= ctx.deltaTime;
	}
	if (m_StrikeFlash > 0.f)
	{
		m_StrikeFlash -= ctx.deltaTime / kStrikeShowTime;
	}

	// That third of its life spent: the ward turns over to the next power
	// before anything else.
	int phase = PhaseFor(HealthFraction());
	if (phase != m_Phase)
	{
		m_Phase = phase;
		m_GapTimer = 0.f;
		ClearCores();
		m_State = State::Shift;
		m_StateTime = 0.f;
		ctx.impact->Shake(Tuning::God::kShiftShake);
		SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkStyleFor(WardAlignment()), kShiftSparks, kShiftSparkSpeed,
			kSparkLift);
		return;
	}

	if (m_State == State::Shift)
	{
		if (m_StateTime >= Tuning::God::kShiftTime)
		{
			m_State = State::Hover;
			m_StateTime = 0.f;
			m_Cooldown = Tuning::God::kCooldown;
			RaiseWard(ctx);
		}
		return;
	}

	// Bowed to the board, it does nothing but wait for the gap to close.
	if (IsGapOpen())
	{
		m_GapTimer -= ctx.deltaTime;
		if (!IsGapOpen())
		{
			RaiseWard(ctx);
			m_Cooldown = Tuning::God::kCooldown;
		}
		return;
	}
	if (!m_WardUp)
	{
		RaiseWard(ctx);
	}
	else if (CoresLeft() == 0)
	{
		OpenGap(ctx);
		return;
	}

	switch (m_State)
	{
	case State::Hover:
	{
		if (m_Cooldown <= 0.f)
		{
			Choose(ctx);
		}
		break;
	}
	case State::Windup:
	{
		if (m_StateTime >= m_Windup)
		{
			Release(ctx);
		}
		break;
	}
	case State::Recover:
	{
		if (m_StateTime >= Tuning::God::kRecover / FurySpeed())
		{
			m_State = State::Hover;
			m_StateTime = 0.f;
		}
		break;
	}
	default:
	{
		break;
	}
	}
}

void GodActor::Choose(const ActorContext& ctx)
{
	float playerCol, playerRow;
	WorldGrid::InverseIso(ctx.playerX, ctx.playerY, playerCol, playerRow);
	m_TargetCol = playerCol;
	m_TargetRow = playerRow;
	m_ActiveHand = m_BlowCount % kHands;

	const int* blows = kWardBlows0;
	int count = sizeof(kWardBlows0) / sizeof(kWardBlows0[0]);
	if (m_Phase == 1)
	{
		blows = kWardBlows1;
		count = sizeof(kWardBlows1) / sizeof(kWardBlows1[0]);
	}
	else if (m_Phase == 2)
	{
		blows = kWardBlows2;
		count = sizeof(kWardBlows2) / sizeof(kWardBlows2[0]);
	}
	Blow blow = (Blow)blows[m_BlowCount % count];

	switch (blow)
	{
	case Blow::Sweep:
	{
		// Across the line from its face to him, so stepping back from it
		// does not help.
		float faceX, faceY, faceCol, faceRow;
		FacePoint(faceX, faceY);
		WorldGrid::InverseIso(faceX, faceY, faceCol, faceRow);
		float toCol = playerCol - faceCol;
		float toRow = playerRow - faceRow;
		float length = sqrtf(toCol * toCol + toRow * toRow);
		if (length < 0.001f)
		{
			toCol = 1.f;
			length = 1.f;
		}
		m_SweepCol = -toRow / length;
		m_SweepRow = toCol / length;
		Start(Blow::Sweep, Tuning::God::kSweepWindup);
		break;
	}
	case Blow::Volley:
	{
		Start(Blow::Volley, Tuning::God::kVolleyWindup);
		break;
	}
	case Blow::Board:
	{
		m_BoardCol = (int)floorf(playerCol + 0.5f);
		m_BoardRow = (int)floorf(playerRow + 0.5f);
		m_BoardParity = m_BlowCount % 2;
		Start(Blow::Board, Tuning::God::kBoardWindup);
		break;
	}
	case Blow::Mire:
	{
		Start(Blow::Mire, Tuning::God::kMireWindup);
		break;
	}
	case Blow::Ring:
	{
		Start(Blow::Ring, Tuning::God::kRingWindup);
		break;
	}
	default:
	{
		Start(Blow::Place, Tuning::God::kPlaceWindup);
		break;
	}
	}
}

void GodActor::Start(Blow blow, float windup)
{
	m_Blow = blow;
	if (m_Phase == 2)
	{
		windup *= Tuning::God::kLastWardWindupScale;
	}
	m_Windup = windup / FurySpeed();
	m_State = State::Windup;
	m_StateTime = 0.f;
}

void GodActor::Release(const ActorContext& ctx)
{
	float faceX, faceY;
	FacePoint(faceX, faceY);

	switch (m_Blow)
	{
	case Blow::Place:
	{
		float x, y;
		WorldGrid::IsoPosition(m_TargetCol, m_TargetRow, x, y);
		Combat::StrikePlayerRadius(ctx, x, y, Tuning::God::kPlaceRadius, Tuning::God::kPlaceDamage * FuryDamage());
		ctx.impact->Shake(Tuning::God::kPlaceShake);
		break;
	}
	case Blow::Sweep:
	{
		float half = Tuning::God::kSweepLength * 0.5f;
		float x, y;
		WorldGrid::IsoPosition(m_TargetCol - m_SweepCol * half, m_TargetRow - m_SweepRow * half, x, y);
		Combat::StrikePlayerLine(ctx, x, y, m_SweepCol, m_SweepRow, Tuning::God::kSweepLength,
			Tuning::God::kSweepWidth, Tuning::God::kSweepDamage * FuryDamage());
		break;
	}
	case Blow::Volley:
	{
		// A fan of its ward's power from its face, centred on where he stood.
		float faceCol, faceRow;
		WorldGrid::InverseIso(faceX, faceY, faceCol, faceRow);
		float center = atan2f(m_TargetRow - faceRow, m_TargetCol - faceCol);
		int count = Tuning::God::kVolleyCount;
		float spread = Tuning::God::kVolleySpread * kDegToRad;
		for (int i = 0; i < count; i++)
		{
			float angle = center - spread * 0.5f + spread * i / (count - 1);
			std::unique_ptr<EnemyProjectileActor> shot(new EnemyProjectileActor(WardAlignment(), cosf(angle), sinf(angle),
				Tuning::God::kVolleySpeed * FurySpeed(), 0.f, Tuning::God::kVolleyLifetime,
				Tuning::God::kVolleyDamage * FuryDamage()));
			shot->SetLocalPosition(faceX, faceY);
			ctx.graph->Spawn(std::move(shot));
		}
		break;
	}
	case Blow::Board:
	{
		// Every square of one colour round where he stood strikes at once.
		float playerCol, playerRow;
		WorldGrid::InverseIso(ctx.playerX, ctx.playerY, playerCol, playerRow);
		int col = (int)floorf(playerCol + 0.5f);
		int row = (int)floorf(playerRow + 0.5f);
		int radius = Tuning::God::kBoardRadius;
		bool inside = abs(col - m_BoardCol) <= radius && abs(row - m_BoardRow) <= radius;
		if (inside && ((col + row) % 2 + 2) % 2 == m_BoardParity)
		{
			Combat::StrikePlayerRadius(ctx, ctx.playerX, ctx.playerY, 1.f, Tuning::God::kBoardDamage * FuryDamage());
		}
		ctx.impact->Shake(Tuning::God::kPlaceShake);
		break;
	}
	case Blow::Mire:
	{
		// Curses round where he stood: one under him, the rest about it.
		for (int i = 0; i < Tuning::God::kMireCount; i++)
		{
			float col = m_TargetCol;
			float row = m_TargetRow;
			if (i > 0)
			{
				float angle = Random::Angle();
				col += cosf(angle) * Tuning::God::kMireSpread;
				row += sinf(angle) * Tuning::God::kMireSpread;
			}
			float x, y;
			WorldGrid::IsoPosition(col, row, x, y);
			std::unique_ptr<CurseFieldActor> field(new CurseFieldActor());
			field->SetLocalPosition(x, y);
			ctx.graph->Spawn(std::move(field));
		}
		break;
	}
	case Blow::Ring:
	{
		// Light, dark and its own white by turns - never the gray.
		int count = Tuning::God::kRingCount;
		float offset = (m_BlowCount % 2 == 0) ? 0.f : 0.5f;
		for (int i = 0; i < count; i++)
		{
			float angle = (i + offset) * 2.f * kPi / count;
			Alignment alignment = (i % 3 == 0) ? Alignment::Light : ((i % 3 == 1) ? Alignment::Dark : Alignment::Divine);
			std::unique_ptr<EnemyProjectileActor> shot(new EnemyProjectileActor(alignment, cosf(angle), sinf(angle),
				Tuning::God::kRingSpeed * FurySpeed(), 0.f, Tuning::God::kRingLifetime,
				Tuning::God::kRingDamage * FuryDamage()));
			shot->SetLocalPosition(faceX, faceY);
			ctx.graph->Spawn(std::move(shot));
		}
		break;
	}
	}

	m_StrikeFlash = 1.f;
	float cooldown = Tuning::God::kCooldown * ((m_Phase == 2) ? Tuning::God::kLastWardWindupScale : 1.f);
	m_Cooldown = cooldown / FurySpeed();
	m_BlowCount++;
	m_State = State::Recover;
	m_StateTime = 0.f;
}

void GodActor::HandScreen(const ActorContext& ctx, int hand, float& x, float& y, float& depth) const
{
	float worldX, worldY;
	WorldGrid::IsoPosition(m_HandCol[hand], m_HandRow[hand], worldX, worldY);
	ctx.ToScreen(worldX, worldY, x, y);
	y += WorldGrid::GroundHeightAt(worldX, worldY) + m_HandLift[hand];
	depth = WorldGrid::TileDepth(worldX, worldY) + 0.6f;
}
