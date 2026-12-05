#include "stdafx.h"
#include "farflipperPlugin.h"

#ifdef _WIN32
BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID lpReserved)
{
	switch (ul_reason_for_call)
	{
	case DLL_PROCESS_ATTACH:
		hInst = hModule;
		DisableThreadLibraryCalls(hInst);
	case DLL_THREAD_ATTACH:
		break;
	case DLL_THREAD_DETACH:
		break;
	case DLL_PROCESS_DETACH:
		break;
	}
	return TRUE;
}
#endif

void WINAPI GetGlobalInfoW(struct GlobalInfo* Info)
{
	Info->StructSize = sizeof(struct GlobalInfo);
	Info->MinFarVersion = MAKEFARVERSION(3, 0, 0, 3000, VS_RELEASE);
	Info->Version = MAKEFARVERSION(MAJORVERSION, MINORVERSION, REVISION, BUILDNUMBER, VS_RELEASE);
	Info->Guid = MainGuid;
	Info->Title = L"FARFlipper";
	Info->Description = L"FARFlipper FAR Plugin";
	Info->Author = L"2023, Vladimir Kubyshev";
}

void WINAPI SetStartupInfoW(const struct PluginStartupInfo* Info)
{
	if (Info->StructSize >= sizeof(struct PluginStartupInfo))
	{
		fInfo = *Info;
		FSF = *Info->FSF;
		fInfo.FSF = &FSF;
		conf.Load();
	}
}

void WINAPI GetPluginInfoW(struct PluginInfo* Info)
{
	Info->StructSize = sizeof(PluginInfo);
	Info->Flags = 0;

	static const wchar_t* PluginConfigMenuStrings[1], * PluginMenuStrings[1];

	PluginConfigMenuStrings[0] = LOC(MTitle);
	Info->PluginConfig.Strings = PluginConfigMenuStrings;
	Info->PluginConfig.Count = 1;
	Info->PluginConfig.Guids = &MenuGuid;

	PluginMenuStrings[0] = LOC(MTitle);
	Info->PluginMenu.Strings = PluginMenuStrings;
	Info->PluginMenu.Count = 1;
	Info->PluginMenu.Guids = &MenuGuid;

	Info->CommandPrefix = _C(conf.Prefix);

	static const wchar_t* DiskMenuString[1];

	DiskMenuString[0] = LOC(MTitle);
	if (conf.AddToDiskMenu)
	{
		Info->DiskMenu.Strings = DiskMenuString;
		Info->DiskMenu.Count = 1;
		Info->DiskMenu.Guids = &MenuGuid;
	}
	else
	{
		Info->DiskMenu.Strings = nullptr;
		Info->DiskMenu.Count = 0;
		Info->DiskMenu.Guids = nullptr;
	}
}

HANDLE WINAPI OpenW(const struct OpenInfo* Info)
{
	switch (Info->OpenFrom)
	{
	case OPEN_LEFTDISKMENU:
	case OPEN_RIGHTDISKMENU:
	case OPEN_PLUGINSMENU:
	{
		auto flipper = new farflipper();
		auto res = flipper->OpenFromMainMenu();
		if (res == INVALID_HANDLE_VALUE)
			delete flipper;

		return res;
	}
	case OPEN_COMMANDLINE:
	{
		auto flipper = new farflipper();
		CString cmd = reinterpret_cast<OpenCommandLineInfo*>(Info->Data)->CommandLine;
		auto res = flipper->OpenFromCommandLine(cmd);
		if (res == INVALID_HANDLE_VALUE)
			delete flipper;

		return res;
	}
	default:
		break;
	}
	return INVALID_HANDLE_VALUE;
}

void WINAPI ClosePanelW(const struct ClosePanelInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return;
	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	delete flipper;
}

intptr_t WINAPI ConfigDlgProc(HANDLE hDlg, intptr_t Msg, intptr_t Param1, void* Param2)
{
	return fInfo.DefDlgProc(hDlg, Msg, Param1, Param2);
}

intptr_t WINAPI ConfigureW(const struct ConfigureInfo* Info)
{
	const auto width = 55;
	struct InitDialogItem InitItems[] = {
		/*00*/FDI_DOUBLEBOX(width - 4,8,(farStr*)LOC(MConfTitle)),
		/*01*/FDI_CHECK(5, 2,(farStr*)LOC(MConfAddToDisk)),
		/*02*/FDI_LABEL(5, 3, (farStr*)LOC(MConfPrefix)),
		/*03*/FDI_EDIT(13, 3, 28, _F("farflipperPrefix")),
		/*04*/FDI_CHECK(5, 5,(farStr*)LOC(MConfGetTimestamp)),
		/*16*/FDI_DEFCBUTTON(7,(farStr*)LOC(MOk)),
		/*17*/FDI_CBUTTON(7,(farStr*)LOC(MCancel)),
		/*--*/FDI_SEPARATOR(4,_F("")),
		/*--*/FDI_SEPARATOR(6,_F("")),
	};
	const int size = sizeof InitItems / sizeof InitItems[0];

	FarDialogItem DialogItems[size];
	InitDialogItems(InitItems, DialogItems, size);

	DialogItems[ID_AddToDiskMenu].Selected = conf.AddToDiskMenu;
	DialogItems[ID_GetTimestamp].Selected = conf.GetTimestamp;

	auto editbuf1 = static_cast<wchar_t*>(my_malloc(1024));
	lstrcpyW(editbuf1, conf.Prefix);
	DialogItems[ID_Prefix].Data = editbuf1;

	HANDLE hdlg = fInfo.DialogInit(&MainGuid, &DialogGuid, -1, -1, width, 10, _F("Config"), DialogItems, size, 0, 0, ConfigDlgProc, nullptr);
	BOOL result = static_cast<int>(fInfo.DialogRun(hdlg)) == ID_Ok;
	if (result)
	{
		conf.AddToDiskMenu = GetItemSelected(hdlg, ID_AddToDiskMenu);
		conf.Prefix = GetItemData(hdlg, ID_Prefix);
		conf.GetTimestamp = GetItemSelected(hdlg, ID_GetTimestamp);

		conf.Save();

		PanelInfo PInfo;
		PInfo.StructSize = sizeof(PanelInfo);
		farflipper* flipper = nullptr;
		fInfo.PanelControl(PANEL_ACTIVE, FCTL_GETPANELINFO, 0, static_cast<void*>(&PInfo));
		if (PInfo.PluginHandle && PInfo.PluginHandle != INVALID_HANDLE_VALUE && PInfo.OwnerGuid == MainGuid)
			flipper = static_cast<farflipper*>(PInfo.PluginHandle);

		if (!flipper)
		{
			fInfo.PanelControl(PANEL_PASSIVE, FCTL_GETPANELINFO, 0, static_cast<void*>(&PInfo));
			if (PInfo.PluginHandle && PInfo.PluginHandle != INVALID_HANDLE_VALUE && PInfo.OwnerGuid == MainGuid)
				flipper = static_cast<farflipper*>(PInfo.PluginHandle);
		}

		if (flipper)
		{
			flipper->Reread();
			fInfo.PanelControl(PInfo.PluginHandle, FCTL_UPDATEPANEL, 1, nullptr);
			fInfo.PanelControl(PInfo.PluginHandle, FCTL_REDRAWPANEL, 0, nullptr);
		}
	}

	fInfo.DialogFree(hdlg);
	my_free(editbuf1);

	return result;
}

void WINAPI GetOpenPanelInfoW(struct OpenPanelInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	Info->StructSize = sizeof * Info;
	Info->Flags = OPIF_SHOWPRESERVECASE | OPIF_USEFREESIZE;

	Info->Format = LOC(MTitle);

	flipper->PreparePanel(Info);

	Info->DescrFiles = nullptr;
	Info->DescrFilesNumber = 0;

	Info->StartPanelMode = _F('0') + conf.PanelMode;
	Info->StartSortMode = static_cast<OPENPANELINFO_SORTMODES>(conf.SortMode);
	Info->StartSortOrder = conf.SortOrder;

	Info->PanelModesArray = nullptr;
	Info->PanelModesNumber = 0;

	Info->KeyBar = &KeyBar;
}

intptr_t WINAPI GetFindDataW(struct GetFindDataInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	return flipper->GetFindData(&Info->PanelItem, &Info->ItemsNumber, Info->OpMode);
}

void WINAPI FreeFindDataW(const struct FreeFindDataInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	flipper->FreeFindData(Info->PanelItem, static_cast<int>(Info->ItemsNumber));
}

intptr_t WINAPI ProcessPanelInputW(const struct ProcessPanelInputInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);

	if (Info->Rec.EventType != KEY_EVENT) return FALSE;

	DWORD dwControl = Info->Rec.Event.KeyEvent.dwControlKeyState;
	DWORD dwCTRL = dwControl & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED);
	DWORD dwALT = dwControl & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED);
	DWORD dwSHIFT = dwControl & SHIFT_PRESSED;

	if (dwCTRL && !dwSHIFT && !dwALT)
	{
		switch (Info->Rec.Event.KeyEvent.wVirtualKeyCode)
		{
		case 0x52:
		{
			flipper->Reread();
			fInfo.PanelControl(Info->hPanel, FCTL_UPDATEPANEL, 1, nullptr);
			fInfo.PanelControl(Info->hPanel, FCTL_REDRAWPANEL, 0, nullptr);
			return TRUE;
		}
		}
	}
	else if (!dwCTRL && dwSHIFT && !dwALT)
	{
		switch (Info->Rec.Event.KeyEvent.wVirtualKeyCode)
		{
		case VK_F6:
		{
			CString file = GetCurrentFileName();
			if (flipper->Rename(file) == TRUE)
			{
				flipper->Reread();
				fInfo.PanelControl(Info->hPanel, FCTL_UPDATEPANEL, 1, nullptr);
				fInfo.PanelControl(Info->hPanel, FCTL_REDRAWPANEL, 0, nullptr);
			}
			return TRUE;
		}
		}
	}
	else if (!dwCTRL && !dwSHIFT && dwALT)
	{
		/*switch (Info->Rec.Event.KeyEvent.wVirtualKeyCode)
		{
		}*/
	}

	return FALSE;
}

intptr_t WINAPI ProcessPanelEventW(const struct ProcessPanelEventInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	switch (Info->Event)
	{
	case FE_CHANGEVIEWMODE:
	case FE_CHANGESORTPARAMS:
		PanelInfo PInfo;
		PInfo.StructSize = sizeof(PanelInfo);
		fInfo.PanelControl(Info->hPanel, FCTL_GETPANELINFO, 0, static_cast<void*>(&PInfo));

		if (IS_FLAG(PInfo.Flags, PFLAGS_PLUGIN) && IS_FLAG(PInfo.Flags, PFLAGS_VISIBLE))
		{
			conf.SortMode = PInfo.SortMode;
			conf.PanelMode = static_cast<int>(PInfo.ViewMode);
			conf.SortOrder = IS_FLAG(PInfo.Flags, PFLAGS_REVERSESORTORDER);
			conf.SavePanel();
		}
		break;
	}

	return FALSE;
}

intptr_t WINAPI GetFilesW(struct GetFilesInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	static CString dest;
	dest = Info->DestPath;
	auto result = flipper->GetFiles(Info->PanelItem, static_cast<int>(Info->ItemsNumber), dest, Info->Move, Info->OpMode);
	if (result == FALSE)
		return FALSE;

	if (result == TRUE && Info->Move)
	{
		Info->OpMode |= OPM_SILENT;
		if (flipper->DeleteFiles(Info->PanelItem, static_cast<int>(Info->ItemsNumber), Info->OpMode) == False)
			return FALSE;

		Info->DestPath = _C(dest);
	}

	return TRUE;
}

intptr_t WINAPI SetDirectoryW(const struct SetDirectoryInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	return flipper->ChangeDir(Info->Dir, Info->OpMode);
}

intptr_t WINAPI PutFilesW(const struct PutFilesInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	auto result = flipper->PutFiles(Info->PanelItem, static_cast<int>(Info->ItemsNumber), Info->SrcPath, Info->Move, Info->OpMode);
	if (result == FALSE)
		return FALSE;

	if (result == TRUE && Info->Move)
	{
		CString sPath = GetPanelPath();
		return DeletePanelItems(sPath, Info->PanelItem, static_cast<int>(Info->ItemsNumber));
	}

	return TRUE;
}

intptr_t WINAPI DeleteFilesW(const struct DeleteFilesInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);
	auto result = flipper->DeleteFiles(Info->PanelItem, static_cast<int>(Info->ItemsNumber), Info->OpMode);
	if (result == FALSE)
		return FALSE;

	return TRUE;
}

intptr_t WINAPI MakeDirectoryW(struct MakeDirectoryInfo* Info)
{
	if (!Info->hPanel || INVALID_HANDLE_VALUE == Info->hPanel)
		return FALSE;

	farflipper* flipper = static_cast<farflipper*>(Info->hPanel);

	static CString dest;
	dest = Info->Name;
	auto result = flipper->CreateDir(dest, static_cast<int>(Info->OpMode));
	if (result == FALSE)
		return FALSE;

	if (result == TRUE)
	{
		Info->Name = _C(dest);
	}

	return TRUE;
}
