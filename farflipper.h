#pragma once

#define SWAP_WORD(x)  x = (x>>8) | (x<<8)
#define SWAP_DWORD(x)  x = (x>>24) | ((x<<8) & 0x00FF0000) | ((x>>8) & 0x0000FF00) | (x<<24)

#include "stuffs/taskbarIcon.h"
#include <memory>
#include <vector>
#include <map>

//подготовка и запись строки в файл
#define WRITELINESTR(str1, str2)\
	PrepareInfoLine(str1, str2, line);\
	if (!WriteLine( stream, line, CodePage_ANSI)) goto exit

//подготовка и запись числа в файл
#define WRITELINEINT(str1, i)\
	PrepareInfoLine(str1, i, line, _T("%s%u\n"));\
	if (!WriteLine( stream, line, CodePage_ANSI)) goto exit

//подготовка и запись даты в файл
#define WRITELINEDATE64(str1, d)\
	PrepareInfoLineDate(str1, d, line, true);\
	if (!WriteLine( stream, line, CodePage_ANSI)) goto exit

//подготовка и запись даты в файл
#define WRITELINEDATE32(str1, d)\
	PrepareInfoLineDate(str1, d, line, false);\
	if (!WriteLine( stream, line, CodePage_ANSI)) goto exit

//запись в файл перевода строки
#define WRITELINEBRAKE\
	line = _T("\n");\
	if (!WriteLine( stream, line, CodePage_ANSI)) goto exit


struct CFileRecord
{
	CString filename;
	CString desc;
	time_t	time;
	UINT64	size;
	bool	isFile;
};

typedef CSimpleArrayEx<CFileRecord*, CFileRecord*> CFileRecords;

struct CCopyRecord
{
	CString src;
	CString dst;
	UINT64	size;
	time_t	time;
	int		dir;
};

typedef CSimpleArrayEx<CCopyRecord*, CCopyRecord*> CCopyRecords;

const enum ProcessType { PS_COPY, PS_MOVE, PS_DELETE };

struct ProcessStruct
{
	HANDLE mutex;

	ProcessType pType;

	bool bSilent;
	bool bPrevState;

	CString from;
	CString to;
	CString title;

	int nPosition;
	int nTotalFiles;

	UINT64 nFileSize;
	UINT64 nTotalFileSize;
	UINT64 nTransmitted;
	UINT64 nTotalTransmitted;

	DWORD nStartTime;
	DWORD nTotalStartTime;

	ProcessStruct(): pType(), bSilent(false), bPrevState(false), nPosition(0), nTotalFiles(0), nFileSize(0), nTotalFileSize(0), nTransmitted(0), nTotalTransmitted(0), nStartTime(0), nTotalStartTime(0)
	{
	  mutex = CreateMutex(nullptr, FALSE, nullptr);
	}

	~ProcessStruct()
	{
		CloseHandle(mutex);
		mutex = nullptr;
	}
	bool Lock() const
	{
		if (mutex)
		{
			switch (WaitForSingleObject(mutex, 10000))
			{
			case WAIT_OBJECT_0:
				return true;
			}
		}
		return false;
	}
	bool Unlock() const
	{
		if (mutex)
		{
			ReleaseMutex(mutex);
			return true;
		}
		return false;
	}
	bool Hide()
	{
		if (Lock())
		{
			bPrevState = bSilent;
			bSilent = true;
			return true;
		}
		return false;
	}
	void Restore()
	{
		bSilent = bPrevState;
		Unlock();
	}
};

struct CPanelLine
{
	CString data;
	CString text;
	BOOL separator;
};

struct CInfoSize
{
  CString path;
  unsigned long long total;
  unsigned long long used;
  unsigned long long free;
};

typedef CSimpleArrayEx<CPanelLine, CPanelLine> InfoPanelLines;
typedef CSimpleArrayEx<CInfoSize, CInfoSize> InfoSize;

class farflipper
{
private:
	int lastError;
	protobuff protobuf;

	CFileRecords  records;
	ProcessStruct m_procStruct;
	InfoPanelLine * m_infoPanelLineArray;
	InfoPanelLines m_infoLines;
	InfoSize m_infoSize;

	CString m_currentPath;
	CString m_deviceType;
	CString m_deviceName;
	UINT64 m_storageFree;
	
	CFileRecord * GetFileRecord(LPCTSTR sFileName);
	
	void GetDeviceInfo();
	static void DrawProgress(CString& sProgress, int size, double pc);
	static void DrawProgress(CString& sProgress, int size, LPCTSTR current, LPCTSTR total);
	static void SetTitle(CString& title, double tpc);
	static CString GetTitle();

	int UploadDirGetFiles(LPCTSTR sSrc, LPCTSTR sDst, CCopyRecords& files);
	int DownloadDirGetFiles(LPCTSTR sSrc, LPCTSTR sDst, CCopyRecords& files);

	bool DeviceTest();
	
	BOOL OpenPanel(LPCTSTR sPath, bool updateInfo, bool bSilent);

	int	DeleteFileRemote(const CString& src, bool bSilent);

	int GetItems(PluginPanelItem *PanelItem, int ItemsNumber, const CString& srcdir, const CString& dstdir, bool noPromt, bool ansYes, bool bSilent);
	int PutItems(PluginPanelItem *PanelItem, int ItemsNumber, const CString& srcdir, const CString& dstdir, bool noPromt, bool ansYes, bool bSilent);
	int DelItems(PluginPanelItem *PanelItem, int ItemsNumber, bool noPromt, bool ansYes, bool bSilent);

	int UpdateInfoLines();

	void ProgressCallback(int progress);
public:
	bool m_bForceBreak;
	TaskBarIcon taskbarIcon;

	CString panelTitle;
	strmap params;

	farflipper();
	~farflipper();

	HANDLE	OpenFromMainMenu();
	HANDLE	OpenFromCommandLine(const CString &cmd);

	int			ChangeDir(LPCTSTR sDir, OPERATION_MODES OpMode = OPM_NONE, bool updateInfo = false);

	static bool		DeleteFilesDialog();
	static bool		CreateDirDialog(CString &dest);
	static bool		CopyFilesDialog(CString &dest, const wchar_t* title, const wchar_t* name);
	static CString	GetDeviceName(const CString & device);
	int				DeviceMenu(CString &text);
	static void		SetItemText(FarMenuItem* item, const CString& text);
	static void		SetItemSelected(std::vector<FarMenuItem>& items, int sel);
	int				DeleteFileLocal(const CString& name, bool bSilent);
	static void		DeleteRecords(CFileRecords & recs);
	static void		DeleteRecords(CCopyRecords& recs);
	void			PreparePanel(struct OpenPanelInfo *Info);

	int GetFindData(struct PluginPanelItem **pPanelItem, size_t *pItemsNumber, OPERATION_MODES OpMode);
	static void FreeFindData(struct PluginPanelItem *PanelItem, int ItemsNumber);
	int GetFiles(PluginPanelItem *PanelItem, int ItemsNumber, CString &DestPath, BOOL Move, OPERATION_MODES OpMode);
	int PutFiles(PluginPanelItem *PanelItem, int ItemsNumber, CString SrcPath, BOOL Move, OPERATION_MODES OpMode);
	int DeleteFiles(PluginPanelItem *PanelItem, int ItemsNumber, OPERATION_MODES OpMode);

	int CreateDir(CString &DestPath, OPERATION_MODES OpMode);
	int Rename(CString& DestPath);
	void Reread();

	void ShowProgressMessage();
	bool BreakProcessDialog();
	int CopyErrorDialog(LPCTSTR sTitle, CString sErr);
	CString CopyErrorText(int error);
	int CopyDeleteErrorDialog(LPCTSTR sTitle, LPCTSTR sErr);
	void ShowError(CString& error);
	void NotFoundError();
	void GeneralError();
	int FileExistsDialog(LPCTSTR sName);
};

