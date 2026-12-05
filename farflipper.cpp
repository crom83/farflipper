#include "stdafx.h"
#include "farflipper.h"
#include <vector>
#include <ctime>

static const CString hardwareModelParam = "hardware_model";
static const CString hardwareNameParam = "hardware_name";

unsigned __stdcall ProcessThreadProc(void* lpParam)
{
	auto flipper = static_cast<farflipper*>(lpParam);
	while (flipper)
	{
		if (CheckForKey(VK_ESCAPE) && flipper->BreakProcessDialog())
			flipper->m_bForceBreak = true;

		if (flipper->m_bForceBreak)
			break;

		flipper->ShowProgressMessage();
		Sleep(100);
	}

	_endthreadex(0);
	return 0;
}

farflipper::farflipper() : lastError(S_OK), m_infoPanelLineArray(nullptr), m_bForceBreak(false), protobuf(false)
{
	m_currentPath = _T("/");
}

farflipper::~farflipper()
{
	protobuf.close();
	delete[] m_infoPanelLineArray;

	DeleteRecords(records);
}

bool farflipper::CopyFilesDialog(CString& dest, const wchar_t* title, const wchar_t* name)
{
	const auto width = 55;
	struct InitDialogItem InitItems[] = {
		/*00*/FDI_DOUBLEBOX(width - 4, 6, (farStr*)title),
		/*01*/FDI_LABEL(5, 2, (farStr*)name),
		/*02*/FDI_EDIT(5, 3, width - 6, _F("farflipperDestinationDir")),
		/*03*/FDI_DEFCBUTTON(5,(farStr*)LOC(MOk)),
		/*04*/FDI_CBUTTON(5,(farStr*)LOC(MCancel)),
		/*--*/FDI_SEPARATOR(4,_F("")),
	};
	const int size = sizeof InitItems / sizeof InitItems[0];

	FarDialogItem DialogItemsC[size];
	InitDialogItems(InitItems, DialogItemsC, size);

	wchar_t* editbuf = static_cast<wchar_t*>(my_malloc(1024));
	lstrcpyW(editbuf, _C(dest));
	DialogItemsC[2].Data = editbuf;
	HANDLE hdlg;

	bool res = ShowDialog(width, 8, _F("CopyDialog"), DialogItemsC, size, hdlg) == 3;
	if (res)
		dest = GetItemData(hdlg, 2);

	fInfo.DialogFree(hdlg);
	my_free(editbuf);

	return res;
}

bool farflipper::CreateDirDialog(CString& dest)
{
	const auto width = 55;
	struct InitDialogItem InitItems[] = {
		/*00*/FDI_DOUBLEBOX(width - 4, 6,(farStr*)LOC(MCreateDir)),
		/*01*/FDI_LABEL(5, 2, (farStr*)LOC(MDirName)),
		/*02*/FDI_EDIT(5, 3,width - 6, _F("farflipperDirName")),
		/*03*/FDI_DEFCBUTTON(5,(farStr*)LOC(MOk)),
		/*04*/FDI_CBUTTON(5,(farStr*)LOC(MCancel)),
		/*--*/FDI_SEPARATOR(4,_F("")),
	};
	const int size = sizeof InitItems / sizeof InitItems[0];

	FarDialogItem DialogItems[size];
	InitDialogItems(InitItems, DialogItems, size);

	wchar_t* editbuf = static_cast<wchar_t*>(my_malloc(1024));
	lstrcpyW(editbuf, _C(dest));
	DialogItems[2].Data = editbuf;
	HANDLE hdlg;

	bool res = ShowDialog(width, 8, _F("CreateDirDialog"), DialogItems, size, hdlg) == 3;
	if (res)
		dest = GetItemData(hdlg, 2);

	fInfo.DialogFree(hdlg);
	my_free(editbuf);

	return res;
}

HANDLE farflipper::OpenFromMainMenu()
{
	if (DeviceTest())
	{
		CString lastPath;
		conf.GetSub(0, _T("devices"), m_deviceName, lastPath, _T("/"));
		if (ChangeDir(lastPath))
			return static_cast<HANDLE>(this);

		return INVALID_HANDLE_VALUE;
	} else {
		NotFoundError();
	}
	return INVALID_HANDLE_VALUE;
}

bool farflipper::DeleteFilesDialog()
{
	CString msg;
	msg.Format(L"%s\n%s\n%s\n%s", LOC(MDeleteTitle), LOC(MDeleteWarn), LOC(MYes), LOC(MNo));

	return ShowMessage(msg, 2, nullptr, true) == 0;
}

bool farflipper::BreakProcessDialog()
{
	if (m_procStruct.Hide())
	{
		CString msg;
		msg.Format(L"%s\n%s\n%s\n%s", m_procStruct.title, LOC(MBreakWarn), LOC(MYes), LOC(MNo));

		bool bOk = ShowMessage(msg, 2, nullptr, true) == 0;
		m_procStruct.Restore();

		return bOk;
	}
	return false;
}

int farflipper::FileExistsDialog(LPCTSTR sName)
{
	if (m_procStruct.Hide())
	{
		CString msg;
		CString msgexists;
		msg.Format(L"%s\n%s\n%s\n%s\n%s\n%s\n%s", LOC(MGetFile), LOC(MCopyWarnIfExists), LOC(MYes), LOC(MNo), LOC(MAlwaysYes), LOC(MAlwaysNo), LOC(MCancel));
		msgexists.Format(msg, sName);

		int res = ShowMessage(msgexists, 5, _F("warnifexists"), true);

		m_procStruct.Restore();
		return res;
	}
	return 4;
}

int farflipper::CopyErrorDialog(LPCTSTR sTitle, CString sRes)
{
	auto ret = -1;


	if (m_procStruct.Hide())
	{
		CString errmsg;

		sRes.TrimRight();
		sRes.Replace(_T("\r"), _T(""));

		// FMSG_ALLINONE: the last 3 lines are the buttons, so no empty line
		// may come before them (it used to be a 4th, empty, button)
		errmsg.Format(_T("%s\n%s"), sTitle, LOC(MCopyError));
		if (!sRes.IsEmpty())
		{
			errmsg += _T("\n\n");
			errmsg += sRes;
		}
		errmsg += _T("\n");
		errmsg += LOC(MRetry);
		errmsg += _T("\n");
		errmsg += LOC(MSkip);
		errmsg += _T("\n");
		errmsg += LOC(MCancel);

		ret = ShowMessage(errmsg, 3, _F("copyerror"), true);
		m_procStruct.Restore();
	}

	switch (ret)
	{
	case 0:
		return RETRY;
	case 1:
		return SKIP;
	default:
		return FALSE;
	}
}

CString farflipper::CopyErrorText(int error)
{
	switch (error)
	{
	case protobuff::ERR_NONE:                return CString();
	case protobuff::ERR_NO_REPLY:            return LOC(MErrNoReply);
	case protobuff::ERR_LOCAL_READ:          return LOC(MErrLocalRead);
	case protobuff::ERR_LOCAL_WRITE:         return LOC(MErrLocalWrite);
	case PB::ERROR_BUSY:                     return LOC(MErrBusy);
	case PB::ERROR_STORAGE_NOT_READY:        return LOC(MErrStorageNotReady);
	case PB::ERROR_STORAGE_EXIST:            return LOC(MErrExist);
	case PB::ERROR_STORAGE_NOT_EXIST:        return LOC(MErrNotExist);
	case PB::ERROR_STORAGE_INVALID_PARAMETER: return LOC(MErrInvalidParam);
	case PB::ERROR_STORAGE_DENIED:           return LOC(MErrDenied);
	case PB::ERROR_STORAGE_INVALID_NAME:     return LOC(MErrInvalidName);
	case PB::ERROR_STORAGE_INTERNAL:         return LOC(MErrInternal);
	case PB::ERROR_STORAGE_NOT_IMPLEMENTED:  return LOC(MErrNotImplemented);
	case PB::ERROR_STORAGE_ALREADY_OPEN:     return LOC(MErrAlreadyOpen);
	case PB::ERROR_STORAGE_DIR_NOT_EMPTY:    return LOC(MErrDirNotEmpty);
	}
	CString text;
	text.Format(LOC(MErrFlipper), error);
	return text;
}

int farflipper::CopyDeleteErrorDialog(LPCTSTR sTitle, LPCTSTR sName)
{
	if (m_procStruct.Hide())
	{
		CString msg;
		CString errmsg;
		msg.Format(_T("%s\n%s\n%s\n%s\n%s"), sTitle, LOC(MCopyDeleteError), LOC(MYes), LOC(MNo), LOC(MCancel));
		errmsg.Format(msg, sName);

		int ret = ShowMessage(errmsg, 3, _F("copyerror"), true);

		m_procStruct.Restore();
		return ret;
	}
	return 2;
}


void farflipper::ShowError(CString& error)
{
	if (m_procStruct.Hide())
	{
		error.TrimRight();
		error.Replace(_T("\r"), _T(""));
		CString msg;
		msg.Format(L"%s\n%s\n%s", LOC(MError), error, LOC(MOk));
		ShowMessage(msg, 1, nullptr, true);

		m_procStruct.Restore();
	}
}

void farflipper::NotFoundError()
{
	CString msg;
	msg.Format(L"%s\n%s\n%s", LOC(MError), LOC(MDeviceNotFound), LOC(MOk));
	ShowMessage(msg, 1, nullptr, true);
}

void farflipper::GeneralError()
{
	CString msg;
	msg.Format(L"%s\n%s", LOC(MError), LOC(MOk));
	ShowMessage(msg, 1, nullptr, true);
}

HANDLE farflipper::OpenFromCommandLine(const CString& cmd)
{
	if (!DeviceTest()) {
		NotFoundError();
		return INVALID_HANDLE_VALUE;
	}

	CString sRes;

	strvec tokens;
	Tokenize(cmd, tokens, _T(" -"));

	if (tokens.GetSize() == 0)
		return OpenFromMainMenu();

	TokensToParams(tokens, params);

	CString dir = GetParam(params, _T("filename"));
	bool havefile = !dir.IsEmpty();

	if (havefile)
	{
		DelEndSlash(dir, true);
		if (ChangeDir(dir))
			return static_cast<HANDLE>(this);
		return OpenFromMainMenu();
	}
	return INVALID_HANDLE_VALUE;
}

int farflipper::GetItems(PluginPanelItem* PanelItem, int ItemsNumber, const CString& srcdir, const CString& dstdir, bool noPromt, bool ansYes, bool bSilent)
{
	CString sdir = srcdir;
	CString ddir = dstdir;
	AddEndSlash(sdir, true);
	AddEndSlash(ddir);

	CString sname;
	CString dname;
	CCopyRecords files;
	for (auto i = 0; i < ItemsNumber; i++)
	{
		if (m_bForceBreak)
			return ABORT;

		sname.Format(_T("%s%s"), sdir, PanelItem[i].FileName);
		dname.Format(_T("%s%s"), ddir, CleanWindowsName(PanelItem[i].FileName));

		auto rec = new CCopyRecord;
		rec->src = sname;
		rec->dst = dname;
		rec->size = PanelItem[i].FileSize;
		rec->dir = 0;
		FileTimeToUnixTime(&PanelItem[i].LastWriteTime, &rec->time);
		files.Add(rec);

		if (IsDirectory(PanelItem[i].FileAttributes))
		{
			rec->dir = DownloadDirGetFiles(sname, dname, files);
		}
	}

	UINT64 totalSize = 0;
	int filesSize = files.GetSize();
	for (auto i = 0; i < filesSize; i++)
		totalSize += files[i]->size;

	if (m_procStruct.Lock())
	{
		m_procStruct.nTotalStartTime = GetTickCount();
		m_procStruct.nTotalFileSize = totalSize;
		m_procStruct.nTotalFiles = filesSize;
		m_procStruct.Unlock();
	}

	int result = TRUE;
	auto transmitted = 0;
	for (auto i = 0; i < filesSize; i++)
	{
		if (m_bForceBreak)
			break;

		if (m_procStruct.Lock())
		{
			transmitted = m_procStruct.nTotalTransmitted;

			m_procStruct.nStartTime = GetTickCount();
			m_procStruct.nPosition = i;
			m_procStruct.from = files[i]->src;
			m_procStruct.to = files[i]->dst;
			m_procStruct.nTransmitted = 0;
			m_procStruct.nFileSize = files[i]->size;
			m_procStruct.Unlock();
		}

		if (files[i]->dir > 0)
		{
			CreateDirectory(files[i]->dst, nullptr);
			continue;
		}

		auto exist = FileExists(files[i]->dst);
		if (exist)
		{
			if (!noPromt)
			{
				auto exResult = FileExistsDialog(files[i]->dst);
				if (exResult < 0 || exResult > 3)
				{
					m_bForceBreak = true;
					break;
				}

				ansYes = exResult == 0 || exResult == 2;
				noPromt = exResult == 2 || exResult == 3;
			}

			if (!ansYes)
			{
				if (m_procStruct.Lock())
				{
					m_procStruct.nTotalFileSize -= m_procStruct.nFileSize;
					m_procStruct.Unlock();
				}
				continue;
			}
		}

		CString sRes;
		do {
			if (m_procStruct.Lock())
			{
				m_procStruct.nTransmitted = 0;
				m_procStruct.nTotalTransmitted = transmitted;
				m_procStruct.Unlock();
			}

			sRes.Empty();
			FlipperProgressCallback callback = [&](int n) {
				if (m_procStruct.Lock())
				{
					m_procStruct.nTransmitted += n;
					m_procStruct.nTotalTransmitted += n;
					m_procStruct.Unlock();
				}
				return !m_bForceBreak;
			};
			result = protobuf.downloadFile(files[i]->src, files[i]->dst, callback) ? TRUE : FALSE;
			if (result == FALSE)
			{
				sRes = CopyErrorText(protobuf.lastError());
				result = CopyErrorDialog(LOC(MGetFile), sRes);
			}
		} while (result == RETRY);

		if (result == FALSE || m_bForceBreak)
			break;

		if (result == SKIP)
		{
			result = TRUE;
			if (m_procStruct.Lock())
			{
				m_procStruct.nTotalTransmitted = transmitted;
				m_procStruct.nTotalFileSize -= m_procStruct.nFileSize;
				m_procStruct.Unlock();
			}
			continue;
		}

		if (exist)
		{
			result = DeleteFileLocal(files[i]->dst, false);
		}
	}

	DeleteRecords(files);

	if (m_bForceBreak)
		return ABORT;

	return result;
}

int farflipper::PutItems(PluginPanelItem* PanelItem, int ItemsNumber, const CString& srcdir, const CString& dstdir, bool noPromt, bool ansYes, bool bSilent)
{
	CString sdir = srcdir;
	CString ddir = dstdir;
	AddEndSlash(sdir);
	AddEndSlash(ddir, true);

	CString sname;
	CString dname;
	CCopyRecords files;
	for (auto i = 0; i < ItemsNumber; i++)
	{
		if (m_bForceBreak)
			return ABORT;

		sname.Format(_T("%s%s"), sdir, PanelItem[i].FileName);
		dname.Format(_T("%s%s"), ddir, PanelItem[i].FileName);

		auto rec = new CCopyRecord;
		rec->src = sname;
		rec->dst = dname;
		rec->size = PanelItem[i].FileSize;
		rec->dir = 0;
		FileTimeToUnixTime(&PanelItem[i].LastWriteTime, &rec->time);
		files.Add(rec);

		if (IsDirectory(PanelItem[i].FileAttributes))
		{
			rec->dir = UploadDirGetFiles(sname, dname, files);
		}
	}

	UINT64 totalSize = 0;
	int filesSize = files.GetSize();
	for (auto i = 0; i < filesSize; i++)
		totalSize += files[i]->size;

	if (m_procStruct.Lock())
	{
		m_procStruct.nTotalStartTime = GetTickCount();
		m_procStruct.nTotalFileSize = totalSize;
		m_procStruct.nTotalFiles = filesSize;
		m_procStruct.Unlock();
	}

	auto result = TRUE;
	auto transmitted = 0;
	for (auto i = 0; i < filesSize; i++)
	{
		if (m_bForceBreak)
			break;

		if (m_procStruct.Lock())
		{
			transmitted = m_procStruct.nTotalTransmitted;

			m_procStruct.nStartTime = GetTickCount();
			m_procStruct.nPosition = i;
			m_procStruct.from = files[i]->src;
			m_procStruct.to = files[i]->dst;
			m_procStruct.nTransmitted = 0;
			m_procStruct.nFileSize = files[i]->size;
			m_procStruct.Unlock();
		}

		if (files[i]->dir > 0) {
			protobuf.makeDir(files[i]->dst);
			continue;
		} else if (files[i]->size == 0) {
			continue;
		}

		bool recordExists = false;
		CString sRes;

		do {
			FlipperFile file;
			result = protobuf.fileInfo(files[i]->dst, file);
			if (!result) {
				break;
			}
			recordExists = !file.name.IsEmpty();
			if (recordExists)
			{
				if (!noPromt)
				{
					auto exResult = FileExistsDialog(files[i]->dst);
					if (exResult < 0 || exResult > 3)
					{
						m_bForceBreak = true;
						break;
					}

					ansYes = exResult == 0 || exResult == 2;
					noPromt = exResult == 2 || exResult == 3;
				}

				if (!ansYes)
				{
					if (m_procStruct.Lock())
					{
						m_procStruct.nTotalFileSize -= m_procStruct.nFileSize;
						m_procStruct.Unlock();
					}

					result = SKIP;
					continue;
				}
			}

			if (m_procStruct.Lock())
			{
				m_procStruct.nTransmitted = 0;				
				m_procStruct.nTotalTransmitted = transmitted;
				m_procStruct.Unlock();
			}

			sRes.Empty();
			FlipperProgressCallback callback = [&](int n) {
				if (m_procStruct.Lock())
				{
					m_procStruct.nTransmitted += n;
					m_procStruct.nTotalTransmitted += n;
					m_procStruct.Unlock();
				}
				return !m_bForceBreak;
			};
			result = protobuf.uploadFile(files[i]->src, files[i]->dst, callback);
			if (result == FALSE)
			{
				sRes = CopyErrorText(protobuf.lastError());
				result = CopyErrorDialog(LOC(MPutFile), sRes);
			}
		} while (result == RETRY);

		if (result == FALSE || m_bForceBreak)
			break;

		if (result == SKIP)
		{
			result = TRUE;
			if (m_procStruct.Lock())
			{
				m_procStruct.nTotalTransmitted = transmitted;
				m_procStruct.nTotalFileSize -= m_procStruct.nFileSize;
				m_procStruct.Unlock();
			}
			continue;
		}

		if (recordExists)
		{
			result = DeleteFileRemote(files[i]->dst, false);
		}

		sRes.Empty();
	}

	DeleteRecords(files);
	Reread();

	if (m_bForceBreak)
		return ABORT;

	return result;
}

int farflipper::DeleteFileLocal(const CString& name, bool bSilent)
{
	if (name.IsEmpty())
		return FALSE;

deltry:
	if (!DeleteFile(name))
	{
		if (bSilent)
			return FALSE;

		int ret = CopyDeleteErrorDialog(LOC(MDelFile), name);
		switch (ret)
		{
		case 0:
			goto deltry;
		case 1:
			return SKIP;
		default:
			return FALSE;
		}
	}

	return TRUE;
}

int farflipper::DeleteFileRemote(const CString& src, bool bSilent)
{
	CString sRes;

deltry:
	if (!protobuf.deleteFile(src))
	{
		if (bSilent)
			return FALSE;

		sRes.TrimRight();
		sRes.Replace(_T("\r"), _T(""));
		int ret = CopyDeleteErrorDialog(LOC(MDelFile), sRes);
		switch (ret)
		{
		case 0:
			sRes.Empty();
			goto deltry;
		case 1:
			return SKIP;
		default:
			return FALSE;
		}
	}

	return TRUE;
}

void farflipper::DeleteRecords(CFileRecords& recs)
{
	for (auto i = 0; i < recs.GetSize(); i++)
	{
		delete recs[i];
	}
	recs.RemoveAll();
}

void farflipper::DeleteRecords(CCopyRecords& recs)
{
	for (auto i = 0; i < recs.GetSize(); i++)
	{
		delete recs[i];
	}
	recs.RemoveAll();
}

int farflipper::GetFindData(struct PluginPanelItem** pPanelItem, size_t* pItemsNumber, OPERATION_MODES OpMode)
{
	*pPanelItem = nullptr;
	*pItemsNumber = 0;

	int items = records.GetSize();

	PluginPanelItem* NewPanelItem = static_cast<PluginPanelItem*>(my_malloc(sizeof(PluginPanelItem) * items));
	*pPanelItem = NewPanelItem;

	if (NewPanelItem == nullptr)
		return FALSE;

	for (int i = 0; i < items; i++)
	{
		my_memset(&NewPanelItem[i], 0, sizeof(PluginPanelItem));

		CFileRecord* item = records[i];
		NewPanelItem[i].FileAttributes = !item->isFile ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
		NewPanelItem[i].UserData.Data = &i;
		NewPanelItem[i].FileSize = item->size;
		NewPanelItem[i].CreationTime = 
			NewPanelItem[i].ChangeTime = 
			NewPanelItem[i].LastAccessTime = 
			NewPanelItem[i].LastWriteTime =
			UnixTimeToFileTime(item->time);

		NewPanelItem[i].FileName = my_strdupW(item->filename);
		//NewPanelItem[i].Description = my_strdupW(item->desc);

		NewPanelItem[i].CustomColumnNumber = 0;
	}
	*pItemsNumber = items;

	return TRUE;
}

void farflipper::FreeFindData(struct PluginPanelItem* PanelItem, int ItemsNumber)
{
	if (PanelItem)
	{
		for (auto I = 0; I < ItemsNumber; I++)
		{
			if (PanelItem[I].FileName)
				my_free(static_cast<void*>(const_cast<wchar_t*>(PanelItem[I].FileName)));
			if (PanelItem[I].Owner)
				my_free(static_cast<void*>(const_cast<wchar_t*>(PanelItem[I].Owner)));
			if (PanelItem[I].Description)
				my_free(static_cast<void*>(const_cast<wchar_t*>(PanelItem[I].Description)));
		}
		my_free(PanelItem);
		// ReSharper disable once CppAssignedValueIsNeverUsed
		PanelItem = nullptr;
	}
}

int farflipper::GetFiles(PluginPanelItem* PanelItem, int ItemsNumber, CString& DestPath, BOOL Move, OPERATION_MODES OpMode)
{
	CString srcdir = m_currentPath;
	AddEndSlash(srcdir, true);

	bool bSilent = IS_FLAG(OpMode, OPM_SILENT) || IS_FLAG(OpMode, OPM_FIND);
	bool noPromt = bSilent;

	if (IS_FLAG(OpMode, OPM_VIEW) || IS_FLAG(OpMode, OPM_QUICKVIEW) || IS_FLAG(OpMode, OPM_EDIT))
		bSilent = false;

	if (!bSilent && !IS_FLAG(OpMode, OPM_QUICKVIEW) && !IS_FLAG(OpMode, OPM_VIEW) && !IS_FLAG(OpMode, OPM_EDIT))
	{
		if (!CopyFilesDialog(DestPath, Move ? LOC(MMoveFile) : LOC(MGetFile), LOC(MCopyDest)))
			return ABORT;
	}

	auto title = GetTitle();
	m_bForceBreak = false;
	if (m_procStruct.Lock())
	{
		m_procStruct.title = Move ? LOC(MMoveFile) : LOC(MGetFile);
		m_procStruct.pType = Move ? PS_MOVE : PS_COPY;
		m_procStruct.bSilent = false;
		m_procStruct.nTransmitted = 0;
		m_procStruct.nTotalTransmitted = 0;
		m_procStruct.nFileSize = 0;
		m_procStruct.nTotalFileSize = 0;
		m_procStruct.Unlock();
	}

	unsigned threadID = 0;
	auto hThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, ProcessThreadProc, this, 0, &threadID));

	auto result = GetItems(PanelItem, ItemsNumber, srcdir, DestPath, noPromt, noPromt, bSilent);

	m_bForceBreak = true;
	CloseHandle(hThread);
	taskbarIcon.SetState(taskbarIcon.S_NO_PROGRESS);
	::SetConsoleTitle(title);

	return result;
}

int farflipper::UpdateInfoLines()
{
	m_infoLines.RemoveAll();
	m_infoSize.RemoveAll();

	CPanelLine pl;
	pl.text = GetVersionString();
	pl.separator = TRUE;
	m_infoLines.Add(pl);

	GetDeviceInfo();

	return m_infoLines.GetSize();
}

void farflipper::ProgressCallback(int progress)
{
}

void farflipper::PreparePanel(OpenPanelInfo* Info)
{
	if (m_infoPanelLineArray)
	{
		delete m_infoPanelLineArray;
		m_infoPanelLineArray = nullptr;
	}

	auto len = m_infoLines.GetSize();
	if (len > 0)
	{
		m_infoPanelLineArray = new InfoPanelLine[len];
		for (auto i = 0; i < len; i++)
		{
			m_infoPanelLineArray[i].Text = m_infoLines[i].text;
			m_infoPanelLineArray[i].Data = m_infoLines[i].data;
			m_infoPanelLineArray[i].Flags = m_infoLines[i].separator ? IPLFLAGS_SEPARATOR : 0;
		}
	}
	
	panelTitle.Format(_T("%s (%s)%s"), m_deviceType, m_deviceName, m_currentPath);

	Info->PanelTitle = _C(panelTitle);
	Info->CurDir = _C(m_currentPath);

	Info->Flags |= OPIF_ADDDOTS;

	Info->FreeSize = m_storageFree;
	Info->InfoLines = m_infoPanelLineArray;
	Info->InfoLinesNumber = len;
}

CString farflipper::GetDeviceName(const CString& device)
{
	strvec name;
	Tokenize(device, name, _T("\t"));
	return name[0];
}

int farflipper::DeviceMenu(CString& text)
{
	strvec devices;
	std::vector<FarMenuItem> items;

	Tokenize(text, devices, _T("\n"));

	auto size = devices.GetSize();
	if (size == 0)
	{
		return FALSE;
	}
	if (size == 1)
	{
		return TRUE;
	}
	return FALSE;
}

void farflipper::SetItemText(FarMenuItem* item, const CString& text)
{
	size_t len = text.GetLength() + 1;
	wchar_t* buf = new wchar_t[len];
	wcscpy(buf, text);
	delete[] item->Text;
	item->Text = buf;
}

void farflipper::SetItemSelected(std::vector<FarMenuItem>& items, int sel)
{
	for (auto i = 0; i < static_cast<int>(items.size()); i++)
	{
		if (i == sel)
			items[i].Flags |= MIF_SELECTED;
		else
			items[i].Flags &= ~MIF_SELECTED;
	}
}

void farflipper::Reread()
{
	CString p = m_currentPath;
	ChangeDir(p, OPM_NONE, true);
}

int farflipper::ChangeDir(LPCTSTR sDir, OPERATION_MODES OpMode, bool updateInfo)
{
	bool bSilent = IS_FLAG(OpMode, OPM_SILENT) || IS_FLAG(OpMode, OPM_FIND);

	CString s = sDir;
	CFileRecord* item = GetFileRecord(sDir);
	
	CString tempPath;
	if (s == "\\")
		s = "/";
	if (s[0] == '/')
		tempPath = s;
	else
		tempPath.Format(_T("%s/%s"), m_currentPath, s);
	NormalizePath(tempPath);

	if (OpenPanel(tempPath, updateInfo, bSilent))
		return TRUE;

	if (OpMode != 0 || lastError != S_OK || tempPath == _T("/"))
		return FALSE;

	if (tempPath == m_currentPath)
		m_currentPath = _T("/");

	return OpenPanel(m_currentPath, updateInfo, bSilent);
}

int farflipper::UploadDirGetFiles(LPCTSTR sSrc, LPCTSTR sDst, CCopyRecords& files)
{
	if (m_procStruct.Lock())
	{
		m_procStruct.from = sSrc;
		m_procStruct.Unlock();
	}

	CString sdir = sSrc;
	CString ddir = sDst;
	AddEndSlash(sdir);
	AddEndSlash(ddir, true);

	WIN32_FIND_DATA fd;
	HANDLE h = FindFirstFile(sdir + _T("*.*"), &fd);
	if (h == INVALID_HANDLE_VALUE)
		return -1;

	CString sname;
	CString dname;
	auto child = 1;
	do {
		if (m_bForceBreak)
			break;

		if (lstrcmp(fd.cFileName, _T(".")) == 0 || lstrcmp(fd.cFileName, _T("..")) == 0)
			continue;

		sname.Format(_T("%s%s"), sdir, fd.cFileName);
		dname.Format(_T("%s%s"), ddir, fd.cFileName);

		auto rec = new CCopyRecord;
		rec->src = sname;
		rec->dst = dname;
#ifdef _WIN32
		rec->size = fd.nFileSizeHigh * (MAXDWORD + UINT64(1)) + fd.nFileSizeLow;
#else
		rec->size = fd.nFileSize;
#endif
		rec->dir = 0;
		FileTimeToUnixTime(&fd.ftLastWriteTime, &rec->time);
		files.Add(rec);

		if (IsDirectory(fd.dwFileAttributes))
		{
			rec->dir = UploadDirGetFiles(sname, dname, files);
		}
		else
		{
			child++;
		}
	} while (FindNextFile(h, &fd) != 0);

	FindClose(h);
	return child;
}

int farflipper::DownloadDirGetFiles(LPCTSTR sSrc, LPCTSTR sDst, CCopyRecords& files)
{
	if (m_procStruct.Lock())
	{
		m_procStruct.from = sSrc;
		m_procStruct.Unlock();
	}

	CString sdir = sSrc;
	CString ddir = sDst;
	AddEndSlash(sdir, true);
	AddEndSlash(ddir);

	auto child = 1;
	CString sRes;
	CFileRecords recs;

	CFlipperFiles dirFiles;
	if (protobuf.listFiles(sSrc, dirFiles)) {
		CString sname;
		CString dname;
		for (auto i = 0; i < dirFiles.GetSize(); i++)
		{
			if (m_bForceBreak)
				break;

			auto file = dirFiles[i];

			sname.Format(_T("%s%s"), sdir, file.name);
			dname.Format(_T("%s%s"), ddir, CleanWindowsName(file.name));

			auto rec = new CCopyRecord;
			rec->src = sname;
			rec->dst = dname;
			rec->size = file.size;
			rec->time = 0;//recs[i]->time;
			rec->dir = 0;
			files.Add(rec);

			if (!file.isFile) {
				rec->dir = DownloadDirGetFiles(sname, dname, files);
			} else {
				child++;
			}
		}
	}

	DeleteRecords(recs);
	return child;
}

BOOL farflipper::OpenPanel(LPCTSTR sPath, bool updateInfo, bool bSilent)
{
	CString sDir = sPath;

	DeleteRecords(records);

	CFlipperFiles files;
	BOOL bOK = protobuf.listFiles(sDir, files) ? TRUE : FALSE;

	for (int i(0); i < files.GetSize(); i++) {
		auto file = files[i];
		CFileRecord* rec = new CFileRecord;
		rec->isFile = file.isFile;
		rec->size = file.size;
		rec->time = 0;// msg.dent.time;
		rec->filename = file.name;

		records.Add(rec);
	}

	if (conf.GetTimestamp) {
		CString currentPath = sDir;
		AddEndSlash(currentPath, true);
		for (int i(0); i < records.GetSize(); i++) {
			auto file = records[i];
			time_t time;
			CString path = currentPath + file->filename;
			if (protobuf.fileTimeInfo(path, time)) {
				file->time = time;
			}
		}
	}

	if (bOK) {
		m_currentPath = sDir;
		conf.SetSub(0, _T("devices"), m_deviceName, m_currentPath);
	} else if (!bSilent) {
		GeneralError();
	}

	if (bOK) {
		UINT64 total = 0;
		protobuf.storageInfo(m_currentPath, total, m_storageFree);
		UpdateInfoLines();
	}

	return bOK;
}

void farflipper::DrawProgress(CString& sProgress, int size, double pc)
{
	if (pc > 1) pc = 1;
	if (pc < 0) pc = 0;

	auto fn = static_cast<int>(pc * size);
	auto buf = new wchar_t[size + 1];
	for (auto i = 0; i < size; i++)
		buf[i] = i < fn ? 0x2588 : 0x2591; //'█':'░'
	buf[size] = 0x0;
	sProgress.Format(_T("%s %3d%%"), buf, static_cast<int>(pc * 100));
	delete[] buf;
}

void farflipper::DrawProgress(CString& sProgress, int size, LPCTSTR current, LPCTSTR total)
{
	CString left = sProgress;
	CString right, center;
	right.Format(_T("%s / %s"), current, total);
	for (auto i = 0; i < size - (left.GetLength() + right.GetLength()); i++)
	{
		center += " ";
	}
	sProgress.Format(_T("%s%s%s"), left, center, right);
}

void farflipper::SetTitle(CString& title, double tpc)
{
	CString result;
	result.Format(L"{%d%%} %s - FARFlipper", static_cast<int>(tpc * 100), title);
	::SetConsoleTitle(result);
}

CString farflipper::GetTitle()
{
	TCHAR szConsoleTitle[MAX_PATH];
	GetConsoleTitle(szConsoleTitle, MAX_PATH);
	CString result(szConsoleTitle);
	return result;
}

void farflipper::ShowProgressMessage()
{
	if (m_procStruct.Lock())
	{
		static DWORD time = 0;

		if (m_procStruct.bSilent || GetTickCount() - time < 500)
		{
			m_procStruct.Unlock();
			return;
		}

		CString title = m_procStruct.title;
		time = GetTickCount();
		if (m_procStruct.pType == PS_COPY || m_procStruct.pType == PS_MOVE)
		{
			CString mFrom = m_procStruct.nTotalFileSize == 0 ? LOC(MScanDirectory) : LOC(MFrom);
			CString mTo = m_procStruct.nTotalFileSize == 0 ? _T("") : LOC(MTo);
			CString mTotal;
			mTotal.Format(_T("\x1%s"), LOC(MTotal));

			static CString sInfo;
			int elapsed = m_procStruct.nTotalFileSize == 0 ? 0 : (time - m_procStruct.nTotalStartTime) / 1000;
			auto speed = 0;
			auto remain = 0;
			if (elapsed > 0)
				speed = static_cast<int>(m_procStruct.nTotalTransmitted / elapsed);
			if (speed > 0)
				remain = static_cast<int>((m_procStruct.nTotalFileSize - m_procStruct.nTotalTransmitted) / speed);
			sInfo.Format(LOC(MProgress), FormatTime(elapsed), FormatTime(remain), FormatSize("%9.2f", "%s %s/s", speed, false));

			int size = sInfo.GetLength() - 5;
			CString sFrom = m_procStruct.from;
			if (m_procStruct.from.GetLength() >= size)
			{
				sFrom.Delete(0, m_procStruct.from.GetLength() - size - 2);
				sFrom = "..." + sFrom;
			}
			CString sTo = m_procStruct.to;
			if (m_procStruct.to.GetLength() >= size)
			{
				sTo.Delete(0, m_procStruct.to.GetLength() - size - 2);
				sTo = "..." + sTo;
			}

			CString sFiles = LOC(MFiles);
			CString sBytes = LOC(MBytes);
			DrawProgress(sFiles, size, FormatNumber(m_procStruct.nPosition), FormatNumber(m_procStruct.nTotalFiles));
			DrawProgress(sBytes, size, FormatNumber(m_procStruct.nTotalTransmitted), FormatNumber(m_procStruct.nTotalFileSize));

			double pc = m_procStruct.nFileSize > 0 ? static_cast<double>(m_procStruct.nTransmitted) / static_cast<double>(m_procStruct.nFileSize) : 0;
			double tpc = m_procStruct.nTotalFileSize > 0 ? static_cast<double>(m_procStruct.nTotalTransmitted) / static_cast<double>(m_procStruct.nTotalFileSize) : 0;

			static CString sProgress;
			DrawProgress(sProgress, size, pc);

			if (m_procStruct.nTotalFiles > 1)
			{
				static CString sTotalProgress;
				DrawProgress(sTotalProgress, size, tpc);
				const farStr* MsgItems[] = { m_procStruct.title, mFrom, sFrom, mTo, sTo, sProgress, mTotal, sFiles, sBytes, sTotalProgress, _T("\x1"), sInfo };
				ShowMessageWait(MsgItems, sizeof(MsgItems) / sizeof(MsgItems[0]));
			}
			else
			{
				const farStr* MsgItems[] = { m_procStruct.title, mFrom, sFrom, mTo, sTo, sProgress, mTotal, sFiles, sBytes, _T("\x1"), sInfo };
				ShowMessageWait(MsgItems, sizeof(MsgItems) / sizeof(MsgItems[0]));
			}
			taskbarIcon.SetState(taskbarIcon.S_PROGRESS, tpc);
			SetTitle(m_procStruct.title, tpc);
		}
		else if (m_procStruct.pType == PS_DELETE)
		{
			int size = 50;

			double tpc = static_cast<double>(m_procStruct.nPosition) / static_cast<double>(m_procStruct.nTotalFiles);
			static CString sProgress;
			DrawProgress(sProgress, size, tpc);

			const farStr* MsgItems[] = { m_procStruct.title, m_procStruct.from, sProgress };
			ShowMessageWait(MsgItems, sizeof(MsgItems) / sizeof(MsgItems[0]));
			taskbarIcon.SetState(taskbarIcon.S_PROGRESS, tpc);
			SetTitle(m_procStruct.title, tpc);
		}

		m_procStruct.Unlock();
	}
}

int farflipper::DelItems(PluginPanelItem* PanelItem, int ItemsNumber, bool noPromt, bool ansYes, bool bSilent)
{
	CString sdir = m_currentPath;
	AddEndSlash(sdir, true);

	CString sname;
	auto result = TRUE;
	for (auto i = 0; i < ItemsNumber; i++)
	{
		if (m_bForceBreak)
			break;

		sname.Format(_T("%s%s"), sdir, PanelItem[i].FileName);
		if (m_procStruct.Lock())
		{
			m_procStruct.from = sname;
			m_procStruct.nPosition = i;
			m_procStruct.Unlock();
		}

		result = DeleteFileRemote(sname, bSilent);
		if (result == FALSE)
			break;
	}

	Reread();

	if (m_bForceBreak)
		return ABORT;

	return result;
}

int farflipper::DeleteFiles(PluginPanelItem* PanelItem, int ItemsNumber, OPERATION_MODES OpMode)
{
	bool bSilent = IS_FLAG(OpMode, OPM_SILENT) || IS_FLAG(OpMode, OPM_FIND);
	bool noPromt = bSilent;

	if (!bSilent && !IS_FLAG(OpMode, OPM_QUICKVIEW) && !IS_FLAG(OpMode, OPM_VIEW) && !IS_FLAG(OpMode, OPM_EDIT))
	{
		if (!DeleteFilesDialog())
			return ABORT;
	}

	auto title = GetTitle();
	taskbarIcon.SetState(taskbarIcon.S_WORKING);
	m_bForceBreak = false;
	if (m_procStruct.Lock())
	{
		m_procStruct.title = LOC(MDelFile);
		m_procStruct.pType = PS_DELETE;
		m_procStruct.bSilent = false;
		m_procStruct.nTotalFiles = ItemsNumber;
		m_procStruct.Unlock();
	}

	unsigned threadID = 0;
	auto hThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, ProcessThreadProc, this, 0, &threadID));

	auto result = DelItems(PanelItem, ItemsNumber, noPromt, noPromt, bSilent);

	m_bForceBreak = true;
	CloseHandle(hThread);
	taskbarIcon.SetState(taskbarIcon.S_NO_PROGRESS);
	::SetConsoleTitle(title);

	return result;
}

int farflipper::PutFiles(PluginPanelItem* PanelItem, int ItemsNumber, CString SrcPath, BOOL Move, OPERATION_MODES OpMode)
{
	CString srcdir = SrcPath;
	CString path = m_currentPath;

	bool bSilent = IS_FLAG(OpMode, OPM_SILENT) || IS_FLAG(OpMode, OPM_FIND);
	bool noPromt = bSilent;

	if (IS_FLAG(OpMode, OPM_VIEW) || IS_FLAG(OpMode, OPM_QUICKVIEW) || IS_FLAG(OpMode, OPM_EDIT))
		bSilent = false;

	if (IS_FLAG(OpMode, OPM_EDIT))
		noPromt = true;

	auto title = GetTitle();
	taskbarIcon.SetState(taskbarIcon.S_WORKING);
	m_bForceBreak = false;
	if (m_procStruct.Lock())
	{
		m_procStruct.title = Move ? LOC(MMoveFile) : LOC(MGetFile);
		m_procStruct.pType = Move ? PS_MOVE : PS_COPY;
		m_procStruct.bSilent = false;
		m_procStruct.nTransmitted = 0;
		m_procStruct.nTotalTransmitted = 0;
		m_procStruct.nFileSize = 0;
		m_procStruct.nTotalFileSize = 0;
		m_procStruct.Unlock();
	}

	unsigned threadID = 0;
	auto hThread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, ProcessThreadProc, this, 0, &threadID));

	auto result = PutItems(PanelItem, ItemsNumber, srcdir, path, noPromt, noPromt, bSilent);

	m_bForceBreak = true;
	CloseHandle(hThread);
	taskbarIcon.SetState(taskbarIcon.S_NO_PROGRESS);
	::SetConsoleTitle(title);

	return result;
}

int farflipper::CreateDir(CString& DestPath, OPERATION_MODES OpMode)
{
	CString path;
	CString srcdir = m_currentPath;
	AddEndSlash(srcdir, true);

	bool bSilent = IS_FLAG(OpMode, OPM_SILENT) || IS_FLAG(OpMode, OPM_FIND);

	if (IS_FLAG(OpMode, OPM_VIEW) || IS_FLAG(OpMode, OPM_QUICKVIEW) || IS_FLAG(OpMode, OPM_EDIT))
		bSilent = false;

	if (!bSilent && !IS_FLAG(OpMode, OPM_QUICKVIEW) && !IS_FLAG(OpMode, OPM_VIEW) && !IS_FLAG(OpMode, OPM_EDIT))
	{
		if (!CreateDirDialog(path))
			return ABORT;

		DestPath = path;
	}

	srcdir += path;
	DelEndSlash(srcdir);

	if (protobuf.makeDir(srcdir)) {
		Reread();
	} else {
		GeneralError();
	}
	return TRUE;
}

int farflipper::Rename(CString& DestPath)
{
	CString srcdir = m_currentPath;
	AddEndSlash(srcdir, true);

	CString src = srcdir + DestPath;
	CString msg = FormatFileNameTo(LOC(MRenameFileDest), DestPath);
	if (!CopyFilesDialog(DestPath, LOC(MRenameFile), msg))
		return ABORT;
	CString dst = srcdir + DestPath;

	if (src == dst) {
		return TRUE;
	}

	if (protobuf.renameFile(src, dst)) {
		Reread();
		return TRUE;
	} else {
		GeneralError();
		return FALSE;
	}
}

CFileRecord* farflipper::GetFileRecord(LPCTSTR sFileName)
{
	auto size = records.GetSize();
	for (auto i = 0; i < size; i++)
	{
		if (records[i]->filename.Compare(sFileName) == 0)
			return records[i];
	}
	return nullptr;
}

void farflipper::GetDeviceInfo()
{
	auto info = protobuf.startupInfo();
	auto keys = info.keys();

	for (int i = 0; i < keys.GetSize(); i++) {
		auto key = keys[i];
		auto val = info.get(key);

		CPanelLine pl;
		pl.separator = FALSE;
		pl.text = key;
		pl.data = val;
		m_infoLines.Add(pl);
	}
}

bool farflipper::DeviceTest()
{
	if (protobuf.open()) {
		auto info = protobuf.startupInfo();
		m_deviceType = info.get(hardwareModelParam);
		m_deviceName = info.get(hardwareNameParam);
		return true;
	}
	return false;
}
