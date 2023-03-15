// stdafx.cpp : source file that includes just the standard includes
// farflipper.pch will be the pre-compiled header
// stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

PluginStartupInfo fInfo;
FarStandardFunctions FSF;
HMODULE hInst;
CConfig conf;

struct KeyBarLabel Label[] = {
	{ { VK_F5, SHIFT_PRESSED }, L"", L"" },
	{ { VK_F7, SHIFT_PRESSED }, L"", L"" },
};
struct KeyBarTitles KeyBar = {sizeof(Label), Label};
