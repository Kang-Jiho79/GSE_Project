#include "stdafx.h"
#include "NoctisActor.h"
#include "SnareActor.h"
#include "ShadeActor.h"
#include "EnemyProjectileActor.h"
#include "SparkActor.h"
#include "SceneGraph.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Combat.h"
#include "Impact.h"
#include "PlayerStatus.h"
#include "Progress.h"
#include "Palette.h"
#include "Tuning.h"
#include "Dialogue.h"
#include "NoctisLikenessActor.h"
#include "ThroneRoomActor.h"
#include "Random.h"
#include <cmath>
#include "NoctisActorInternal.h"

namespace
{
	const float kStrikeShowTime = 0.25f;
	const float kGaitPerTile = 3.4f;
	const float kStrafeShare = 0.55f;
	const float kHoldSlack = 0.5f; // past his distance by this much, he comes on

	const int kCastSparks = 6;
	const float kCastSparkSpeed = 120.f;
	const float kSparkLift = 30.f;

	const KingActor::Lines kLines =
	{
		"어둠만 쥐고 와라. 계산은 내가 하지.",
		"죽이는 건 언제든 할 수 있다. 다시 와라.",
		"물러서는 것도 수다. 나쁘지 않군.",
		"……좋다. 네 어둠을 인정하지.",
		"녹티스의 축복  ·  피흡이 늘어난다",
		Dialogue::KingNoctis,
	};
}

NoctisActor::NoctisActor(int region, bool recognized)
	: KingActor("어둠의 왕 녹티스", region, Tuning::Noctis::kMaxHealth, Tuning::Noctis::kFuryTime, Form::Dark,
		kLines, recognized)
{
}

float NoctisActor::BodyRadius() const
{
	return Tuning::Noctis::kBodyRadius;
}

bool NoctisActor::Cunning() const
{
	return HealthFraction() < Tuning::Noctis::kPhaseShare;
}

float NoctisActor::Resist(float damage)
{
	// In the stance every blow is turned aside - and remembered.
	if (m_State == State::Counter)
	{
		m_Countered = true;
		return 0.f;
	}
	// Found out among his likenesses: the reckoning is broken.
	if (m_State == State::Reckon)
	{
		m_ReckonBroken = true;
	}
	return damage;
}

const char* NoctisActor::Hint() const
{
	return (IsDueling() && m_State == State::Reckon) ? "진짜는 그림자를 드리운다" : nullptr;
}

void NoctisActor::Drink(float amount)
{
	Mend(amount);
}

void NoctisActor::Fight(const ActorContext& ctx)
{
	m_StateTime += ctx.deltaTime;
	if (m_Cooldown > 0.f)
	{
		m_Cooldown -= ctx.deltaTime;
	}
	if (m_ShadeCooldown > 0.f)
	{
		m_ShadeCooldown -= ctx.deltaTime;
	}
	if (m_ReckonCooldown > 0.f)
	{
		m_ReckonCooldown -= ctx.deltaTime;
	}
	if (m_StrikeFlash > 0.f)
	{
		m_StrikeFlash -= ctx.deltaTime / kStrikeShowTime;
	}

	float dirCol, dirRow;
	float distance = ToPlayer(ctx, dirCol, dirRow);
	m_Moving = false;

	// He keeps count of how long he has been let stand close.
	if (distance <= Tuning::Noctis::kCloseRange)
	{
		m_Pressure += ctx.deltaTime;
	}
	else
	{
		m_Pressure -= Tuning::Noctis::kPressureDecay * ctx.deltaTime;
		if (m_Pressure < 0.f)
		{
			m_Pressure = 0.f;
		}
	}

	switch (m_State)
	{
	case State::Stalk:
	{
		FaceAlong(dirCol, dirRow);
		if (m_Cooldown <= 0.f)
		{
			Choose(ctx, distance, dirCol, dirRow);
			break;
		}
		Stalk(ctx, distance, dirCol, dirRow);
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
	case State::Lunge:
	{
		float step = Tuning::Noctis::kLungeLength / Tuning::Noctis::kLungeTime * ctx.deltaTime;
		StepAlong(m_DirCol, m_DirRow, step);
		if (m_StateTime >= Tuning::Noctis::kLungeTime)
		{
			Finish();
		}
		break;
	}
	case State::Counter:
	{
		FaceAlong(dirCol, dirRow);
		if (m_Countered)
		{
			m_State = State::Riposte;
			m_StateTime = 0.f;
		}
		else if (m_StateTime >= Tuning::Noctis::kCounterTime)
		{
			Finish();
		}
		break;
	}
	case State::Riposte:
	{
		if (m_StateTime >= Tuning::Noctis::kCounterDelay)
		{
			Combat::StrikePlayerRadius(ctx, WorldX(), WorldY(), Tuning::Noctis::kCounterRange,
				Tuning::Noctis::kCounterDamage * FuryDamage());
			SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Dark, kCastSparks * 2, kCastSparkSpeed * 1.5f,
				kSparkLift);
			ctx.impact->Shake(Tuning::Noctis::kCounterShake);
			m_StrikeFlash = 1.f;
			Finish();
		}
		break;
	}
	case State::Recover:
	{
		if (m_StateTime >= Tuning::Noctis::kRecover / FurySpeed())
		{
			m_State = State::Stalk;
			m_StateTime = 0.f;
		}
		break;
	}
	case State::Reckon:
	{
		UpdateReckoning(ctx, dirCol, dirRow);
		break;
	}
	case State::Stagger:
	{
		if (m_StateTime >= m_StaggerTime)
		{
			Finish();
		}
		break;
	}
	}
}

void NoctisActor::StartReckoning(const ActorContext& ctx)
{
	for (int i = 0; i < Tuning::Noctis::kLikenesses; i++)
	{
		std::unique_ptr<NoctisLikenessActor> likeness(new NoctisLikenessActor(this));
		likeness->SetLocalPosition(WorldX(), WorldY());
		ctx.graph->Spawn(std::move(likeness));
	}
	SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Dark, kCastSparks * 2, kCastSparkSpeed, kSparkLift);

	m_State = State::Reckon;
	m_StateTime = 0.f;
	m_ReckonBroken = false;
	m_ReckonTurn = 0.f;
	m_RealSlot = 0;
	m_SwapTimer = Tuning::Noctis::kReckonSwap;
	m_ReckonCooldown = Tuning::Noctis::kReckonCooldown;
	m_LastBlow = Blow::Cut;
}

void NoctisActor::UpdateReckoning(const ActorContext& ctx, float dirCol, float dirRow)
{
	// Found out: the likenesses come apart, and he reels.
	if (m_ReckonBroken)
	{
		ctx.graph->ForEach<NoctisLikenessActor>([&](NoctisLikenessActor& likeness)
		{
			likeness.Dissolve();
		});
		SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Dark, kCastSparks * 2, kCastSparkSpeed * 1.5f,
			kSparkLift);
		ctx.impact->Shake(Tuning::Noctis::kCounterShake);
		m_State = State::Stagger;
		m_StateTime = 0.f;
		m_StaggerTime = Tuning::Noctis::kReckonStagger;
		return;
	}

	// Too long: all four at him at once.
	if (m_StateTime >= Tuning::Noctis::kReckonTime)
	{
		float playerCol, playerRow;
		WorldGrid::InverseIso(ctx.playerX, ctx.playerY, playerCol, playerRow);
		ctx.graph->ForEach<NoctisLikenessActor>([&](NoctisLikenessActor& likeness)
		{
			float col, row;
			WorldGrid::InverseIso(likeness.WorldX(), likeness.WorldY(), col, row);
			float dc = playerCol - col;
			float dr = playerRow - row;
			float length = sqrtf(dc * dc + dr * dr);
			if (length > 0.f)
			{
				likeness.Rush(dc / length, dr / length);
			}
		});
		Start(Blow::Lunge, Tuning::Noctis::kReckonRush, dirCol, dirRow);
		return;
	}

	// Round the hall, every so often trading places.
	m_ReckonTurn += Tuning::Noctis::kReckonTurn * ctx.deltaTime;
	m_SwapTimer -= ctx.deltaTime;
	if (m_SwapTimer <= 0.f)
	{
		m_RealSlot = (m_RealSlot + 1 + Random::Range(0, 2)) % 4;
		m_SwapTimer = Tuning::Noctis::kReckonSwap;
	}

	float centerCol, centerRow;
	ThroneRoomActor::Center(centerCol, centerRow);
	auto slot = [&](int index, float& col, float& row)
	{
		float angle = m_ReckonTurn + index * kPi * 0.5f;
		col = centerCol + cosf(angle) * Tuning::Noctis::kReckonRing;
		row = centerRow + sinf(angle) * Tuning::Noctis::kReckonRing;
	};

	// His own place, and the rest for his likenesses in turn.
	float toCol, toRow, col, row;
	slot(m_RealSlot, toCol, toRow);
	WorldGrid::InverseIso(WorldX(), WorldY(), col, row);
	float dc = toCol - col;
	float dr = toRow - row;
	float distance = sqrtf(dc * dc + dr * dr);
	if (distance > 0.05f)
	{
		float step = 6.f * ctx.deltaTime;
		StepAlong(dc / distance, dr / distance, (step < distance) ? step : distance);
		m_Moving = true;
		m_Gait += step * kGaitPerTile;
	}
	FaceAlong(dirCol, dirRow);

	int next = 0;
	ctx.graph->ForEach<NoctisLikenessActor>([&](NoctisLikenessActor& likeness)
	{
		if (next == m_RealSlot)
		{
			next++;
		}
		float likeCol, likeRow;
		slot(next % 4, likeCol, likeRow);
		likeness.MoveTo(likeCol, likeRow);
		next++;
	});
}

void NoctisActor::Stalk(const ActorContext& ctx, float distance, float dirCol, float dirRow)
{
	m_StrafeTimer -= ctx.deltaTime;
	if (m_StrafeTimer <= 0.f)
	{
		m_StrafeSign = -m_StrafeSign;
		m_StrafeTimer = Tuning::Noctis::kStrafeTime;
	}

	// He never comes all the way; he waits at his distance, circling, for him
	// to come instead.
	float step = Tuning::Noctis::kSpeed * FurySpeed() * ctx.deltaTime;
	if (distance > Tuning::Noctis::kHoldRange + kHoldSlack)
	{
		StepAlong(dirCol, dirRow, step);
	}
	else
	{
		step *= kStrafeShare;
		StepAlong(-dirRow * m_StrafeSign, dirCol * m_StrafeSign, step);
	}

	m_Moving = true;
	m_Gait += step * kGaitPerTile;
}

void NoctisActor::Choose(const ActorContext& ctx, float distance, float dirCol, float dirRow)
{
	// Worn down, he makes his reckoning.
	if (HealthFraction() < Tuning::Noctis::kReckonShare && m_ReckonCooldown <= 0.f)
	{
		StartReckoning(ctx);
		return;
	}

	int snareEvery = Cunning() ? 3 : 4;
	if (m_BlowCount % snareEvery == snareEvery - 1
		&& SnaresLaid(ctx) + Tuning::Noctis::kSnares <= Tuning::Noctis::kMaxSnares)
	{
		Start(Blow::Snares, Tuning::Noctis::kSnareWindup, dirCol, dirRow);
		return;
	}

	if (distance <= Tuning::Noctis::kCloseRange)
	{
		// Kept close long enough, he stops cutting and waits to be struck.
		if (m_Pressure >= Tuning::Noctis::kPressureForCounter && m_LastBlow != Blow::Counter)
		{
			m_Blow = Blow::Counter;
			m_LastBlow = Blow::Counter;
			m_State = State::Counter;
			m_StateTime = 0.f;
			m_Countered = false;
			m_Pressure = 0.f;
			return;
		}
		Start(Blow::Cut, Tuning::Noctis::kCutWindup, dirCol, dirRow);
		return;
	}

	if (distance >= Tuning::Noctis::kFarRange)
	{
		if (m_ShadeCooldown <= 0.f)
		{
			Start(Blow::Shades, Tuning::Noctis::kShadeWindup, dirCol, dirRow);
		}
		else
		{
			Start(Blow::Orbs, Tuning::Noctis::kOrbWindup, dirCol, dirRow);
		}
		return;
	}

	Start(Blow::Lunge, Tuning::Noctis::kLungeWindup, dirCol, dirRow);
}

void NoctisActor::Start(Blow blow, float windup, float dirCol, float dirRow)
{
	m_Blow = blow;
	m_LastBlow = blow;
	m_DirCol = dirCol;
	m_DirRow = dirRow;
	FaceAlong(dirCol, dirRow);

	if (Cunning())
	{
		windup *= Tuning::Noctis::kPhaseWindupScale;
	}
	m_Windup = windup / FurySpeed();
	m_State = State::Windup;
	m_StateTime = 0.f;
}

void NoctisActor::Release(const ActorContext& ctx)
{
	switch (m_Blow)
	{
	case Blow::Cut:
	{
		Combat::StrikePlayerArc(ctx, WorldX(), WorldY(), m_DirCol, m_DirRow, Tuning::Noctis::kCutRange, 180.f,
			Tuning::Noctis::kCutDamage * FuryDamage());
		break;
	}
	case Blow::Lunge:
	{
		// The whole marked line is struck as he goes; he arrives a moment later.
		Combat::StrikePlayerLine(ctx, WorldX(), WorldY(), m_DirCol, m_DirRow, Tuning::Noctis::kLungeLength,
			Tuning::Noctis::kLungeWidth, Tuning::Noctis::kLungeDamage * FuryDamage());
		m_StrikeFlash = 1.f;
		m_State = State::Lunge;
		m_StateTime = 0.f;
		return;
	}
	case Blow::Snares:
	{
		LaySnares(ctx);
		break;
	}
	case Blow::Shades:
	{
		RaiseShades(ctx);
		m_ShadeCooldown = Tuning::Noctis::kShadeCooldown;
		break;
	}
	case Blow::Orbs:
	{
		ThrowOrbs(ctx);
		break;
	}
	default:
	{
		break;
	}
	}

	m_StrikeFlash = 1.f;
	Finish();
}

void NoctisActor::LaySnares(const ActorContext& ctx)
{
	float col, row;
	WorldGrid::InverseIso(WorldX(), WorldY(), col, row);

	// A ring round himself, turned a little each time so no path through it
	// stays safe.
	int count = Tuning::Noctis::kSnares;
	float turn = m_BlowCount * 0.7f;
	for (int i = 0; i < count; i++)
	{
		float angle = turn + i * 2.f * kPi / count;
		float snareCol = col + cosf(angle) * Tuning::Noctis::kSnareRing;
		float snareRow = row + sinf(angle) * Tuning::Noctis::kSnareRing;
		WorldGrid::ClampToMap(snareCol, snareRow);
		if (WorldGrid::IsBlocked(snareCol, snareRow))
		{
			continue;
		}

		std::unique_ptr<SnareActor> snare(new SnareActor(this, Tuning::Noctis::kSnareDamage * FuryDamage()));
		float x, y;
		WorldGrid::IsoPosition(snareCol, snareRow, x, y);
		snare->SetLocalPosition(x, y);
		ctx.graph->Spawn(std::move(snare));
	}

	SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Dark, kCastSparks, kCastSparkSpeed, kSparkLift);
}

void NoctisActor::RaiseShades(const ActorContext& ctx)
{
	float playerCol, playerRow;
	WorldGrid::InverseIso(ctx.playerX, ctx.playerY, playerCol, playerRow);

	// Out of the ground to either side of him, across the way to the king.
	for (int i = 0; i < Tuning::Noctis::kShades; i++)
	{
		float side = (i % 2 == 0) ? 1.f : -1.f;
		float shadeCol = playerCol - m_DirRow * side * Tuning::Noctis::kShadeSpread;
		float shadeRow = playerRow + m_DirCol * side * Tuning::Noctis::kShadeSpread;
		WorldGrid::ClampToMap(shadeCol, shadeRow);
		if (WorldGrid::IsBlocked(shadeCol, shadeRow))
		{
			continue;
		}

		std::unique_ptr<ShadeActor> shade(new ShadeActor(this, Tuning::Noctis::kShadeDamage * FuryDamage()));
		float x, y;
		WorldGrid::IsoPosition(shadeCol, shadeRow, x, y);
		shade->SetLocalPosition(x, y);
		ctx.graph->Spawn(std::move(shade));
		SparkActor::Burst(*ctx.graph, x, y, SparkActor::Style::Dark, kCastSparks, kCastSparkSpeed, kSparkLift);
	}
}

void NoctisActor::ThrowOrbs(const ActorContext& ctx)
{
	int count = Tuning::Noctis::kOrbs;
	float spacing = Tuning::Noctis::kOrbSpread * kDegToRad / (count - 1);
	float center = atan2f(m_DirRow, m_DirCol);
	for (int i = 0; i < count; i++)
	{
		float angle = center + (i - (count - 1) * 0.5f) * spacing;
		std::unique_ptr<EnemyProjectileActor> orb(new EnemyProjectileActor(Alignment::Dark, cosf(angle), sinf(angle),
			Tuning::Noctis::kOrbSpeed * FurySpeed(), Tuning::Noctis::kOrbTurn, Tuning::Noctis::kOrbLifetime,
			Tuning::Noctis::kOrbDamage * FuryDamage()));
		orb->SetLocalPosition(WorldX(), WorldY());
		ctx.graph->Spawn(std::move(orb));
	}
}

int NoctisActor::SnaresLaid(const ActorContext& ctx) const
{
	int count = 0;
	ctx.graph->ForEach<SnareActor>([&](SnareActor& snare)
	{
		if (snare.Owner() == this && !snare.IsDestroyed())
		{
			count++;
		}
	});
	return count;
}

void NoctisActor::Finish()
{
	m_Cooldown = Tuning::Noctis::kCooldown / FurySpeed();
	m_BlowCount++;
	m_State = State::Recover;
	m_StateTime = 0.f;
}

void NoctisActor::ResetMoves()
{
	m_State = State::Stalk;
	m_Blow = Blow::Cut;
	m_LastBlow = Blow::Cut;
	m_StateTime = 0.f;
	m_Cooldown = 1.f;
	m_ShadeCooldown = 0.f;
	m_BlowCount = 0;
	m_Pressure = 0.f;
	m_Countered = false;
	m_StrikeFlash = 0.f;
	m_ReckonCooldown = 0.f;
	m_ReckonBroken = false;
}

void NoctisActor::Reward(const ActorContext& ctx)
{
	ctx.status->darkBlessing = true;
	ctx.progress->recognizedByNoctis = true;
}
