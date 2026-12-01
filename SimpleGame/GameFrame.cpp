/*
Copyright 2022 Lee Taek Hee (Tech University of Korea)

This program is free software: you can redistribute it and/or modify
it under the terms of the What The Hell License. Do it plz.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY.
*/

#include "stdafx.h"
#include "GameState.h"

// One frame: the world and its screens drawn, and the game updated.

namespace
{
	// Whether the ending being told in the world is a new one, for its card.
	bool s_FirstEnding = false;
}

void RenderScene(void)
{
	g_Renderer->ResetCounts();

	// The region sets the dark behind the world and the grade over it.
	Regions::Atmosphere mood = g_Scene.CurrentAtmosphere();
	PostProcess::Grade grade;
	// A cut-in may drain the colour out of everything.
	grade.saturation = mood.saturation * (1.f - g_Scene.Desaturation());
	grade.contrast = mood.contrast;
	grade.tintR = mood.tint.r;
	grade.tintG = mood.tint.g;
	grade.tintB = mood.tint.b;
	g_PostProcess->SetGrade(grade);

	g_PostProcess->BeginScene(mood.fog.r, mood.fog.g, mood.fog.b);
	g_Scene.Render(g_Renderer, g_Status);

	// The world has to reach the GPU before it can be post-processed.
	g_Renderer->EndFrame();
	{
		ProfileScope scope("post");
		g_PostProcess->EndScene();
	}

	// On the menus the village shows behind them, but nothing of the game.
	if (!IsInMenu())
	{
		ProfileScope scope("hud");
		// A cutscene has the screen to itself, but for its own caption.
		bool cinematic = g_Scene.IsInCutscene();
		if (!cinematic)
		{
			g_Hud.Render(g_Renderer, g_Text, g_Status, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_Scene.RenderMinimap(g_Renderer);
			g_Scene.RenderBossBar(g_Renderer, g_Text);
		}
		g_Scene.RenderText(g_Text);

		if (!cinematic)
		{
			g_Text->Draw(TextRenderer::Face::Small,
				"WASD 이동 · Shift 달리기 · 좌클릭 공격 · 우클릭 회피 · Space 폼 전환 · E/Q 스킬 · F 상호작용 · Tab 상태 · J 의뢰 · L 대화 기록",
				0.f, -WINDOW_SIZE_Y / 2.f + 12.f, Palette::kUiBone, 0.6f, TextRenderer::Align::Center);
		}
	}

	// present: the final flushes (the HUD's shapes, then its text on top; the
	// world map, if open, over all of it the same way) plus the buffer swap.
	// With vsync on, the swap will dominate this number.
	{
		ProfileScope scope("present");
		g_Renderer->EndFrame();
		g_Text->Flush();

		if (IsOverlayOpen())
		{
			g_WorldMap.Render(g_Renderer, g_Text, WINDOW_SIZE_X, WINDOW_SIZE_Y, g_MouseX, g_MouseY);
			g_TemplePanel.Render(g_Renderer, g_Text, g_Status, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_StatusScreen.Render(g_Renderer, g_Text, g_Status, g_Progress, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_QuestBoard.Render(g_Renderer, g_Text, g_Progress, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_QuestLog.Render(g_Renderer, g_Text, g_Progress, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_Dialogue.Render(g_Renderer, g_Text, g_Progress, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_DialogueLog.Render(g_Renderer, g_Text, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_Title.Render(g_Renderer, g_Text, WINDOW_SIZE_X, WINDOW_SIZE_Y, g_MenuTime);
			g_NameEntry.Render(g_Renderer, g_Text, WINDOW_SIZE_X, WINDOW_SIZE_Y, g_MenuTime);
			g_Ending.Render(g_Renderer, g_Text, WINDOW_SIZE_X, WINDOW_SIZE_Y);
			g_Renderer->EndFrame();
			g_Text->Flush();
		}

		glfwSwapBuffers(g_Window);
	}
}

void Idle(void)
{
	double now = glfwGetTime();
	float deltaTime = (g_LastTime < 0.0) ? 0.f : (float)(now - g_LastTime);
	g_LastTime = now;
	g_MenuTime += deltaTime;

	InputState input;
	input.moveRight = (g_MoveRight ? 1.f : 0.f) - (g_MoveLeft ? 1.f : 0.f);
	input.moveUp = (g_MoveUp ? 1.f : 0.f) - (g_MoveDown ? 1.f : 0.f);
	input.attack = g_AttackHeld;
	input.run = g_RunHeld;
	input.switchForm = g_SwitchFormPressed;
	input.dodge = g_DodgePressed;
	input.skill = g_SkillPressed;
	input.special = g_SpecialPressed;
	input.aimX = g_MouseX;
	input.aimY = g_MouseY;
	input.skip = g_InteractHeld || g_SwitchFormHeld || g_ConfirmHeld;

	bool interact = g_InteractPressed;

	g_SwitchFormPressed = false;
	g_DodgePressed = false;
	g_SkillPressed = false;
	g_SpecialPressed = false;
	g_InteractPressed = false;
	bool limit = g_LimitPressed;
	g_LimitPressed = false;

	// The world holds still while a screen is open over it.
	if (!IsOverlayOpen())
	{
		// R with the gauge full: the cut-in, and then the special.
		if (limit)
		{
			g_Scene.BeginLimit(g_Status, g_MouseX, g_MouseY);
		}

		g_Scene.Update(input, deltaTime, g_Status);

		// The gray fallen this frame, and anything found or given, counted
		// toward the requests under way.
		std::string tally = Quests::Tally(g_Progress);
		if (!tally.empty())
		{
			g_Hud.Notify(tally);
		}

		// The story has ended.
		int ending = g_Scene.TakeEnding();
		if (ending >= 0)
		{
			bool firstTime = !SaveGame::HasSeenEnding(ending);
			SaveGame::RecordEnding(ending);
			// Told in the world, and its card after.
			s_FirstEnding = firstTime;
			if (!g_Scene.StartEnding(ending, !firstTime))
			{
				g_Ending.Open(ending, firstTime, g_Progress);
			}
			ResetInput();
			interact = false;
		}
		int told = g_Scene.TakeReelEnd();
		if (told >= 0)
		{
			g_Ending.Open(told, s_FirstEnding, g_Progress);
			ResetInput();
			interact = false;
		}

		// The story wants a word.
		int conversation = g_Scene.TakeConversation();
		if (conversation >= 0)
		{
			g_Dialogue.Open(conversation, g_Progress);
			g_AttackHeld = false;
			interact = false;
		}

		if (interact)
		{
			switch (g_Scene.AvailableInteraction())
			{
			case Scene::Interaction::WorldMap:
			{
				OpenWorldMap(true);
				g_AttackHeld = false;
				break;
			}
			case Scene::Interaction::Board:
			{
				g_QuestBoard.Open(g_Scene.CurrentRegion(), g_Progress);
				g_AttackHeld = false;
				break;
			}
			case Scene::Interaction::Temple:
			{
				const Regions::Info& region = Regions::Get(g_Scene.CurrentRegion());
				g_Scene.UseTemple(g_Status);
				SaveJourney("여정을 기록했다");
				g_TemplePanel.Open(region.name, region.style == Regions::Style::Ashen);
				g_AttackHeld = false;
				break;
			}
			case Scene::Interaction::Duel:
			{
				g_Scene.BeginDuel(g_Status);
				break;
			}
			case Scene::Interaction::Door:
			{
				g_Scene.UseDoor();
				break;
			}
			case Scene::Interaction::Talk:
			{
				g_Dialogue.Open(g_Scene.TalkScript(), g_Progress);
				g_AttackHeld = false;
				break;
			}
			default:
			{
				break;
			}
			}
		}
	}
	AnnounceGrowth();
	AutoSave();
	// Whoever is watching gets the world as it stands - even with a screen
	// open over it.
	if (g_Monitor.Poll(deltaTime))
	{
		g_Scene.WriteSnapshot(g_MonitorJson, g_MenuTime, g_Dialogue.IsOpen());
		g_Monitor.Send(g_MonitorJson.Text());
	}
	g_Hud.Tick(deltaTime);
	g_Dialogue.Update(deltaTime);
	g_Ending.Update(deltaTime);

	RenderScene();

	Profiler::Get().AddFrame(deltaTime, g_Renderer->DrawCallCount(), g_Renderer->QuadCount());
}
