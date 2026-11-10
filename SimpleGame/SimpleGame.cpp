/*
Copyright 2022 Lee Taek Hee (Tech University of Korea)

This program is free software: you can redistribute it and/or modify
it under the terms of the What The Hell License. Do it plz.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY.
*/

#include "stdafx.h"
#include <iostream>
#include <cctype>
#include "Dependencies\glew.h"
// The window, its context and its input. glew.h has the GL headers already.
#define GLFW_INCLUDE_NONE
#include "Dependencies\GLFW\include\GLFW\glfw3.h"

#include "Renderer.h"
#include "Scene.h"
#include "Hud.h"
#include "PlayerStatus.h"
#include "Profiler.h"
#include "InputMap.h"
#include "Palette.h"
#include "PostProcess.h"
#include "TextRenderer.h"
#include "WorldMapScreen.h"
#include "TemplePanel.h"
#include "QuestBoard.h"
#include "QuestLog.h"
#include "Quests.h"
#include "Monitor.h"
#include "JsonWriter.h"
#include "StatusScreen.h"
#include "Cutscenes.h"
#include "DialogueBox.h"
#include "DialogueLog.h"
#include "TitleScreen.h"
#include "NameEntryScreen.h"
#include "SaveGame.h"
#include "EndingScreen.h"
#include "Growth.h"
#include <string>
#include "Regions.h"
#include "Progress.h"
#include "Models.h"

// The window: this large where the screen has room, shrunk to fit (keeping
// its shape) where it does not. Set once in main, before anything is made.
const int kWindowWantX = 1600;
const int kWindowWantY = 900;
const float kScreenShare = 0.9f; // the most of the screen it may take
int WINDOW_SIZE_X = kWindowWantX;
int WINDOW_SIZE_Y = kWindowWantY;

GLFWwindow* g_Window = NULL;
Renderer* g_Renderer = NULL;
PostProcess* g_PostProcess = NULL;
TextRenderer* g_Text = NULL;
PlayerStatus g_Status;
Progress g_Progress;
Scene g_Scene(g_Progress);
Hud g_Hud;
WorldMapScreen g_WorldMap;
TemplePanel g_TemplePanel;
StatusScreen g_StatusScreen;
QuestBoard g_QuestBoard;
QuestLog g_QuestLog;
// Watching from a browser (F4); off until switched on.
Monitor g_Monitor;
JsonWriter g_MonitorJson;
DialogueBox g_Dialogue;
DialogueLog g_DialogueLog;
TitleScreen g_Title;
NameEntryScreen g_NameEntry;
EndingScreen g_Ending;

// Real seconds since launch, for anything on a menu that breathes or blinks.
float g_MenuTime = 0.f;

// Outside the game proper: the title, naming him, or how it ended.
bool IsInMenu()
{
	return g_Title.IsOpen() || g_NameEntry.IsOpen() || g_Ending.IsOpen();
}

// A screen over the world that holds it still while it is open.
bool IsOverlayOpen()
{
	return IsInMenu() || g_WorldMap.IsOpen() || g_TemplePanel.IsOpen() || g_StatusScreen.IsOpen() || g_Dialogue.IsOpen()
		|| g_DialogueLog.IsOpen() || g_QuestBoard.IsOpen() || g_QuestLog.IsOpen();
}

bool g_MoveUp = false;
bool g_MoveDown = false;
bool g_MoveLeft = false;
bool g_MoveRight = false;
bool g_AttackHeld = false;
bool g_RunHeld = false;
// F, Space and Enter held down, for skipping a cutscene.
bool g_InteractHeld = false;
bool g_SwitchFormHeld = false;
bool g_ConfirmHeld = false;

// What was last written to the save, so an autosave happens only when there
// is something new: another region, or another step in the story.
// The last upgrade said aloud, so each new one is announced once.
int g_SeenUpgrades = 0;

int g_SavedRegion = -1;
int g_SavedMilestones = -1;

// What the newest upgrade brings, across the top.
void AnnounceGrowth()
{
	if (g_Status.upgrades <= g_SeenUpgrades)
	{
		return;
	}
	g_SeenUpgrades = g_Status.upgrades;
	const char* gift = Growth::GiftOf(g_Status.upgrades);
	std::string notice = "강화 " + std::to_string(g_Status.upgrades);
	if (gift != nullptr)
	{
		notice += "  ·  ";
		notice += gift;
	}
	g_Hud.Notify(notice);
}

void MarkSaved()
{
	g_SavedRegion = g_Scene.CurrentRegion();
	g_SavedMilestones = SaveGame::Milestones(g_Progress);
}

void SaveJourney(const char* notice)
{
	if (SaveGame::Write(g_Status, g_Progress, g_Scene.CurrentRegion()))
	{
		MarkSaved();
		g_Hud.Notify(notice);
	}
	else
	{
		g_Hud.Notify("기록하지 못했다");
	}
}

// Saved on its own whenever he reaches another region or the story moves on -
// but never mid-conversation, mid-duel, or fallen.
void AutoSave()
{
	if (IsOverlayOpen() || g_Status.formLocked || g_Status.health <= 0.f || g_Scene.HoldsSave())
	{
		return;
	}
	if (g_Scene.CurrentRegion() == g_SavedRegion && SaveGame::Milestones(g_Progress) == g_SavedMilestones)
	{
		return;
	}
	SaveJourney("자동 기록");
}

void ResetInput()
{
	g_MoveUp = false;
	g_MoveDown = false;
	g_MoveLeft = false;
	g_MoveRight = false;
	g_AttackHeld = false;
	g_InteractHeld = false;
	g_SwitchFormHeld = false;
	g_ConfirmHeld = false;
}

// From the beginning, under the name he chose. Nothing is saved until the
// story first moves on, so quitting at once leaves an old save as it was.
void StartNewGame(const std::string& name)
{
	g_Status = PlayerStatus();
	g_Progress = Progress();
	g_Progress.heroName = name;
	g_DialogueLog.Clear();
	g_Dialogue.Close();
	g_NameEntry.Close();
	g_Title.Close();
	ResetInput();

	g_Scene.NewGame();
	MarkSaved();
	g_SeenUpgrades = g_Status.upgrades;
}

void ContinueGame()
{
	PlayerStatus status;
	Progress progress;
	int region;
	if (!SaveGame::Read(status, progress, region))
	{
		g_Title.Open(SaveGame::Exists(), SaveGame::EndingsSeen());
		g_Hud.Notify("기록을 읽지 못했다");
		return;
	}

	g_Status = status;
	g_Progress = progress;
	g_DialogueLog.Clear();
	g_Dialogue.Close();
	g_Title.Close();
	ResetInput();

	g_Scene.Continue(region);
	MarkSaved();
	g_SeenUpgrades = g_Status.upgrades;
}

// On through the ending, and back to the title at the end of it.
void AdvanceEnding()
{
	g_Ending.Advance();
	if (g_Ending.IsFinished())
	{
		g_Ending.Close();
		g_Title.Open(SaveGame::Exists(), SaveGame::EndingsSeen());
	}
}

void ConfirmTitle()
{
	switch (g_Title.Confirm())
	{
	case TitleScreen::Pick::NewGame:
	{
		g_Title.Close();
		g_NameEntry.Open(SaveGame::Exists());
		break;
	}
	case TitleScreen::Pick::Continue:
	{
		ContinueGame();
		break;
	}
	case TitleScreen::Pick::Quit:
	{
		glfwSetWindowShouldClose(g_Window, GLFW_TRUE);
		break;
	}
	default:
	{
		break;
	}
	}
}

// Everything but a conversation, which only ends by being read through.
void CloseOverlays()
{
	g_WorldMap.Close();
	g_TemplePanel.Close();
	g_StatusScreen.Close();
	g_DialogueLog.Close();
	g_QuestBoard.Close();
	g_QuestLog.Close();
}

// The world map, opened to look or to travel, with where the main road leads
// marked on it.
void OpenWorldMap(bool travel)
{
	int where;
	float col, row;
	g_Scene.MapLocation(where, col, row);
	int goals[2];
	int count = Quests::MainTargets(g_Progress, goals);
	g_WorldMap.SetGoals(goals, count);
	g_WorldMap.Open(where, g_Scene.VisitedRegions(), col, row, travel);
}

// F on the notice board's chosen request: taken up, or reported and paid -
// and whatever is said in thanks, said.
void ConfirmQuest()
{
	std::string notice;
	int script, refresh;
	if (!g_QuestBoard.Confirm(g_Status, g_Progress, notice, script, refresh))
	{
		return;
	}
	g_Hud.Notify(notice);
	g_Scene.RefreshRegion(refresh);
	if (script >= 0)
	{
		g_QuestBoard.Close();
		g_Dialogue.Open(script, g_Progress);
	}
}

// Keys while a screen is open. A conversation takes F, Space and Enter to go
// on and W/S to choose; the log takes W/S to look back; the status screen
// closes on Tab too; any other screen closes on F or Esc.
void OverlayKey(int lowered)
{
	// The ending reads on with F, Space or Enter.
	if (g_Ending.IsOpen())
	{
		if (lowered == InputMap::kInteract || lowered == InputMap::kSwitchForm || lowered == InputMap::kConfirm)
		{
			AdvanceEnding();
		}
		return;
	}

	if (g_Title.IsOpen())
	{
		switch (lowered)
		{
		case InputMap::kMoveUp:
		{
			g_Title.Move(-1);
			break;
		}
		case InputMap::kMoveDown:
		{
			g_Title.Move(1);
			break;
		}
		case InputMap::kInteract:
		case InputMap::kSwitchForm:
		case InputMap::kConfirm:
		{
			ConfirmTitle();
			break;
		}
		case InputMap::kQuit:
		{
			glfwSetWindowShouldClose(g_Window, GLFW_TRUE);
			break;
		}
		}
		return;
	}

	if (g_Dialogue.IsOpen())
	{
		switch (lowered)
		{
		case InputMap::kInteract:
		case InputMap::kSwitchForm:
		case InputMap::kConfirm:
		{
			g_Dialogue.Advance(g_Progress, g_DialogueLog);
			break;
		}
		case InputMap::kMoveUp:
		{
			g_Dialogue.MoveChoice(-1);
			break;
		}
		case InputMap::kMoveDown:
		{
			g_Dialogue.MoveChoice(1);
			break;
		}
		}
		return;
	}

	if (g_DialogueLog.IsOpen())
	{
		switch (lowered)
		{
		case InputMap::kMoveUp:
		{
			g_DialogueLog.Scroll(1);
			break;
		}
		case InputMap::kMoveDown:
		{
			g_DialogueLog.Scroll(-1);
			break;
		}
		case InputMap::kDialogueLog:
		case InputMap::kInteract:
		case InputMap::kQuit:
		{
			g_DialogueLog.Close();
			break;
		}
		}
		return;
	}

	if (g_StatusScreen.IsOpen() && lowered == InputMap::kStatus)
	{
		g_StatusScreen.Close();
		return;
	}

	// The board takes F to take up or report, and W/S to choose; only Esc
	// closes it.
	if (g_QuestBoard.IsOpen())
	{
		switch (lowered)
		{
		case InputMap::kMoveUp:
		{
			g_QuestBoard.Move(-1);
			break;
		}
		case InputMap::kMoveDown:
		{
			g_QuestBoard.Move(1);
			break;
		}
		case InputMap::kInteract:
		case InputMap::kConfirm:
		{
			ConfirmQuest();
			break;
		}
		case InputMap::kQuit:
		{
			g_QuestBoard.Close();
			break;
		}
		}
		return;
	}

	if (g_QuestLog.IsOpen() && lowered == InputMap::kQuestLog)
	{
		g_QuestLog.Close();
		return;
	}

	if (g_WorldMap.IsOpen() && lowered == InputMap::kWorldMap)
	{
		g_WorldMap.Close();
		return;
	}

	if (lowered == InputMap::kInteract || lowered == InputMap::kQuit)
	{
		CloseOverlays();
	}
}

// When the last frame began, in seconds since GLFW started; below zero
// before the first.
double g_LastTime = -1.0;

// Pixels relative to the window center - the same space the player is drawn
// in, since the camera always centers on him.
float g_MouseX = 0.f;
float g_MouseY = 0.f;

// Set by the key callback, consumed by the next frame, so a press is seen
// exactly once however long the key is held.
bool g_SwitchFormPressed = false;
bool g_DodgePressed = false;
bool g_SkillPressed = false;
bool g_SpecialPressed = false;
bool g_LimitPressed = false;
bool g_InteractPressed = false;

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
			g_Ending.Open(ending, firstTime);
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

void UpdateMousePosition(int x, int y)
{
	g_MouseX = (float)x - WINDOW_SIZE_X / 2.f;
	g_MouseY = WINDOW_SIZE_Y / 2.f - (float)y;
}

void MouseInput(int button, int state, int x, int y)
{
	UpdateMousePosition(x, y);

	// With a screen open the mouse belongs to it. In a conversation a click
	// goes on, or takes the choice under it; on the map, a click on a place
	// he can reach sets out for it; anything else is ignored.
	if (IsOverlayOpen())
	{
		if (g_Ending.IsOpen())
		{
			if (button == InputMap::kAttackButton && state == InputMap::kButtonDown)
			{
				AdvanceEnding();
			}
			return;
		}
		if (g_Title.IsOpen())
		{
			if (button == InputMap::kAttackButton && state == InputMap::kButtonDown && g_Title.SelectAt(g_MouseX, g_MouseY))
			{
				ConfirmTitle();
			}
			return;
		}
		if (g_Dialogue.IsOpen())
		{
			if (button == InputMap::kAttackButton && state == InputMap::kButtonDown
				&& (!g_Dialogue.IsChoosing() || g_Dialogue.SelectChoiceAt(g_MouseX, g_MouseY, WINDOW_SIZE_Y)))
			{
				g_Dialogue.Advance(g_Progress, g_DialogueLog);
			}
			return;
		}
		if (!g_WorldMap.IsOpen())
		{
			return;
		}

		if (button == InputMap::kAttackButton && state == InputMap::kButtonDown)
		{
			int region = g_WorldMap.RegionAt(g_MouseX, g_MouseY);
			if (region >= 0)
			{
				g_WorldMap.Close();
				g_Scene.BeginTravel(region);
			}
		}
		return;
	}

	switch (button)
	{
	case InputMap::kAttackButton:
	{
		g_AttackHeld = (state == InputMap::kButtonDown);
		break;
	}
	case InputMap::kDodgeButton:
	{
		if (state == InputMap::kButtonDown)
		{
			g_DodgePressed = true;
		}
		break;
	}
	}
}

void KeyInput(unsigned char key, int x, int y)
{
	// Naming him takes the keys as typed - Shift makes the doubled jamo -
	// and Esc goes back to the title.
	if (g_NameEntry.IsOpen())
	{
		if (key == InputMap::kQuit)
		{
			g_NameEntry.Close();
			g_Title.Open(SaveGame::Exists(), SaveGame::EndingsSeen());
		}
		else if (g_NameEntry.Key(key))
		{
			StartNewGame(g_NameEntry.Name());
		}
		return;
	}

	// With a screen open, nothing reaches the game.
	if (IsOverlayOpen())
	{
		OverlayKey(tolower(key));
		return;
	}

	switch (tolower(key))
	{
	case InputMap::kMoveUp:
	{
		g_MoveUp = true;
		break;
	}
	case InputMap::kMoveDown:
	{
		g_MoveDown = true;
		break;
	}
	case InputMap::kMoveLeft:
	{
		g_MoveLeft = true;
		break;
	}
	case InputMap::kMoveRight:
	{
		g_MoveRight = true;
		break;
	}
	case InputMap::kSwitchForm:
	{
		g_SwitchFormPressed = true;
		g_SwitchFormHeld = true;
		break;
	}
	case InputMap::kConfirm:
	{
		g_ConfirmHeld = true;
		break;
	}
	case InputMap::kSkill:
	{
		g_SkillPressed = true;
		break;
	}
	case InputMap::kInteract:
	{
		g_InteractPressed = true;
		g_InteractHeld = true;
		break;
	}
	case InputMap::kSpecial:
	{
		g_SpecialPressed = true;
		break;
	}
	case InputMap::kLimit:
	{
		g_LimitPressed = true;
		break;
	}
	case InputMap::kDebugLimit:
	{
		g_Status.limit = Tuning::Limit::kMax;
		g_Hud.Notify("필살기 게이지 가득");
		break;
	}
	case InputMap::kDebugDamage:
	{
		g_Status.TryDamage(12.f);
		break;
	}
	// One kill's worth - a dying monster scatters five motes of one each.
	case InputMap::kDebugAddLight:
	{
		g_Status.AddLight(5.f);
		break;
	}
	case InputMap::kDebugAddDark:
	{
		g_Status.AddDark(5.f);
		break;
	}
	case InputMap::kDebugToLumen:
	{
		g_Scene.BeginTravel(Regions::LumenCastle);
		break;
	}
	case InputMap::kDebugToTenebrae:
	{
		g_Scene.BeginTravel(Regions::TenebraeCastle);
		break;
	}
	case InputMap::kDebugEscapeGod:
	{
		bool& escaped = g_Progress.story[Story::EscapedGodInfluence];
		escaped = !escaped;
		g_Hud.Notify(escaped ? "신의 영향 이탈 켬" : "신의 영향 이탈 끔");
		break;
	}
	case InputMap::kDebugOpenWorld:
	{
		for (int i = 0; i < Regions::Count; i++)
		{
			g_Progress.visited[i] = true;
		}
		g_Progress.recognizedByLucius = true;
		g_Progress.recognizedByNoctis = true;
		g_Status.lightBlessing = true;
		g_Status.darkBlessing = true;
		g_Hud.Notify("모든 지역 개방 · 두 왕 인정");
		break;
	}
	case InputMap::kDebugAddBoth:
	{
		g_Status.AddLight(50.f);
		g_Status.AddDark(50.f);
		g_Hud.Notify("빛 +50 · 어둠 +50");
		break;
	}
	case InputMap::kDebugAsh:
	{
		// As if he had taken up the gray - only the gray - or never had.
		g_Status.ashUnlocked = !g_Status.ashUnlocked;
		g_Status.form = g_Status.ashUnlocked ? Form::Ash : Form::Light;
		if (!g_Status.ashUnlocked)
		{
			g_Progress.story[Story::AcceptAsh] = false;
		}
		g_Hud.Notify(g_Status.ashUnlocked ? "잿빛 수락 켬 (잿빛폼만)" : "잿빛 수락 끔");
		break;
	}
	case InputMap::kDebugToRealm:
	{
		g_Progress.Set(Story::AcceptAsh);
		g_Status.ashUnlocked = true;
		g_Status.form = Form::Ash;
		g_Scene.BeginTravel(Regions::Realm);
		break;
	}
	case InputMap::kDialogueLog:
	{
		g_DialogueLog.Open();
		g_AttackHeld = false;
		break;
	}
	case InputMap::kWorldMap:
	{
		// Only to look: travelling is for the waystones. Not while a
		// cutscene has the screen.
		if (!g_Scene.IsInCutscene())
		{
			OpenWorldMap(false);
			g_AttackHeld = false;
		}
		break;
	}
	case InputMap::kQuestLog:
	{
		if (!g_Scene.IsInCutscene())
		{
			g_QuestLog.Open();
			g_AttackHeld = false;
		}
		break;
	}
	case InputMap::kStatus:
	{
		// Not in the middle of a duel - that is no time to stop and look.
		if (!g_Status.formLocked)
		{
			g_StatusScreen.Open();
			g_AttackHeld = false;
		}
		break;
	}
	case InputMap::kQuit:
	{
		glfwSetWindowShouldClose(g_Window, GLFW_TRUE);
		break;
	}
	}
}

void KeyInputUp(unsigned char key, int x, int y)
{
	switch (tolower(key))
	{
	case InputMap::kMoveUp:
	{
		g_MoveUp = false;
		break;
	}
	case InputMap::kMoveDown:
	{
		g_MoveDown = false;
		break;
	}
	case InputMap::kMoveLeft:
	{
		g_MoveLeft = false;
		break;
	}
	case InputMap::kMoveRight:
	{
		g_MoveRight = false;
		break;
	}
	case InputMap::kInteract:
	{
		g_InteractHeld = false;
		break;
	}
	case InputMap::kSwitchForm:
	{
		g_SwitchFormHeld = false;
		break;
	}
	case InputMap::kConfirm:
	{
		g_ConfirmHeld = false;
		break;
	}
	}
}

void SpecialKeyInput(int key, int x, int y)
{
	// The arrows stand in for W and S on a screen that takes them.
	if (IsOverlayOpen())
	{
		if (key == InputMap::kMenuUp)
		{
			OverlayKey(InputMap::kMoveUp);
		}
		else if (key == InputMap::kMenuDown)
		{
			OverlayKey(InputMap::kMoveDown);
		}
	}

	switch (key)
	{
	case InputMap::kTogglePostProcess:
	{
		g_PostProcess->SetEnabled(!g_PostProcess->IsEnabled());
		g_Hud.Notify(g_PostProcess->IsEnabled() ? "후처리 켬" : "후처리 끔");
		break;
	}
	case InputMap::kToggleOutline:
	{
		g_PostProcess->SetOutlineEnabled(!g_PostProcess->IsOutlineEnabled());
		g_Hud.Notify(g_PostProcess->IsOutlineEnabled() ? "외곽선 켬" : "외곽선 끔");
		break;
	}
	case InputMap::kToggleEffects:
	{
		g_Scene.SetEffectsEnabled(!g_Scene.AreEffectsEnabled());
		g_Hud.Notify(g_Scene.AreEffectsEnabled() ? "타격 효과 켬" : "타격 효과 끔");
		break;
	}
	case InputMap::kToggleMonitor:
	{
		if (g_Monitor.IsRunning())
		{
			g_Monitor.Stop();
			g_Hud.Notify("모니터링 끔");
		}
		else if (g_Monitor.Start(Tuning::Monitor::kPort))
		{
			g_Hud.Notify("모니터링 켬  ·  http://127.0.0.1:" + std::to_string(Tuning::Monitor::kPort));
		}
		else
		{
			g_Hud.Notify("모니터링을 켜지 못했다");
		}
		break;
	}
	case InputMap::kDebugCutscene:
	{
		if (!IsOverlayOpen())
		{
			g_Scene.PlayCutscene(Cutscenes::Test);
			ResetInput();
		}
		break;
	}
	case InputMap::kRunKeyLeft:
	case InputMap::kRunKeyRight:
	{
		g_RunHeld = true;
		break;
	}
	}
}

void SpecialKeyInputUp(int key, int x, int y)
{
	switch (key)
	{
	case InputMap::kRunKeyLeft:
	case InputMap::kRunKeyRight:
	{
		g_RunHeld = false;
		break;
	}
	}
}

// The keys that type a mark or a control code, and what they type.
struct TypedKeyEntry
{
	int key;
	int typed;
};
const TypedKeyEntry kTypedKeys[] =
{
	{ GLFW_KEY_SPACE, ' ' },
	{ GLFW_KEY_ESCAPE, 27 },
	{ GLFW_KEY_TAB, 9 },
	{ GLFW_KEY_ENTER, 13 },
	{ GLFW_KEY_KP_ENTER, 13 },
	{ GLFW_KEY_BACKSPACE, 8 },
	{ GLFW_KEY_DELETE, 127 },
	{ GLFW_KEY_MINUS, '-' },
	{ GLFW_KEY_EQUAL, '=' },
	{ GLFW_KEY_COMMA, ',' },
	{ GLFW_KEY_PERIOD, '.' },
	{ GLFW_KEY_SLASH, '/' },
	{ GLFW_KEY_SEMICOLON, ';' },
	{ GLFW_KEY_APOSTROPHE, '\'' },
	{ GLFW_KEY_LEFT_BRACKET, '[' },
	{ GLFW_KEY_RIGHT_BRACKET, ']' },
	{ GLFW_KEY_BACKSLASH, '\\' },
	{ GLFW_KEY_GRAVE_ACCENT, '`' },
};

// What a key types, as the game reads it: a letter as typed - Shift makes
// it a capital, as naming him needs for the doubled jamo - a digit or a
// mark, or one of the few control keys as its ASCII code. Keys go by their
// place on the board, whatever the system's layout, as GLUT gave them
// without the input method. -1 for a key that types nothing (it goes to
// SpecialKeyInput as GLFW's own code).
int TypedKey(int key, int mods)
{
	if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z)
	{
		bool capital = (mods & GLFW_MOD_SHIFT) != 0;
		return (capital ? 'A' : 'a') + (key - GLFW_KEY_A);
	}
	if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9)
	{
		return '0' + (key - GLFW_KEY_0);
	}
	if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9)
	{
		return '0' + (key - GLFW_KEY_KP_0);
	}
	for (size_t i = 0; i < sizeof(kTypedKeys) / sizeof(kTypedKeys[0]); i++)
	{
		if (kTypedKeys[i].key == key)
		{
			return kTypedKeys[i].typed;
		}
	}
	return -1;
}

// GLFW's callbacks, handing everything to the handlers above in the form
// they were written for.
void OnKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	// Held keys are tracked by their down/up pair; repeats would only re-fire
	// single-press actions like the form switch.
	if (action == GLFW_REPEAT)
	{
		return;
	}
	double cursorX, cursorY;
	glfwGetCursorPos(window, &cursorX, &cursorY);
	int x = (int)cursorX;
	int y = (int)cursorY;

	int typed = TypedKey(key, mods);
	if (typed >= 0)
	{
		if (action == GLFW_PRESS)
		{
			KeyInput((unsigned char)typed, x, y);
		}
		else
		{
			KeyInputUp((unsigned char)typed, x, y);
		}
		return;
	}
	if (action == GLFW_PRESS)
	{
		SpecialKeyInput(key, x, y);
	}
	else
	{
		SpecialKeyInputUp(key, x, y);
	}
}

void OnMouseButton(GLFWwindow* window, int button, int action, int mods)
{
	double cursorX, cursorY;
	glfwGetCursorPos(window, &cursorX, &cursorY);
	MouseInput(button, action, (int)cursorX, (int)cursorY);
}

void OnCursorMove(GLFWwindow* window, double x, double y)
{
	UpdateMousePosition((int)x, (int)y);
}

void OnGlfwError(int code, const char* description)
{
	std::cout << "GLFW error " << code << ": " << description << "\n";
}

int main(int argc, char **argv)
{
	glfwSetErrorCallback(OnGlfwError);
	if (!glfwInit())
	{
		std::cout << "GLFW could not be initialized\n";
		return 1;
	}

	// The window GLUT made: double buffered RGBA with a depth buffer, a
	// compatibility context of whatever version the driver has, and a size
	// that stays as it is.
	glfwWindowHint(GLFW_RED_BITS, 8);
	glfwWindowHint(GLFW_GREEN_BITS, 8);
	glfwWindowHint(GLFW_BLUE_BITS, 8);
	glfwWindowHint(GLFW_ALPHA_BITS, 8);
	glfwWindowHint(GLFW_DEPTH_BITS, 24);
	glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

	GLFWmonitor* monitor = glfwGetPrimaryMonitor();
	const GLFWvidmode* mode = (monitor != NULL) ? glfwGetVideoMode(monitor) : NULL;
	int screenX = (mode != NULL) ? mode->width : 0;
	int screenY = (mode != NULL) ? mode->height : 0;
	if (screenX > 0 && screenY > 0)
	{
		float fit = 1.f;
		if (screenX * kScreenShare < kWindowWantX * fit)
		{
			fit = screenX * kScreenShare / kWindowWantX;
		}
		if (screenY * kScreenShare < kWindowWantY * fit)
		{
			fit = screenY * kScreenShare / kWindowWantY;
		}
		// Even sizes, so the centre falls on a whole pixel.
		WINDOW_SIZE_X = (int)(kWindowWantX * fit) / 2 * 2;
		WINDOW_SIZE_Y = (int)(kWindowWantY * fit) / 2 * 2;
	}
	g_Window = glfwCreateWindow(WINDOW_SIZE_X, WINDOW_SIZE_Y, "The Darkest Light - Prototype", NULL, NULL);
	if (g_Window == NULL)
	{
		std::cout << "The window could not be created\n";
		glfwTerminate();
		return 1;
	}
	// In the middle of the screen's work area, title bar and all on screen.
	if (monitor != NULL)
	{
		int areaX, areaY, areaW, areaH;
		glfwGetMonitorWorkarea(monitor, &areaX, &areaY, &areaW, &areaH);
		glfwSetWindowPos(g_Window, areaX + (areaW - WINDOW_SIZE_X) / 2, areaY + (areaH - WINDOW_SIZE_Y) / 2);
	}
	glfwMakeContextCurrent(g_Window);
	// One frame per refresh, as the driver did by default under GLUT.
	glfwSwapInterval(1);

	// Everything is laid out for the window's own pixels.
	int framebufferX, framebufferY;
	glfwGetFramebufferSize(g_Window, &framebufferX, &framebufferY);
	if (framebufferX != WINDOW_SIZE_X || framebufferY != WINDOW_SIZE_Y)
	{
		std::cout << "Framebuffer " << framebufferX << "x" << framebufferY << " differs from the window "
			<< WINDOW_SIZE_X << "x" << WINDOW_SIZE_Y << "\n";
	}

	glewInit();
	// Instanced drawing (glDrawArraysInstanced, glVertexAttribDivisor) is core
	// in 3.3, which the #version 330 shaders already require anyway.
	if (glewIsSupported("GL_VERSION_3_3"))
	{
		std::cout << "OpenGL 3.3 available\n";
	}
	else
	{
		std::cout << "OpenGL 3.3 not supported - instanced rendering will not work\n";
	}

	// The models first: the renderer sets up their drawing only if they are in.
	Models::Load();
	g_Renderer = new Renderer(WINDOW_SIZE_X, WINDOW_SIZE_Y);
	if (!g_Renderer->IsInitialized())
	{
		std::cout << "Renderer could not be initialized..\n";
	}

	g_PostProcess = new PostProcess();
	g_PostProcess->Initialize(WINDOW_SIZE_X, WINDOW_SIZE_Y);

	g_Text = new TextRenderer();
	g_Text->Initialize(WINDOW_SIZE_X, WINDOW_SIZE_Y);

	g_Scene.SetViewport(WINDOW_SIZE_X, WINDOW_SIZE_Y);
	// The hidden village, behind the title.
	g_Scene.NewGame();
	g_Title.Open(SaveGame::Exists(), SaveGame::EndingsSeen());

	std::cout << "WASD: move   Shift: run   Left click: attack   Right click: dodge   Space: switch form   E/Q: skills   C: take damage   1/2: +light/+dark   F1: post-processing   F2: outlines   F3: hit effects   Esc: quit\n";

	glfwSetKeyCallback(g_Window, OnKey);
	glfwSetMouseButtonCallback(g_Window, OnMouseButton);
	glfwSetCursorPosCallback(g_Window, OnCursorMove);

	// As GLUT's idle loop did: take in what happened, then a whole frame -
	// update and draw - and on again until the window is closed or he quits.
	while (!glfwWindowShouldClose(g_Window))
	{
		glfwPollEvents();
		Idle();
	}

	delete g_Text;
	delete g_PostProcess;
	delete g_Renderer;
	Models::Unload();

	glfwDestroyWindow(g_Window);
	glfwTerminate();
	return 0;
}
