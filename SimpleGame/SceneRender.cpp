

#include "stdafx.h"
#include "SceneInternal.h"

// Drawing the world and the words laid over it.

namespace
{
	// The window height the regions' light and fog distances were set for;
	// a taller window stretches them to match, so the larger view is seen
	// rather than fogged over.
	const float kAtmosphereWindowY = 640.f;
	// A gray veil over the world: faint while he is warned, heavier and
	// breathing once the gray is eating him.
	const float kAshTintWarning = 0.07f;
	const float kAshTintEroding = 0.10f;
	const float kAshTintPulseRate = 6.f;
	const float kBannerFade = 0.8f;
	const float kBannerDrop = 120.f; // below the top of the window
	// A king's words, under the banner, and what is written under them.
	const float kRemarkDrop = 175.f;
	const float kRemarkSpacing = 30.f;
	const char* const kTitlePrefix = "이명  ·  ";
	const float kGoalDrop = 26.f;
	const float kGoalLabelRise = 20.f;
}

float Scene::FadeAlpha() const
{
	if (m_Fade == Fade::None)
	{
		return 0.f;
	}

	float fadeOut, hold, fadeIn;
	FadeTimes(fadeOut, hold, fadeIn);

	if (m_FadeElapsed < fadeOut)
	{
		return m_FadeElapsed / fadeOut;
	}
	if (m_FadeElapsed > fadeOut + hold)
	{
		return 1.f - (m_FadeElapsed - fadeOut - hold) / fadeIn;
	}
	return 1.f;
}

void Scene::DrawFade(Renderer* renderer) const
{
	if (m_Fade == Fade::None)
	{
		return;
	}

	// The same dark the world already dissolves into at its edges, so dying
	// reads as the dark closing in rather than a screen going black.
	Palette::Color fog = CurrentAtmosphere().fog;
	renderer->DrawSolidRect(0.f, 0.f, (float)m_WindowSizeX, (float)m_WindowSizeY,
		fog.r, fog.g, fog.b, FadeAlpha());
}

void Scene::RenderText(TextRenderer* text) const
{
	// A cutscene has the screen to itself: its caption and nothing else.
	if (m_Cutscene.IsPlaying())
	{
		m_Cutscene.RenderText(text, m_WindowSizeX, m_WindowSizeY);
		return;
	}

	float top = m_WindowSizeY / 2.f;
	float bottom = -m_WindowSizeY / 2.f;

	if (m_BannerTimer > 0.f)
	{
		float alpha = (m_BannerTimer < kBannerFade) ? m_BannerTimer / kBannerFade : 1.f;
		text->Draw(TextRenderer::Face::Title, Regions::Get(m_Region).name, 0.f, top - kBannerDrop,
			Palette::kUiBone, alpha, TextRenderer::Align::Center);
	}

	Interaction interaction = AvailableInteraction();
	if (interaction != Interaction::None)
	{
		const char* prompt = "F  월드맵";
		if (interaction == Interaction::Temple)
		{
			prompt = "F  신전";
		}
		else if (interaction == Interaction::Duel)
		{
			prompt = "F  결투";
		}
		else if (interaction == Interaction::Talk)
		{
			bool reading = !m_AtKingToTalk && m_Listener != nullptr && m_Listener->IsReadable();
			prompt = reading ? "F  읽기" : "F  대화";
		}
		else if (interaction == Interaction::Board)
		{
			prompt = "F  게시판";
		}
		else if (interaction == Interaction::Door)
		{
			prompt = Regions::IsCastle(m_Region) ? "F  나가기" : "F  성으로";
		}
		text->Draw(TextRenderer::Face::Body, prompt, 0.f, bottom + 44.f,
			Palette::kUiBone, 0.9f, TextRenderer::Align::Center);
	}

	int raiders = m_Prologue.RaidersLeft();
	int besiegers = m_Events.RescueLeft();
	if (m_Fade == Fade::None && (raiders > 0 || besiegers > 0))
	{
		std::string goal = (raiders > 0)
			? "잿빛의 존재들을 물리쳐라  ·  남은 수 " + std::to_string(raiders)
			: "잿빛에 둘러싸인 이를 구하라  ·  남은 수 " + std::to_string(besiegers);
		text->Draw(TextRenderer::Face::Body, goal.c_str(), 0.f, top - kRemarkDrop, Palette::kUiBone, 0.9f,
			TextRenderer::Align::Center);
	}

	if (m_King != nullptr && m_King->Remark() != nullptr)
	{
		float alpha = m_King->RemarkAlpha();
		float lineY = top - kRemarkDrop;
		text->Draw(TextRenderer::Face::Body, m_King->Remark(), 0.f, lineY, Palette::kUiBone, alpha, TextRenderer::Align::Center);
		if (m_King->Aside() != nullptr)
		{
			lineY -= kRemarkSpacing;
			text->Draw(TextRenderer::Face::Body, m_King->Aside(), 0.f, lineY, Palette::kUiNotch, alpha, TextRenderer::Align::Center);
		}
		// Each king that yields gives him a name of its own.
		if (m_King->HasYielded())
		{
			lineY -= kRemarkSpacing;
			const char* title = (m_Region == Regions::LumenCastle) ? Titles::kDarkestLight : Titles::kBrightestDark;
			std::string line = std::string(kTitlePrefix) + title;
			text->Draw(TextRenderer::Face::Body, line.c_str(), 0.f, lineY, Palette::kUiBone, alpha, TextRenderer::Align::Center);
		}
	}

	// The main road's next step, under the minimap.
	const char* goal = Quests::MainGoal(m_Progress);
	if (goal != nullptr && m_Fade == Fade::None)
	{
		float right = m_WindowSizeX / 2.f - kMinimapMargin;
		float lineY = top - kMinimapMargin - kMinimapSize - kMinimapBorder * 2.f - kGoalDrop;
		text->Draw(TextRenderer::Face::Small, "목표", right, lineY + kGoalLabelRise, Palette::kMapGoal, 0.9f,
			TextRenderer::Align::Right);
		text->Draw(TextRenderer::Face::Body, goal, right, lineY, Palette::kUiBone, 0.9f, TextRenderer::Align::Right);
	}

	if (m_Fade == Fade::Death)
	{
		// Taken by the gray, he is told so - and in its colour.
		const char* line = m_DeathByGray ? "잿빛에 삼켜졌다" : "쓰러졌다";
		const Palette::Color& color = m_DeathByGray ? Palette::kAsh : Palette::kUiBone;
		text->Draw(TextRenderer::Face::Title, line, 0.f, 0.f, color, FadeAlpha(), TextRenderer::Align::Center);
	}
}

void Scene::DrawErosionTint(Renderer* renderer, const PlayerStatus& status) const
{
	float alpha = status.WarningLevel() * kAshTintWarning;
	if (status.IsEroding())
	{
		alpha += kAshTintEroding * (0.75f + 0.25f * sinf(status.erosionTime * kAshTintPulseRate));
	}

	if (alpha <= 0.f)
	{
		return;
	}

	renderer->DrawSolidRect(0.f, 0.f, (float)m_WindowSizeX, (float)m_WindowSizeY,
		Palette::kAshVeil.r, Palette::kAshVeil.g, Palette::kAshVeil.b, alpha);
}

void Scene::Render(Renderer* renderer, PlayerStatus& status)
{
	ActorContext ctx = MakeContext(0.f, status);

	// collect: actors deciding what is visible and pushing quads. This is the
	// per-frame terrain walk - it is meant to be cheap, and this is where to
	// look if it ever is not.
	{
		ProfileScope scope("collect");
		m_DrawList.Clear();
		// A small pool of ground around him at full value, then a long fall-off
		// into the region's own dark - the same the window clears to - so the
		// world dissolves instead of ending at a visible edge.
		Regions::Atmosphere mood = CurrentAtmosphere();
		float reach = m_WindowSizeY / kAtmosphereWindowY;
		m_DrawList.SetAtmosphere(mood.lightRadius * reach, mood.fogStart * reach, mood.fogEnd * reach,
			mood.fog.r, mood.fog.g, mood.fog.b);
		m_Graph.Draw(m_DrawList, ctx);
	}

	{
		ProfileScope scope("sort");
		m_DrawList.Sort();
	}

	{
		ProfileScope scope("submit");
		renderer->SetWorldZoom(m_Zoom);
		m_DrawList.Submit(renderer);
		renderer->SetWorldZoom(1.f);
	}

	// Over the world only; the HUD drawn after it stays readable, so the
	// health bar can be seen refilling.
	DrawErosionTint(renderer, status);
	DrawFade(renderer);
	m_Cutscene.Render(renderer, m_WindowSizeX, m_WindowSizeY);

	Profiler::Get().SetGauge("world_quads", (int)m_DrawList.Count());
}
