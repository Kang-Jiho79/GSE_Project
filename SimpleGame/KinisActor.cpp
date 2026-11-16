#include "stdafx.h"
#include "KinisActor.h"
#include "EnemyProjectileActor.h"
#include "SceneGraph.h"
#include "DrawList.h"
#include "WorldGrid.h"
#include "Combat.h"
#include "Impact.h"
#include "Palette.h"
#include "Tuning.h"
#include <cmath>
#include "KinisActorInternal.h"

KinisActor::KinisActor(int region)
	: BossActor("키니스", Tuning::Kinis::kMaxHealth, region, Tuning::Kinis::kWakeRange, Tuning::Kinis::kLeashRange,
		Tuning::Kinis::kFuryTime)
{
}

float KinisActor::BodyRadius() const
{
	return Tuning::Kinis::kBodyRadius;
}

float KinisActor::TakeHit(float damage)
{
	if (!m_Provoked)
	{
		return 0.f;
	}
	return BossActor::TakeHit(damage);
}

void KinisActor::Provoke()
{
	m_Provoked = true;
	RequestWake();
}

bool KinisActor::HasFallen() const
{
	return m_Fallen;
}

bool KinisActor::Worn() const
{
	return HealthFraction() < Tuning::Kinis::kPhaseShare;
}

int KinisActor::LanceCount() const
{
	return Worn() ? 3 : 1;
}

float KinisActor::LanceAngle(int index) const
{
	// The middle one straight at him, the others to either side.
	return (index - (LanceCount() - 1) * 0.5f) * Tuning::Kinis::kLanceSpread * kDegToRad;
}

void KinisActor::OnUpdate(const ActorContext& ctx)
{
	m_Breath += ctx.deltaTime;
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

void KinisActor::Defeated(const ActorContext& ctx)
{
	m_Fallen = true;
	m_FallenTime = 0.f;
	ctx.impact->HitStop(Tuning::Boss::kDefeatStop);
	ctx.impact->Shake(Tuning::Boss::kDefeatShake);
}

void KinisActor::Reward(const ActorContext& ctx)
{
}

void KinisActor::OnReset(const ActorContext& ctx)
{
	m_State = State::Stalk;
	m_StateTime = 0.f;
	m_Cooldown = 1.f;
	m_BlowCount = 0;
	m_StrikeFlash = 0.f;
}

void KinisActor::Fight(const ActorContext& ctx)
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

	float dirCol, dirRow;
	float distance = ToPlayer(ctx, dirCol, dirRow);
	m_Moving = false;

	switch (m_State)
	{
	case State::Stalk:
	{
		FaceAlong(dirCol, dirRow);
		if (m_Cooldown <= 0.f)
		{
			if (m_BlowCount % 3 == 2)
			{
				Start(Blow::Ring, Tuning::Kinis::kRingWindup, dirCol, dirRow);
			}
			else if (distance <= Tuning::Kinis::kCleaveReach)
			{
				Start(Blow::Cleave, Tuning::Kinis::kCleaveWindup, dirCol, dirRow);
			}
			else
			{
				Start(Blow::Lance, Tuning::Kinis::kLanceWindup, dirCol, dirRow);
			}
			break;
		}

		if (distance > Tuning::Kinis::kKeepRange)
		{
			float step = Tuning::Kinis::kSpeed * FurySpeed() * ctx.deltaTime;
			if (step > distance - Tuning::Kinis::kKeepRange)
			{
				step = distance - Tuning::Kinis::kKeepRange;
			}
			StepAlong(dirCol, dirRow, step);
			m_Moving = true;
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
		if (m_StateTime >= Tuning::Kinis::kRecover / FurySpeed())
		{
			m_State = State::Stalk;
			m_StateTime = 0.f;
		}
		break;
	}
	}
}

void KinisActor::Start(Blow blow, float windup, float dirCol, float dirRow)
{
	m_Blow = blow;
	m_DirCol = dirCol;
	m_DirRow = dirRow;
	FaceAlong(dirCol, dirRow);

	if (Worn())
	{
		windup *= Tuning::Kinis::kPhaseWindupScale;
	}
	m_Windup = windup / FurySpeed();
	m_State = State::Windup;
	m_StateTime = 0.f;
}

void KinisActor::Release(const ActorContext& ctx)
{
	switch (m_Blow)
	{
	case Blow::Lance:
	{
		float center = atan2f(m_DirRow, m_DirCol);
		for (int i = 0; i < LanceCount(); i++)
		{
			float angle = center + LanceAngle(i);
			Combat::StrikePlayerLine(ctx, WorldX(), WorldY(), cosf(angle), sinf(angle), Tuning::Kinis::kLanceLength,
				Tuning::Kinis::kLanceWidth, Tuning::Kinis::kLanceDamage * FuryDamage());
		}
		ctx.impact->Shake(Tuning::Kinis::kLanceShake);
		break;
	}
	case Blow::Cleave:
	{
		Combat::StrikePlayerArc(ctx, WorldX(), WorldY(), m_DirCol, m_DirRow, Tuning::Kinis::kCleaveRange,
			Tuning::Kinis::kCleaveArc, Tuning::Kinis::kCleaveDamage * FuryDamage());
		break;
	}
	case Blow::Ring:
	{
		// Light and dark by turns: the gray, coming apart into what it was.
		int count = Worn() ? Tuning::Kinis::kPhaseRingCount : Tuning::Kinis::kRingCount;
		float offset = (m_BlowCount % 2 == 0) ? 0.f : 0.5f;
		for (int i = 0; i < count; i++)
		{
			float angle = (i + offset) * 2.f * kPi / count;
			Alignment alignment = (i % 2 == 0) ? Alignment::Light : Alignment::Dark;
			std::unique_ptr<EnemyProjectileActor> shot(new EnemyProjectileActor(alignment, cosf(angle), sinf(angle),
				Tuning::Kinis::kRingSpeed * FurySpeed(), 0.f, Tuning::Kinis::kRingLifetime,
				Tuning::Kinis::kRingDamage * FuryDamage()));
			shot->SetLocalPosition(WorldX(), WorldY());
			ctx.graph->Spawn(std::move(shot));
		}
		break;
	}
	}

	m_StrikeFlash = 1.f;
	m_Cooldown = Tuning::Kinis::kCooldown / FurySpeed();
	m_BlowCount++;
	m_State = State::Recover;
	m_StateTime = 0.f;
}
