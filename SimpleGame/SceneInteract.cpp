

#include "stdafx.h"
#include "SceneInternal.h"

// What F does where he stands, travel, and the fades that cover it and death.

namespace
{
	// Out of a castle, he is set down this far before its door.
	const float kDoorOutside = 1.5f;
}

void Scene::UseDoor()
{
	if (m_DoorTarget < 0)
	{
		return;
	}
	int target = m_DoorTarget;
	BeginTravel(target);
	m_DoorTravel = (m_Fade == Fade::Travel);
}

Scene::Interaction Scene::AvailableInteraction() const
{
	if (m_Fade != Fade::None || m_Cutscene.IsPlaying())
	{
		return Interaction::None;
	}
	// In a duel there is nothing to do but fight it - and no leaving it by
	// the waystone with his form still held.
	if (m_King != nullptr && m_King->IsDueling())
	{
		return Interaction::None;
	}
	if (m_AtKing)
	{
		return Interaction::Duel;
	}
	if (m_AtBoard)
	{
		return Interaction::Board;
	}
	if (m_AtKingToTalk || m_Listener != nullptr)
	{
		return Interaction::Talk;
	}
	if (m_DoorTarget >= 0)
	{
		return Interaction::Door;
	}
	if (m_AtAltar)
	{
		return Interaction::Temple;
	}
	// Not while the hidden village still needs him.
	if (m_AtWaystone && !m_Prologue.HoldsWaystone())
	{
		return Interaction::WorldMap;
	}
	return Interaction::None;
}

void Scene::UseTemple(PlayerStatus& status)
{
	status.Heal(status.maxHealth);
	m_Progress.respawnRegion = m_Region;
	m_Progress.respawnAtAltar = true;
	// Rested, the world fills again: everything near is set out afresh.
	RefillAll();
	UpdatePlaces();
}

bool Scene::PairRisen() const
{
	if (!Regions::IsCastle(m_Region))
	{
		return false;
	}
	return m_Progress.Has(m_Region == Regions::LumenCastle ? Story::LightPairRisen : Story::DarkPairRisen);
}

bool Scene::PairBroken() const
{
	if (!Regions::IsCastle(m_Region))
	{
		return false;
	}
	return m_Progress.Has(m_Region == Regions::LumenCastle ? Story::LightPairBroken : Story::DarkPairBroken);
}

bool Scene::AskedKing() const
{
	if (m_King == nullptr)
	{
		return false;
	}
	return m_Progress.Has((m_King->Power() == Form::Light) ? Story::AskedLucius : Story::AskedNoctis);
}

int Scene::TalkScript() const
{
	if (m_AtKingToTalk)
	{
		return m_King->Conversation();
	}
	return (m_Listener != nullptr) ? m_Listener->Conversation() : -1;
}

void Scene::BeginDuel(PlayerStatus& status)
{
	if (m_King == nullptr || !m_King->CanChallenge())
	{
		return;
	}

	m_Player->SettleForm(status, m_King->Power());
	m_King->BeginDuel(status);
}

bool Scene::IsNear(float col, float row, float reach) const
{
	float playerCol, playerRow;
	WorldGrid::InverseIso(m_Player->WorldX(), m_Player->WorldY(), playerCol, playerRow);
	float dc = playerCol - col;
	float dr = playerRow - row;
	return dc * dc + dr * dr <= reach * reach;
}

void Scene::BeginTravel(int region)
{
	if (m_Fade != Fade::None || m_Cutscene.IsPlaying())
	{
		return;
	}
	// Not in the middle of a duel - he would leave with his form still held.
	if (m_King != nullptr && m_King->IsDueling())
	{
		return;
	}

	m_Fade = Fade::Travel;
	m_FadeElapsed = 0.f;
	m_TravelTarget = region;
}

void Scene::FadeTimes(float& fadeOut, float& hold, float& fadeIn) const
{
	if (m_Fade == Fade::Travel)
	{
		fadeOut = Tuning::Travel::kFadeOut;
		hold = Tuning::Travel::kHold;
		fadeIn = Tuning::Travel::kFadeIn;
		return;
	}

	fadeOut = Tuning::Death::kFadeOut;
	hold = Tuning::Death::kHold;
	fadeIn = Tuning::Death::kFadeIn;
}

void Scene::UpdateFade(float deltaTime, PlayerStatus& status)
{
	if (m_BannerTimer > 0.f)
	{
		m_BannerTimer -= deltaTime;
	}

	if (m_Fade == Fade::None)
	{
		// Falling in a duel is not dying; the king sees to it.
		bool dueling = (m_King != nullptr && m_King->IsDueling());
		if (status.health <= 0.f && !dueling)
		{
			m_Fade = Fade::Death;
			m_FadeElapsed = 0.f;
			m_DeathByGray = fabsf(status.BalanceRatio()) > 1.f;
		}
		return;
	}

	float fadeOut, hold, fadeIn;
	FadeTimes(fadeOut, hold, fadeIn);

	float before = m_FadeElapsed;
	m_FadeElapsed += deltaTime;

	// Whatever changes happens on the frame the screen goes fully dark, so the
	// jump is never seen.
	if (before < fadeOut && m_FadeElapsed >= fadeOut)
	{
		if (m_Fade == Fade::Death)
		{
			// In the god's place there is no going back: he rises at its
			// edge, and it begins again. Fallen to a boss on its board, he
			// gets up at its threshold, and it waits for him afresh.
			// Otherwise he rises at the last temple he rested at, wherever
			// that is.
			int boss = AwakeBossRegion();
			if (Regions::IsOffMap(m_Region))
			{
				EnterRegion(m_Region);
			}
			else if (boss >= 0)
			{
				Deactivate(boss);
				if (m_Arenas[boss] != nullptr)
				{
					m_Arenas[boss]->SetSealed(false);
				}
				float col, row, x, y;
				Bosses::Threshold(boss, col, row);
				WorldGrid::IsoPosition(col, row, x, y);
				m_Player->Respawn(x, y);
			}
			else
			{
				float x, y;
				RestPoint(m_Progress.respawnRegion, x, y);
				m_Player->Respawn(x, y);
			}
			status.Revive();
		}
		else
		{
			EnterRegion(m_TravelTarget);
			// Out of a castle: set down before its door, not at the waystone.
			if (m_DoorTravel && !Regions::IsOffMap(m_TravelTarget))
			{
				const Settlement::Layout& capital = m_Settlements[m_TravelTarget];
				float x, y;
				WorldGrid::IsoPosition(capital.doorCol, capital.doorRow + kDoorOutside, x, y);
				m_Player->Respawn(x, y);
				m_CamX = x;
				m_CamY = y;
			}
			m_DoorTravel = false;
		}
	}

	if (m_FadeElapsed >= fadeOut + hold + fadeIn)
	{
		m_Fade = Fade::None;
	}
}
