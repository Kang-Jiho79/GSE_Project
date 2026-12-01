/*
Copyright 2022 Lee Taek Hee (Tech University of Korea)

This program is free software: you can redistribute it and/or modify
it under the terms of the What The Hell License. Do it plz.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY.
*/

#include "stdafx.h"
#include "GameState.h"
#include "Models.h"
#include "NpcLooks.h"
#include "HeroModel.h"
#include "MonsterRig.h"
#include "BossRig.h"
#include "GodModel.h"

const float kScreenShare = 0.9f; // the most of the screen the window may take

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
	// The people put together from its pieces: before the renderer reads the buffer.
	NpcLooks::Build();
	HeroModel::Build();
	MonsterRig::Build();
	BossRig::Build();
	GodModel::Build();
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
