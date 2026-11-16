#include "stdafx.h"
#include "LuciusActor.h"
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
#include "WitnessLampActor.h"
#include "ThroneRoomActor.h"
#include <cmath>
#include "LuciusActorInternal.h"

namespace
{
	const float kFlashTime = 0.35f;
	const float kStrikeShowTime = 0.25f;
	const float kGaitPerTile = 3.2f;
	const float kStrafeShare = 0.6f; // of his speed, while circling

	const int kStepSparks = 8;
	const float kStepSparkSpeed = 140.f;
	const int kBreakSparks = 18;
	const float kBreakSparkSpeed = 220.f;
	const float kSparkLift = 30.f;

	const KingActor::Lines kLines =
	{
		"빛만으로 내게 닿아 보아라.",
		"쓰러진 자를 치는 것은 빛의 길이 아니다.",
		"등을 보이는 것 또한 하나의 답이겠지.",
		"……인정하마. 그대의 빛은 진짜다.",
		"루키우스의 축복  ·  빛의 공격이 강해진다",
		Dialogue::KingLucius,
	};
}

LuciusActor::LuciusActor(int region, bool recognized)
	: KingActor("빛의 왕 루키우스", region, Tuning::Lucius::kMaxHealth, Tuning::Lucius::kFuryTime, Form::Light,
		kLines, recognized)
{
}

float LuciusActor::BodyRadius() const
{
	return Tuning::Lucius::kBodyRadius;
}

void LuciusActor::Pierce()
{
	if (m_State != State::Sanctuary)
	{
		return;
	}

	// Straight through the dome: it shatters, and the same beam lands on him.
	Stagger(Tuning::Lucius::kStaggerTime);
	m_SanctuaryCooldown = Tuning::Lucius::kSanctuaryCooldown;
	m_BreakPending = true;
}

void LuciusActor::Stagger(float seconds)
{
	m_State = State::Stagger;
	m_StateTime = 0.f;
	m_StaggerTime = seconds;
}

const char* LuciusActor::Hint() const
{
	return (IsDueling() && m_State == State::Witness) ? "증인의 등불을 꺼라" : nullptr;
}

float LuciusActor::Resist(float damage)
{
	if (m_State == State::Sanctuary)
	{
		return 0.f;
	}
	if (m_State == State::Stagger)
	{
		return damage * Tuning::Lucius::kStaggerDamageScale;
	}
	return damage;
}

int LuciusActor::JudgmentLines() const
{
	return (HealthFraction() < Tuning::Lucius::kPhaseShare) ? 4 : 2;
}

void LuciusActor::JudgmentLine(int index, float& dirCol, float& dirRow) const
{
	const float kDiagonal = 0.70710678f;
	switch (index)
	{
	case 0:
	{
		dirCol = 1.f;
		dirRow = 0.f;
		break;
	}
	case 1:
	{
		dirCol = 0.f;
		dirRow = 1.f;
		break;
	}
	case 2:
	{
		dirCol = kDiagonal;
		dirRow = kDiagonal;
		break;
	}
	default:
	{
		dirCol = kDiagonal;
		dirRow = -kDiagonal;
		break;
	}
	}
}

void LuciusActor::Fight(const ActorContext& ctx)
{
	m_StateTime += ctx.deltaTime;
	if (m_Cooldown > 0.f)
	{
		m_Cooldown -= ctx.deltaTime;
	}
	if (m_SanctuaryCooldown > 0.f)
	{
		m_SanctuaryCooldown -= ctx.deltaTime;
	}
	if (m_WitnessCooldown > 0.f)
	{
		m_WitnessCooldown -= ctx.deltaTime;
	}
	if (m_VerdictFlash > 0.f)
	{
		m_VerdictFlash -= ctx.deltaTime / kFlashTime;
	}
	if (m_JudgmentFlash > 0.f)
	{
		m_JudgmentFlash -= ctx.deltaTime / kFlashTime;
	}
	if (m_StrikeFlash > 0.f)
	{
		m_StrikeFlash -= ctx.deltaTime / kStrikeShowTime;
	}

	if (m_BreakPending)
	{
		SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Light, kBreakSparks, kBreakSparkSpeed, kSparkLift);
		ctx.impact->Shake(Tuning::Lucius::kBreakShake);
		m_BreakPending = false;
	}

	float dirCol, dirRow;
	float distance = ToPlayer(ctx, dirCol, dirRow);
	m_Moving = false;

	switch (m_State)
	{
	case State::Walk:
	{
		FaceAlong(dirCol, dirRow);
		if (m_Cooldown <= 0.f)
		{
			Choose(ctx, distance);
			break;
		}
		Walk(ctx, distance, dirCol, dirRow);
		break;
	}
	case State::Windup:
	{
		if (m_StateTime >= m_Windup)
		{
			Release(ctx, dirCol, dirRow);
		}
		break;
	}
	case State::Volley:
	{
		FaceAlong(dirCol, dirRow);
		if (m_StateTime >= m_NextWave)
		{
			ThrowWave(ctx, dirCol, dirRow);
		}
		break;
	}
	case State::Sanctuary:
	{
		Mend(Tuning::Lucius::kSanctuaryHeal * ctx.deltaTime);
		if (m_StateTime >= Tuning::Lucius::kSanctuaryTime)
		{
			m_SanctuaryCooldown = Tuning::Lucius::kSanctuaryCooldown;
			Finish(Tuning::Lucius::kCooldown);
		}
		break;
	}
	case State::Stagger:
	{
		if (m_StateTime >= m_StaggerTime)
		{
			Finish(Tuning::Lucius::kCooldown * 0.5f);
		}
		break;
	}
	case State::Witness:
	{
		FaceAlong(dirCol, dirRow);
		UpdateWitness(ctx, dirCol, dirRow);
		break;
	}
	case State::Recover:
	{
		if (m_StateTime >= Tuning::Lucius::kRecover / FurySpeed())
		{
			m_State = State::Walk;
			m_StateTime = 0.f;
		}
		break;
	}
	}
}

void LuciusActor::Walk(const ActorContext& ctx, float distance, float dirCol, float dirRow)
{
	m_StrafeTimer -= ctx.deltaTime;
	if (m_StrafeTimer <= 0.f)
	{
		m_StrafeSign = -m_StrafeSign;
		m_StrafeTimer = Tuning::Lucius::kStrafeTime;
	}

	// Too close and he gives ground; too far and he comes on; between, he
	// circles, never standing still to be aimed at.
	float step = Tuning::Lucius::kSpeed * FurySpeed() * ctx.deltaTime;
	if (distance < Tuning::Lucius::kKeepNear)
	{
		StepAlong(-dirCol, -dirRow, step);
	}
	else if (distance > Tuning::Lucius::kKeepFar)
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

void LuciusActor::Choose(const ActorContext& ctx, float distance)
{
	// Worn down, he calls witnesses against him.
	if (HealthFraction() < Tuning::Lucius::kWitnessShare && m_WitnessCooldown <= 0.f)
	{
		CallWitnesses(ctx);
		return;
	}

	if (HealthFraction() < Tuning::Lucius::kSanctuaryShare && m_SanctuaryCooldown <= 0.f)
	{
		m_State = State::Sanctuary;
		m_StateTime = 0.f;
		SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Light, kStepSparks, kStepSparkSpeed, kSparkLift);
		return;
	}

	if (distance < Tuning::Lucius::kRadianceRadius)
	{
		Start(Blow::Radiance, Tuning::Lucius::kRadianceWindup);
		return;
	}

	if (m_BlowCount % 3 == 2)
	{
		// Called down where he stands as it begins - stay, and it lands.
		WorldGrid::InverseIso(ctx.playerX, ctx.playerY, m_TargetCol, m_TargetRow);
		Start(Blow::Judgment, Tuning::Lucius::kJudgmentWindup);
		return;
	}

	Start(Blow::Volley, Tuning::Lucius::kVolleyWindup);
}

void LuciusActor::Start(Blow blow, float windup)
{
	m_Blow = blow;
	m_Windup = windup / FurySpeed();
	m_State = State::Windup;
	m_StateTime = 0.f;
}

void LuciusActor::Release(const ActorContext& ctx, float dirCol, float dirRow)
{
	switch (m_Blow)
	{
	case Blow::Volley:
	{
		m_State = State::Volley;
		m_StateTime = 0.f;
		m_WavesLeft = Tuning::Lucius::kVolleyWaves;
		m_NextWave = 0.f;
		return;
	}
	case Blow::Judgment:
	{
		float centerX, centerY;
		WorldGrid::IsoPosition(m_TargetCol, m_TargetRow, centerX, centerY);
		float reach = Tuning::Lucius::kJudgmentReach;
		for (int i = 0; i < JudgmentLines(); i++)
		{
			float lineCol, lineRow, originX, originY;
			JudgmentLine(i, lineCol, lineRow);
			WorldGrid::IsoPosition(m_TargetCol - lineCol * reach, m_TargetRow - lineRow * reach, originX, originY);
			Combat::StrikePlayerLine(ctx, originX, originY, lineCol, lineRow, reach * 2.f,
				Tuning::Lucius::kJudgmentWidth, Tuning::Lucius::kJudgmentDamage * FuryDamage());
		}
		SparkActor::Burst(*ctx.graph, centerX, centerY, SparkActor::Style::Light, kStepSparks, kStepSparkSpeed, kSparkLift);
		ctx.impact->Shake(Tuning::Lucius::kJudgmentShake);
		m_JudgmentFlash = 1.f;
		break;
	}
	case Blow::Radiance:
	{
		Combat::StrikePlayerRadius(ctx, WorldX(), WorldY(), Tuning::Lucius::kRadianceRadius,
			Tuning::Lucius::kRadianceDamage * FuryDamage());

		// Then a step back out of his reach, leaving light where he stood.
		SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Light, kStepSparks, kStepSparkSpeed, kSparkLift);
		StepAlong(-dirCol, -dirRow, Tuning::Lucius::kRadianceStep);
		SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Light, kStepSparks, kStepSparkSpeed, kSparkLift);
		break;
	}
	}

	m_StrikeFlash = 1.f;
	Finish(Tuning::Lucius::kCooldown);
}

void LuciusActor::ThrowWave(const ActorContext& ctx, float dirCol, float dirRow)
{
	ThrowFan(ctx, dirCol, dirRow);
	m_WavesLeft--;
	m_NextWave += Tuning::Lucius::kVolleyGap / FurySpeed();
	if (m_WavesLeft <= 0)
	{
		Finish(Tuning::Lucius::kCooldown);
	}
}

void LuciusActor::CallWitnesses(const ActorContext& ctx)
{
	// Three of the hall's four corners - a different one left dark each time.
	float centerCol, centerRow;
	ThroneRoomActor::Center(centerCol, centerRow);
	int skip = m_BlowCount % 4;
	float reach = Tuning::Lucius::kWitnessCorner;
	int lit = 0;
	for (int corner = 0; corner < 4 && lit < Tuning::Lucius::kWitnessLamps; corner++)
	{
		if (corner == skip)
		{
			continue;
		}
		float col = centerCol + ((corner % 2 == 0) ? -reach : reach);
		float row = centerRow + ((corner < 2) ? -reach : reach);
		std::unique_ptr<WitnessLampActor> lamp(new WitnessLampActor(this, Tuning::Lucius::kWitnessTime));
		float x, y;
		WorldGrid::IsoPosition(col, row, x, y);
		lamp->SetLocalPosition(x, y);
		ctx.graph->Spawn(std::move(lamp));
		SparkActor::Burst(*ctx.graph, x, y, SparkActor::Style::Light, kStepSparks, kStepSparkSpeed, kSparkLift);
		lit++;
	}

	m_State = State::Witness;
	m_StateTime = 0.f;
	m_NextWave = Tuning::Lucius::kVolleyGap * 3.f;
	m_WitnessCooldown = Tuning::Lucius::kWitnessCooldown;
}

void LuciusActor::UpdateWitness(const ActorContext& ctx, float dirCol, float dirRow)
{
	int lit = 0;
	ctx.graph->ForEach<WitnessLampActor>([&](WitnessLampActor& lamp)
	{
		if (!lamp.IsDestroyed() && lamp.IsLit())
		{
			lit++;
		}
	});

	// Every one put out: he reels.
	if (lit == 0 && m_StateTime > 0.2f)
	{
		SparkActor::Burst(*ctx.graph, WorldX(), WorldY(), SparkActor::Style::Light, kBreakSparks, kBreakSparkSpeed, kSparkLift);
		ctx.impact->Shake(Tuning::Lucius::kBreakShake);
		Stagger(Tuning::Lucius::kWitnessStagger);
		return;
	}
	if (m_StateTime >= Tuning::Lucius::kWitnessTime)
	{
		PassVerdict(ctx, lit);
		return;
	}

	// Meanwhile, spears to keep him from them.
	if (m_StateTime >= m_NextWave)
	{
		ThrowFan(ctx, dirCol, dirRow);
		m_NextWave += Tuning::Lucius::kVolleyGap * 3.f / FurySpeed();
	}
}

void LuciusActor::PassVerdict(const ActorContext& ctx, int lit)
{
	ctx.graph->ForEach<WitnessLampActor>([&](WitnessLampActor& lamp)
	{
		lamp.Snuff();
	});

	// A pillar between them shelters him.
	float col, row, playerCol, playerRow;
	WorldGrid::InverseIso(WorldX(), WorldY(), col, row);
	WorldGrid::InverseIso(ctx.playerX, ctx.playerY, playerCol, playerRow);
	float dc = playerCol - col;
	float dr = playerRow - row;
	float length = sqrtf(dc * dc + dr * dr);
	bool sheltered = false;
	const float kSample = 0.3f;
	for (float along = 1.f; along < length - 0.5f && !sheltered; along += kSample)
	{
		sheltered = WorldGrid::IsBlocked(col + dc / length * along, row + dr / length * along);
	}
	if (!sheltered)
	{
		Combat::StrikePlayerRadius(ctx, ctx.playerX, ctx.playerY, 0.5f, Tuning::Lucius::kVerdictDamage * lit * FuryDamage());
	}
	ctx.impact->Shake(Tuning::Lucius::kVerdictShake);
	m_VerdictFlash = 1.f;
	m_StrikeFlash = 1.f;
	Finish(Tuning::Lucius::kCooldown);
}

void LuciusActor::ThrowFan(const ActorContext& ctx, float dirCol, float dirRow)
{
	// Aimed afresh every wave, and each fan turned half a step from the last,
	// so the gap that saved him once does not save him twice.
	int count = Tuning::Lucius::kVolleySpears;
	float spacing = Tuning::Lucius::kVolleySpread * kDegToRad / (count - 1);
	float offset = (m_WaveIndex % 2 == 0) ? 0.f : 0.5f;
	float center = atan2f(dirRow, dirCol);

	for (int i = 0; i < count; i++)
	{
		float angle = center + (i - (count - 1) * 0.5f + offset) * spacing;
		std::unique_ptr<EnemyProjectileActor> spear(new EnemyProjectileActor(Alignment::Light, cosf(angle), sinf(angle),
			Tuning::Lucius::kSpearSpeed * FurySpeed(), 0.f, Tuning::Lucius::kSpearLifetime,
			Tuning::Lucius::kSpearDamage * FuryDamage()));
		spear->SetLocalPosition(WorldX(), WorldY());
		ctx.graph->Spawn(std::move(spear));
	}

	m_StrikeFlash = 1.f;
	m_WaveIndex++;
}

void LuciusActor::Finish(float cooldown)
{
	m_Cooldown = cooldown / FurySpeed();
	m_BlowCount++;
	m_State = State::Recover;
	m_StateTime = 0.f;
}

void LuciusActor::ResetMoves()
{
	m_State = State::Walk;
	m_StateTime = 0.f;
	m_Cooldown = 1.f;
	m_SanctuaryCooldown = 0.f;
	m_WitnessCooldown = 0.f;
	m_VerdictFlash = 0.f;
	m_BlowCount = 0;
	m_WavesLeft = 0;
	m_JudgmentFlash = 0.f;
	m_StrikeFlash = 0.f;
	m_BreakPending = false;
}

void LuciusActor::Reward(const ActorContext& ctx)
{
	ctx.status->lightBlessing = true;
	ctx.progress->recognizedByLucius = true;
}
