#pragma once
#ifdef _WIN32
#define INTMAX_MAX      9223372036854775807i64
//
//#include <ratio>
#include "protobuf/application.pb.h"
#include "protobuf/flipper.pb.h"
#include "protobuf/gpio.pb.h"
#include "protobuf/gui.pb.h"
#include "protobuf/property.pb.h"
#include "protobuf/storage.pb.h"
#include "protobuf/system.pb.h"
#else
// macOS (far2mac): generated at build time from far2mac/proto
#include <functional>
#include "application.pb.h"
#include "flipper.pb.h"
#include "gpio.pb.h"
#include "gui.pb.h"
#include "property.pb.h"
#include "storage.pb.h"
#include "system.pb.h"
#endif

typedef std::function<bool(int n)> FlipperProgressCallback;

struct FlipperFile {
	bool isFile;
	int size;
	CString name;
	DWORD data;
};

typedef CSimpleArrayEx<FlipperFile, FlipperFile&> CFlipperFiles;

class protobuff
{
private:
	HANDLE m_serial;
	CString m_port;
	bool m_debug;
	int m_commandId;
	int m_lastError = 0;
	CStringMap m_startupData;
	
	HANDLE openSerial(CString port);
	void closeSerial(HANDLE handle);

	bool detectFlipper(HANDLE serial);

	bool loadStartupData(HANDLE serial);
	bool startRPCSession(HANDLE serial);
	bool startSession(HANDLE serial, const CString& deviceName);
	int getCommandId();

	bool rpcSend(PB::Main message, bool hasNext = false, int commandId = -1);
	bool rpcSendRead(PB::Main message, PB::Main& received, UINT8* buffer, bool hasNext = false, int commandId = -1);
	bool rpcRead(PB::Main& received, UINT8* buffer, int commandId = -1);

	int encodeVarint(int value, UINT8* output);
	int readVariantSize();
	bool readData(PB::Main& received, UINT8* buffer);

	simpvec availablePorts();
	void clearStartupData();

public:
	// why the last downloadFile/uploadFile failed: a Flipper CommandStatus
	// (> 0) or one of these
	enum { ERR_NONE = 0, ERR_NO_REPLY = -1, ERR_LOCAL_READ = -2, ERR_LOCAL_WRITE = -3 };
	int lastError() const { return m_lastError; }

	protobuff(bool debug);
	~protobuff();

	void changeDebug(bool debug);
	bool open();
	void close();

	CString port();
	const CStringMap& startupInfo();

	bool listFiles(CString dir, CFlipperFiles& files);
	bool fileTimeInfo(CString path, time_t& time);
	bool downloadFile(CString path, CString dest, FlipperProgressCallback progress);
	bool uploadFile(CString path, CString dest, FlipperProgressCallback progress);
	bool makeDir(CString path);
	bool deleteFile(CString path);
	bool fileInfo(CString path, FlipperFile& info);
	bool renameFile(CString path, CString newPath);
	bool storageInfo(CString path, UINT64& total, UINT64& free);
};

