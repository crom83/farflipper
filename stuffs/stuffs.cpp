#include "stdafx.h"
#include "stuffs.h"

#ifdef _WIN32
#define LOCAL_SLASH _T('\\')
#define SKIP_LEADING_SLASH(p, start) false
#else
#define LOCAL_SLASH _T('/')
// a macOS path starts with /: nothing to create before it
#define SKIP_LEADING_SLASH(p, start) ((p) == (start))
#endif

void MakeDirs(CString path)
{
  LPTSTR DestPath = path.GetBuffer(0);

  for (LPTSTR ChPtr = DestPath; *ChPtr != 0; ChPtr++)
  {
    if (*ChPtr == LOCAL_SLASH && !SKIP_LEADING_SLASH(ChPtr, DestPath))
    {
      *ChPtr = 0;
      CreateDirectory(DestPath, nullptr);
      *ChPtr = LOCAL_SLASH;
    }
  }
  CreateDirectory(DestPath, nullptr);
  path.ReleaseBuffer();
}

bool FileExists(const CString& path)
{
  return GetFileAttributes(path) != 0xFFFFFFFF;
}

DWORD GetFileSizeS(const CString& path)
{
  HANDLE h = CreateFile(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h != INVALID_HANDLE_VALUE)
  {
    DWORD ret = GetFileSize(h, nullptr);
    CloseHandle(h);
    return ret;
  }
  return 0;
}

CString GetVersionString()
{
  CString ver;
  ver.Format(_T("FARFlipper %u.%u.%u.%u"), MAJORVERSION, MINORVERSION, REVISION, BUILDNUMBER);
  return ver;
}

CString ReadLine(HANDLE stream, int CodePage, bool &eol) {
#ifdef _UNICODE
    eol = false;
    if (stream != INVALID_HANDLE_VALUE)
    {
        CString line;
        DWORD r = 0;
        switch (CodePage)
        {
        case CodePage_Unicode:
            wchar_t data;
            while (true)
            {
                ReadFile(stream, (LPVOID)&data, sizeof(data), &r, NULL);
                if (r == 0 && line.IsEmpty()) {
                    eol = true;
                    return line;
                }

                if (r == 0 || data == '\r') {
                    line.TrimLeft(L"\n");
                    return line;
                }

                line += data;
            }
            
            return line;
        case CodePage_OEM:
        {
            /*char* oem = getOemString(line);
            int len = lstrlenA(oem);
            auto res = WriteFile(stream, oem, len, &wr, nullptr);
            my_free(oem);
            return res && wr == len;*/
        }
        case CodePage_ANSI:
        {
            char data;
            while (true)
            {
                bool done = ReadFile(stream, (LPVOID)&data, sizeof(data), &r, NULL);
                if (!done) {
                    eol = true;
                    return line;
                }
                if (r == 0 && line.IsEmpty()) {
                    eol = true;
                    return line;
                }
                if (r == 0 || data == '\r') {
                    line.TrimLeft(L"\n");
                    return line;
                }

                line += data;
            }
        }
        }
    }
    eol = true;
#else
#error TODO!!!
#endif
    return L"";
}

bool WriteLine(HANDLE stream, const CString& line, int CodePage)
{
#ifdef _UNICODE
  if (stream != INVALID_HANDLE_VALUE)
  {
    DWORD wr = 0;
    switch (CodePage)
    {
    case CodePage_Unicode:
      return (WriteFile(stream, static_cast<LPCTSTR>(line), line.GetAllocLength(), &wr, nullptr) && wr == line.GetAllocLength());
    case CodePage_OEM:
      {
        char* oem = getOemString(line);
        int len = lstrlenA(oem);
        auto res = WriteFile(stream, oem, len, &wr, nullptr);
        my_free(oem);
        return res && wr == len;
      }
    case CodePage_ANSI:
      {
        char* ansi = getAnsiString(line);
        int len = lstrlenA(ansi);
        auto res = WriteFile(stream, ansi, len, &wr, nullptr);
        my_free(ansi);
        return res && wr == len;
      }
    }
  }
#else
	#error TODO!!!
#endif
  return false;
}

bool CheckForKey(const int key)
{
  bool ExitCode = false;
  while (true)
  {
    INPUT_RECORD rec;
    HANDLE hConInp = GetStdHandle(STD_INPUT_HANDLE);
    DWORD ReadCount;
    PeekConsoleInput(hConInp, &rec, 1, &ReadCount);
    if (ReadCount == 0)
      break;
    ReadConsoleInput(hConInp, &rec, 1, &ReadCount);
    if (rec.EventType == KEY_EVENT)
      if (rec.Event.KeyEvent.wVirtualKeyCode == key &&
        rec.Event.KeyEvent.bKeyDown)
        ExitCode = true;
  }
  return ExitCode;
}

int rnd(int maxRnd)
{
  //сделаем более случайный выбор
  int rnds[10];
  for (int i = 0; i < 10; i++)
    rnds[i] = rand() % maxRnd;

  return (rnds[rand() % 10]);
}

bool IsDirectoryMode(int attr)
{
    return false;// IsDirectory(ModeToAttr(attr));
}

bool IsDirectory(DWORD attr)
{
  return (attr & FILE_ATTRIBUTE_DIRECTORY) ? true : false;
}

bool IsDirectory(uintptr_t attr)
{
  return (attr & FILE_ATTRIBUTE_DIRECTORY) ? true : false;
}

bool IsLink(DWORD attr)
{
  return (attr & FILE_ATTRIBUTE_REPARSE_POINT) ? true : false;
}

bool IsDevice(DWORD attr)
{
  return (attr & FILE_ATTRIBUTE_DEVICE) ? true : false;
}

bool IsDirectoryLocal(LPCTSTR sPath)
{
  DWORD attr = GetFileAttributes(sPath);
  return ((attr != -1) && (attr & FILE_ATTRIBUTE_DIRECTORY)) ? true : false;
}

void PrepareInfoLine(const wchar_t* str, void* ansi, CString& line, CString format)
{
  line.Format(format, str, ansi);
}

time_t StringTimeToUnixTime(CString sData)
{
  static const CString regexpDate1 = "/(\\d{4}-\\d{2}-\\d{2})\\s+(\\d{2}:\\d{2})/";
  static const CString regexpDate2 = "/(\\w{3})\\s+(\\d+)\\s+(\\d{4})/";
  static const CString regexpDate3 = "/(\\w{3})\\s+(\\d+)\\s+(\\d{2}:\\d{2})/";

  strvec a;
  RegExTokenize(sData, regexpDate1, a);
  if (a.GetSize() == 2)
    return StringTimeToUnixTime(a[0], a[1]);

  RegExTokenize(sData, regexpDate2, a);
  if (a.GetSize() == 3)
    return StringTimeToUnixTime(a[1], a[0], a[2], "");

  RegExTokenize(sData, regexpDate3, a);
  if (a.GetSize() == 3)
    return StringTimeToUnixTime(a[1], a[0], "", a[2]);

  return 0;
}

time_t StringTimeToUnixTime(CString sData, CString sTime)
{
  SYSTEMTIME time = {0};
  strvec a;
  Tokenize(sData, a, _T("-"), false);
  if (a.GetSize() == 3)
  {
    time.wYear = _ttoi(a[0]);
    time.wMonth = _ttoi(a[1]);
    time.wDay = _ttoi(a[2]);
  }

  Tokenize(sTime, a, _T(":"), false);
  if (a.GetSize() == 2)
  {
    time.wHour = _ttoi(a[0]);
    time.wMinute = _ttoi(a[1]);
  }

  time_t t = 0;
  SystemTimeToUnixTime(&time, &t);
  return t;
}

time_t StringTimeToUnixTime(CString sDay, CString sMonth, CString sYear, CString sTime)
{
  SYSTEMTIME time = {0};
  time.wDay = _ttoi(sDay);

  if (sMonth.CompareNoCase(_T("Jan")) == 0)
    time.wMonth = 1;
  else if (sMonth.CompareNoCase(_T("Feb")) == 0)
    time.wMonth = 2;
  else if (sMonth.CompareNoCase(_T("Mar")) == 0)
    time.wMonth = 3;
  else if (sMonth.CompareNoCase(_T("Apr")) == 0)
    time.wMonth = 4;
  else if (sMonth.CompareNoCase(_T("May")) == 0)
    time.wMonth = 5;
  else if (sMonth.CompareNoCase(_T("Jun")) == 0)
    time.wMonth = 6;
  else if (sMonth.CompareNoCase(_T("Jul")) == 0)
    time.wMonth = 7;
  else if (sMonth.CompareNoCase(_T("Aug")) == 0)
    time.wMonth = 8;
  else if (sMonth.CompareNoCase(_T("Sep")) == 0)
    time.wMonth = 9;
  else if (sMonth.CompareNoCase(_T("Oct")) == 0)
    time.wMonth = 10;
  else if (sMonth.CompareNoCase(_T("Nov")) == 0)
    time.wMonth = 11;
  else if (sMonth.CompareNoCase(_T("Dec")) == 0)
    time.wMonth = 12;

  if (sYear.IsEmpty())
  {
    SYSTEMTIME cstime;
    GetSystemTime(&cstime);
    time.wYear = cstime.wYear;
  }
  else
  {
    time.wYear = _ttoi(sYear);
  }

  strvec a;
  Tokenize(sTime, a, _T(":"), false);
  if (a.GetSize() >= 2)
  {
    time.wHour = _ttoi(a[0]);
    time.wMinute = _ttoi(a[1]);
    if (a.GetSize() == 3)
      time.wSecond = _ttoi(a[2]);
  }

  time_t t = 0;
  SystemTimeToUnixTime(&time, &t);
  return t;
}

time_t* SystemTimeToUnixTime(LPSYSTEMTIME pst, time_t* pt)
{
  FILETIME ft;
  FILETIME lft;
  SystemTimeToFileTime(pst, &lft);
  LocalFileTimeToFileTime(&lft, &ft);
  FileTimeToUnixTime(&ft, pt);
  return pt;
}

CString SystemTimeToString(LPSYSTEMTIME pst)
{
  CString str;
  str.Format(_T("%0d.%0d.%04d %0d:%0d:%0d"), pst->wDay, pst->wMonth, pst->wYear, pst->wHour, pst->wMinute, pst->wSecond);
  return str;
}

FILETIME UnixTimeToFileTime(time_t time)
{
  FILETIME ft;
  auto ticks = (static_cast<LONGLONG>(time) + EPOCH_DIFFERENCE) * TICKS_PER_SECOND;
  ft.dwLowDateTime = static_cast<DWORD>(ticks);
  ft.dwHighDateTime = static_cast<DWORD>(ticks >> 32);
  return ft;
}

void FileTimeToUnixTime(LPFILETIME pft, time_t* pt)
{
  auto ticks = (static_cast<LONGLONG>(pft->dwHighDateTime) << 32) + static_cast<LONGLONG>(pft->dwLowDateTime);
  auto sec = ticks / TICKS_PER_SECOND - EPOCH_DIFFERENCE;
  *pt = static_cast<time_t>(sec);
}

BOOL DeleteDir(LPCTSTR sSrc)
{
  CString sDir = sSrc;
  AddEndSlash(sDir);

  WIN32_FIND_DATA fd;
  HANDLE h = FindFirstFile(sDir + _T("*.*"), &fd);
  if (h == INVALID_HANDLE_VALUE)
    return FALSE;

  auto result = TRUE;
  CString sname;
  do
  {
    if (lstrcmp(fd.cFileName, _T(".")) == 0 || lstrcmp(fd.cFileName, _T("..")) == 0)
      continue;

    sname.Format(_T("%s%s"), sDir, fd.cFileName);
    if (IsDirectory(fd.dwFileAttributes))
    {
      if (!DeleteDir(sname))
      {
        result = FALSE;
        break;
      }
    }
    else
    {
      if (!DeleteFile(sname))
      {
        result = FALSE;
        break;
      }
    }
  } while (FindNextFile(h, &fd) != 0);

  FindClose(h);

  if (result)
    result = RemoveDirectory(sSrc);
  return result;
}

BOOL DeletePanelItems(CString& sPath, struct PluginPanelItem* PanelItem, int ItemsNumber)
{
  BOOL result = TRUE;
  AddEndSlash(sPath);
  CString sName;

  for (auto i = 0; i < ItemsNumber; i++)
  {
    sName.Format(_T("%s%s"), sPath, PanelItem[i].FileName);
    if (IsDirectory(PanelItem[i].FileAttributes))
    {
      if (!DeleteDir(sName))
      {
        result = FALSE;
        break;
      }
    }
    else
    {
      if (!DeleteFile(sName))
      {
        result = FALSE;
        break;
      }
    }
  }

  return result;
}

#ifdef _WIN32
BOOL ExecuteCommandLine(const CString &command, const CString& path, const CString & parameters, bool wait)
{
  SHELLEXECUTEINFO ShExecInfo = { 0 };
  ShExecInfo.cbSize = sizeof(SHELLEXECUTEINFO);
  ShExecInfo.fMask = SEE_MASK_DOENVSUBST | (wait ? SEE_MASK_NOCLOSEPROCESS : SEE_MASK_FLAG_NO_UI);
  ShExecInfo.hwnd = nullptr;
  ShExecInfo.lpVerb = nullptr;
  ShExecInfo.lpFile = command;
  ShExecInfo.lpParameters = parameters;
  ShExecInfo.lpDirectory = path;
  ShExecInfo.nShow = SW_HIDE;
  ShExecInfo.hInstApp = nullptr;

  if (ShellExecuteEx(&ShExecInfo))
  {
    if (!wait)
      return TRUE;

    WaitForSingleObject(ShExecInfo.hProcess, INFINITE);
    CloseHandle(ShExecInfo.hProcess);
    return TRUE;
  }

  return FALSE;
}
#else
#include <WideMB.h>
// macOS: no shell verbs; run the program with its parameters through /bin/sh
BOOL ExecuteCommandLine(const CString &command, const CString& path, const CString & parameters, bool wait)
{
  std::string cmd;
  if (!path.IsEmpty())
    cmd = "cd '" + Wide2MB(path.GetString()) + "' && ";
  cmd += "'" + Wide2MB(command.GetString()) + "' " + Wide2MB(parameters.GetString());
  if (!wait)
    cmd = "(" + cmd + ") >/dev/null 2>&1 &";
  return system(cmd.c_str()) == 0 ? TRUE : FALSE;
}
#endif

void Log(CString msg)
{
    OutputDebugString(msg);
}