/*
Copyright 2022 Lee Taek Hee (Tech University of Korea)

This program is free software: you can redistribute it and/or modify
it under the terms of the What The Hell License. Do it plz.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY.
*/

#include "stdafx.h"
#include "GameState.h"

// Keys and the mouse: what each means with a screen open and without.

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
	case InputMap::kDebugEnding:
	{
		// Nothing is saved or recorded; it ends at the title, and the
		// journey goes on from its last save.
		if (!IsOverlayOpen() && !g_Scene.IsInCutscene())
		{
			static int next = 0;
			g_Scene.StartEnding(next % Dialogue::EndingCount, false);
			next++;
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
