#include "stdafx.h"
#include "EndingScreen.h"
#include "Renderer.h"
#include "TextRenderer.h"
#include "Dialogue.h"
#include "Progress.h"
#include "Story.h"
#include "Titles.h"
#include "Palette.h"
#include <cmath>

namespace
{
	const float kFadeIn = 1.2f;

	struct Mood
	{
		const Palette::Color* back;
		const Palette::Color* name;
	};

	// In the order of Dialogue::EndingId.
	const Mood kMoods[Dialogue::EndingCount] =
	{
		{ &Palette::kEndingSaviorBack, &Palette::kEndingSaviorName },
		{ &Palette::kEndingAshBack, &Palette::kEndingAshName },
		{ &Palette::kEndingSchemeBack, &Palette::kEndingSchemeName },
		{ &Palette::kEndingTrueDawn, &Palette::kEndingTrueName },
		{ &Palette::kEndingCheckmateBack, &Palette::kEndingCheckmateName },
	};
}

void EndingScreen::Open(int ending, bool firstTime, const Progress& progress)
{
	m_Open = true;
	m_Ending = ending;
	m_FirstTime = firstTime;
	m_Time = 0.f;
	m_Finished = false;

	const char* held[Titles::kMaxHeld];
	int count = Titles::Held(progress, held);
	// Off the board is the name that matters, once he is; otherwise the last
	// one he came by.
	m_Title = std::string("이명  ·  ") + (Titles::IsUnbound(progress) ? Titles::kOffTheBoard : held[count - 1]);

	const char* choice = "잿빛을 거절했다";
	if (ending == Dialogue::Checkmate)
	{
		choice = "선택할 기회가 없었다";
	}
	else if (ending == Dialogue::Ash || ending == Dialogue::True)
	{
		choice = "잿빛을 받아들였다";
	}
	m_Choice = std::string("선택  ·  ") + choice;

	int broken = (progress.Has(Story::LightPairBroken) ? 1 : 0) + (progress.Has(Story::DarkPairBroken) ? 1 : 0);
	m_Pairs = "쓰러뜨린 킹과 퀸  ·  " + std::to_string(broken);
}

void EndingScreen::Close()
{
	m_Open = false;
}

bool EndingScreen::IsOpen() const
{
	return m_Open;
}

bool EndingScreen::IsFinished() const
{
	return m_Finished;
}

void EndingScreen::Update(float deltaTime)
{
	if (m_Open)
	{
		m_Time += deltaTime;
	}
}

void EndingScreen::Advance()
{
	if (!m_Open)
	{
		return;
	}
	if (m_Time < kFadeIn)
	{
		m_Time = kFadeIn;
		return;
	}
	m_Finished = true;
}

void EndingScreen::Render(Renderer* renderer, TextRenderer* text, int windowSizeX, int windowSizeY) const
{
	if (!m_Open)
	{
		return;
	}

	const Palette::Color& back = *kMoods[m_Ending].back;
	renderer->DrawSolidRect(0.f, 0.f, (float)windowSizeX, (float)windowSizeY, back.r, back.g, back.b, 1.f);

	float alpha = (m_Time < kFadeIn) ? m_Time / kFadeIn : 1.f;
	const Dialogue::Ending& ending = Dialogue::GetEnding(m_Ending);
	const Palette::Color& name = *kMoods[m_Ending].name;

	if (m_FirstTime)
	{
		text->Draw(TextRenderer::Face::Small, "새로운 결말", 0.f, 106.f, name, alpha * 0.9f, TextRenderer::Align::Center);
	}
	text->Draw(TextRenderer::Face::Title, ending.name, 0.f, 66.f, name, alpha, TextRenderer::Align::Center);
	text->Draw(TextRenderer::Face::Body, m_Title.c_str(), 0.f, 16.f, Palette::kUiBone, alpha, TextRenderer::Align::Center);
	text->Draw(TextRenderer::Face::Body, m_Choice.c_str(), 0.f, -14.f, Palette::kUiBone, alpha, TextRenderer::Align::Center);
	text->Draw(TextRenderer::Face::Body, m_Pairs.c_str(), 0.f, -44.f, Palette::kUiBone, alpha, TextRenderer::Align::Center);
	text->Draw(TextRenderer::Face::Body, "플레이해 주셔서 감사합니다", 0.f, -104.f, Palette::kUiBone, alpha * 0.7f,
		TextRenderer::Align::Center);

	if (m_Time >= kFadeIn)
	{
		float pulse = 0.4f + 0.3f * sinf(m_Time * 3.f);
		text->Draw(TextRenderer::Face::Small, "F  처음으로", 0.f, -windowSizeY / 2.f + 30.f, Palette::kUiBone, pulse,
			TextRenderer::Align::Center);
	}
}
