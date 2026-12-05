// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once

// Modify the following defines if you have to target a platform prior to the ones specified below.
// Refer to MSDN for the latest info on corresponding values for different platforms.
#ifndef WINVER				// Allow use of features specific to Windows XP or later.
#define WINVER 0x0501		// Change this to the appropriate value to target other versions of Windows.
#endif

#ifndef _WIN32_WINNT		// Allow use of features specific to Windows XP or later.                   
#define _WIN32_WINNT 0x0501	// Change this to the appropriate value to target other versions of Windows.
#endif						

#ifndef _WIN32_WINDOWS		// Allow use of features specific to Windows 98 or later.
#define _WIN32_WINDOWS 0x0410 // Change this to the appropriate value to target Windows Me or later.
#endif

#ifndef _WIN32_IE			// Allow use of features specific to IE 6.0 or later.
#define _WIN32_IE 0x0600	// Change this to the appropriate value to target other versions of IE.
#endif

#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
// Windows Header Files:

#ifdef _WIN32
#include <windows.h>
#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <shellapi.h>
#include <atlbase.h>
#include <atlapp.h>
#define _WTL_USE_CSTRING
#define _ATL_USE_CSTRING_FLOAT
#include <atlmisc.h>
#else
// macOS (far2mac): WinPort's windows.h, far3compat's ATL shim and FAR3 SDK
#include <windows.h>
#define False FALSE // MSVC accepts it in farflipperPlugin.cpp
#include <atlbase.h>
#include <atlmisc.h>
#endif
#include "stuffs/SortedArray.h"

typedef CSimpleMap<CString, CString> strmap;
typedef CSortedArray<CString, CString&> strvec;
typedef CSortedArray<int, int&> simpvec;

//FAR includes
#define _FAR_USE_FARFINDDATA
#ifdef _WIN32
#include "includes\FARUnicode\eplugin.hpp"
#include "includes\FARUnicode\plugin.hpp"
#include "includes\FARUnicode\farcolor.hpp"
#else
#include <plugin.hpp>
// from includes/FARUnicode/eplugin.hpp, whose _stdButton array would be
// defined in every object file
struct InitDialogItem
{
  int Type;
  int X1, Y1, X2, Y2;
  int Focus;
  INT_PTR Selected;
  unsigned int Flags;
  int DefaultButton;
  wchar_t *Data;
};
#include <farcolor.hpp>
#endif

#define _F(x)     L ## x
#define farStr wchar_t
#define lstrlenF lstrlenW
#define lstrcpyF lstrcpyW
#define lstrcatF lstrcatW
#define lstrcmpF lstrcmpW

#ifdef _WIN32
#define _C(x)      (wchar_t*)(LPCTSTR)##x
#else
#define _C(x)      (wchar_t*)(LPCTSTR)(x)
#endif


#include "version.info"

#include "lang.hpp"

#define IS_FLAG( val,flag )       (((val)&(flag))==(flag))
#define SET_FLAG( val,flag )      (val |= (flag))
#define CLR_FLAG( val,flag )      (val &= ~(flag))

#define INFOLINES 1

#include "stuffs/myrtl.h"
#include "stuffs/mystr.h"
#include "stuffs/stuffs.h"
#include "stuffs/FARstuffs.h"
#include "stuffs/Config.h"

#include "stuffs/CStringMap.h"
#include "protobuff.h"
#include "farflipper.h"

extern PluginStartupInfo fInfo;
extern FarStandardFunctions FSF;
extern HMODULE hInst;
extern CConfig conf;

extern struct KeyBarTitles KeyBar;
#include <initguid.h>
// {E3465404-3A13-4F6C-B4E9-16DAFE3953DE}
DEFINE_GUID(MainGuid, 0xe3465404, 0x3a13, 0x4f6c, 0xb4, 0xe9, 0x16, 0xda, 0xfe, 0x39, 0x53, 0xde);
// {9D30DEF0-99A0-4256-9A51-B6A648E5F5D3}
DEFINE_GUID(MsgGuid, 0x9d30def0, 0x99a0, 0x4256, 0x9a, 0x51, 0xb6, 0xa6, 0x48, 0xe5, 0xf5, 0xd3);
// {0DA3ECC8-3514-4B5F-B396-92316A1EB923}
DEFINE_GUID(MsgWaitGuid, 0xda3ecc8, 0x3514, 0x4b5f, 0xb3, 0x96, 0x92, 0x31, 0x6a, 0x1e, 0xb9, 0x23);
// {6359C96B-DA76-4BA1-A909-1447D5453165}
DEFINE_GUID(DialogGuid, 0x6359c96b, 0xda76, 0x4ba1, 0xa9, 0x9, 0x14, 0x47, 0xd5, 0x45, 0x31, 0x65);
// {775EF0E7-1DF4-4B09-84CB-0CD10A17AFE2}
DEFINE_GUID(MenuGuid, 0x775ef0e7, 0x1df4, 0x4b09, 0x84, 0xcb, 0xc, 0xd1, 0xa, 0x17, 0xaf, 0xe2);