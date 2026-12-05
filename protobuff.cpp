#include "stdafx.h"
#include "protobuff.h"

static const CString flipperCLICommandRPC = "start_rpc_session\r";

protobuff::protobuff(bool debug): m_debug(debug), m_commandId(0), m_serial(INVALID_HANDLE_VALUE)
{
}

protobuff::~protobuff()
{
	close();
}

void protobuff::changeDebug(bool debug)
{
	m_debug = debug;
}

bool protobuff::open()
{
	close();

	if (!m_port.IsEmpty()) {
		// the port is known from an earlier open(): closing it ended the
		// Flipper's RPC session, so start the session again
		auto serial = openSerial(m_port);
		if (detectFlipper(serial)) {
			return startSession(serial, m_port);
		}
		closeSerial(serial);
	}
	
	auto ports = availablePorts();

	if (ports.IsEmpty()) {
		return false;
	}

	for (int port(0); port < ports.GetSize(); port++) {
		int portNumber = ports[port];
		CString deviceName;
		deviceName.Format(L"\\\\.\\COM%d", portNumber);
		auto serial = openSerial(deviceName);
		if (detectFlipper(serial)) {
			return startSession(serial, deviceName);
		}
		closeSerial(serial);
	}
	return false;
}

// serial: a port detectFlipper() accepted; on failure it is closed
bool protobuff::startSession(HANDLE serial, const CString& deviceName)
{
	if (!loadStartupData(serial)) {
		closeSerial(serial);
		return false;
	}

	if (!startRPCSession(serial)) {
		closeSerial(serial);
		return false;
	}

	// Set timeouts
	COMMTIMEOUTS timeout = { 0 };
	timeout.ReadIntervalTimeout = 500;
	timeout.ReadTotalTimeoutConstant = 50;
	timeout.ReadTotalTimeoutMultiplier = 500;
	timeout.WriteTotalTimeoutConstant = 50;
	timeout.WriteTotalTimeoutMultiplier = 10;

	if (!SetCommTimeouts(serial, &timeout)) {
		closeSerial(serial);
		return false;
	}

	m_serial = serial;
	m_port = deviceName;

	return true;
}

void protobuff::close()
{
	clearStartupData();
	closeSerial(m_serial);
	m_serial = INVALID_HANDLE_VALUE;
}

CString protobuff::port()
{
	return m_port;
}

const CStringMap& protobuff::startupInfo()
{
	return m_startupData;
}

bool protobuff::listFiles(CString dir, CFlipperFiles& files)
{
	files.RemoveAll();

	std::string path;
	char* ansi = getAnsiString(dir);
	path = ansi;
	my_free(ansi);

	auto request = new PB_Storage::ListRequest();
	request->set_path(path);
	
	PB::Main message;
	message.set_allocated_storage_list_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_list_request();
		return false;
	}
	message.clear_storage_list_request();

	PB::Main received;
	while (true) {
		UINT8* buffer = nullptr;
		if (!rpcRead(received, buffer)) {
			return false;
		}

		auto list = received.storage_list_response();
		for (auto file : list.file()) {
			auto type = file.type();
			auto name = file.name();
			auto size = file.size();
			auto data = file.data();

			FlipperFile record;
			record.isFile = type == PB_Storage::File_FileType_FILE;
			record.size = size;
			record.name = name.c_str();
			//record.data = data
			files.Add(record);
		}

		my_free(buffer);

		if (!received.has_next()) {
			break;
		}
	}

	return true;
}

bool protobuff::fileTimeInfo(CString path, time_t& time)
{
	std::string file;
	char* ansi = getAnsiString(path);
	file = ansi;
	my_free(ansi);

	auto request = new PB_Storage::TimestampRequest();
	request->set_path(file);

	PB::Main message;
	message.set_allocated_storage_timestamp_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_timestamp_request();
		return false;
	}
	message.clear_storage_timestamp_request();

	PB::Main received;
	UINT8* buffer = nullptr;
	if (!rpcRead(received, buffer)) {
		return false;
	}

	auto timestamp = received.storage_timestamp_response();
	time = timestamp.timestamp();
	my_free(buffer);

	return true;
}

bool protobuff::downloadFile(CString path, CString dest, FlipperProgressCallback progress)
{
	std::string file;
	char* ansi = getAnsiString(path);
	file = ansi;
	my_free(ansi);

	m_lastError = ERR_NONE;
	if (FileExists(dest))
		DeleteFile(dest);
	MakeDirs(ExtractPath(dest, false));

	HANDLE hFile = CreateFile(dest, GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		m_lastError = ERR_LOCAL_WRITE;
		return FALSE;
	}

	//SetFileTime(hFile, &ft, &ft, &ft);

	auto request = new PB_Storage::ReadRequest();
	request->set_path(file);

	PB::Main message;
	message.set_allocated_storage_read_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_timestamp_request();
		CloseHandle(hFile);
		DeleteFile(dest);
		m_lastError = ERR_NO_REPLY;
		return false;
	}
	message.clear_storage_timestamp_request();

	PB::Main received;
	while (true) {
		UINT8* buffer = nullptr;
		if (!rpcRead(received, buffer)) {
			CloseHandle(hFile);
			DeleteFile(dest); // no half-written file left behind
			m_lastError = ERR_NO_REPLY;
			return false;
		}
		if (received.command_status() != 0) {
			// e.g. the file is gone: an error reply has no data
			my_free(buffer);
			CloseHandle(hFile);
			DeleteFile(dest); // no half-written file left behind
			m_lastError = received.command_status();
			return false;
		}

		auto response = received.storage_read_response();

		auto content = response.file().data();
		
		DWORD wr = 0;
		if (!WriteFile(hFile, content.c_str(), content.size(), &wr, nullptr) || wr < content.size())
		{
			my_free(buffer);
			CloseHandle(hFile);
			DeleteFile(dest); // no half-written file left behind
			m_lastError = ERR_LOCAL_WRITE;
			return false;
		}

		if (!progress(wr)) {
			my_free(buffer);
			CloseHandle(hFile);
			return true;
		}

		my_free(buffer);

		if (!received.has_next()) {
			break;
		}
	}

	CloseHandle(hFile);

	return true;
}

bool protobuff::uploadFile(CString path, CString dest, FlipperProgressCallback progress)
{
	std::string file;
	char* ansi = getAnsiString(dest);
	file = ansi;
	my_free(ansi);

	m_lastError = ERR_NONE;
	HANDLE hFile = CreateFile(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (hFile == INVALID_HANDLE_VALUE) {
		m_lastError = ERR_LOCAL_READ;
		return false;
	}

	auto request = new PB_Storage::WriteRequest();
	request->set_path(file);

	PB::Main message;
	message.set_allocated_storage_write_request(request);

	DWORD r = 0;
	DWORD chunk = 512;
	UINT8* readBuffer = static_cast<UINT8*>(my_malloc(chunk));
	int commandId = getCommandId();

	while (ReadFile(hFile, readBuffer, chunk, &r, NULL)) {
		if (r == 0) {
			break;
		}
		auto payload = new PB_Storage::File();
		payload->set_data(readBuffer, r);
		request->set_allocated_file(payload);

		bool hasNext = (r == chunk);

		if (!rpcSend(message, hasNext, commandId)) {
			request->clear_file();
			message.clear_storage_write_request();
			my_free(readBuffer);
			CloseHandle(hFile);
			m_lastError = ERR_NO_REPLY;
			return false;
		}

		if (!progress(r)) {
			request->clear_file();
			message.clear_storage_write_request();
			my_free(readBuffer);
			CloseHandle(hFile);

			return true;
		}

		request->clear_file();
	}

	message.clear_storage_write_request();
	my_free(readBuffer);
	CloseHandle(hFile);

	PB::Main received;
	UINT8* buffer = nullptr;
	if (!rpcRead(received, buffer)) {
		m_lastError = ERR_NO_REPLY;
		return false;
	}

	auto status = received.command_status() == 0;
	if (!status)
		m_lastError = received.command_status();
	my_free(buffer);

	return status;
}

bool protobuff::makeDir(CString path)
{
	std::string file;
	char* ansi = getAnsiString(path);
	file = ansi;
	my_free(ansi);

	auto request = new PB_Storage::MkdirRequest();
	request->set_path(file);

	PB::Main message;
	message.set_allocated_storage_mkdir_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_mkdir_request();
		return false;
	}
	message.clear_storage_mkdir_request();

	PB::Main received;
	UINT8* buffer = nullptr;
	if (!rpcRead(received, buffer)) {
		return false;
	}

	auto status = received.command_status() == 0;
	my_free(buffer);

	return status;
}

bool protobuff::deleteFile(CString path)
{
	std::string file;
	char* ansi = getAnsiString(path);
	file = ansi;
	my_free(ansi);

	auto request = new PB_Storage::DeleteRequest();
	request->set_path(file);
	request->set_recursive(true);

	PB::Main message;
	message.set_allocated_storage_delete_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_delete_request();
		return false;
	}
	message.clear_storage_delete_request();

	PB::Main received;
	UINT8* buffer = nullptr;
	if (!rpcRead(received, buffer)) {
		return false;
	}

	auto status = received.command_status() == 0;
	my_free(buffer);

	return status;
}

bool protobuff::fileInfo(CString path, FlipperFile& info)
{
	std::string file;
	char* ansi = getAnsiString(path);
	file = ansi;
	my_free(ansi);

	auto request = new PB_Storage::StatRequest();
	request->set_path(file);

	PB::Main message;
	message.set_allocated_storage_stat_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_stat_request();
		return false;
	}
	message.clear_storage_stat_request();

	PB::Main received;
	UINT8* buffer = nullptr;
	if (!rpcRead(received, buffer)) {
		return false;
	}

	auto stat = received.storage_stat_response();
	info.isFile = stat.file().type() == PB_Storage::File_FileType_FILE;
	info.size = stat.file().size();
	info.name = stat.file().name().c_str();
	
	my_free(buffer);

	return true;
}

bool protobuff::renameFile(CString path, CString newPath)
{
	std::string file;
	char* ansi = getAnsiString(path);
	file = ansi;
	my_free(ansi);

	std::string newfile;
	ansi = getAnsiString(newPath);
	newfile = ansi;
	my_free(ansi);

	auto request = new PB_Storage::RenameRequest();
	request->set_old_path(file);
	request->set_new_path(newfile);

	PB::Main message;
	message.set_allocated_storage_rename_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_rename_request();
		return false;
	}
	message.clear_storage_rename_request();

	PB::Main received;
	UINT8* buffer = nullptr;
	if (!rpcRead(received, buffer)) {
		return false;
	}

	auto status = received.command_status() == 0;
	my_free(buffer);

	return status;
}

bool protobuff::storageInfo(CString path, UINT64& total, UINT64& free)
{
	if (path.IsEmpty() || path == L"/") {
		total = 0;
		free = 0;
		return true;
	}

	path = ExtractRoot(path);
	std::string file;
	char* ansi = getAnsiString(path);
	file = ansi;
	my_free(ansi);

	auto request = new PB_Storage::InfoRequest();
	request->set_path(file);

	PB::Main message;
	message.set_allocated_storage_info_request(request);

	if (!rpcSend(message)) {
		message.clear_storage_info_request();
		return false;
	}
	message.clear_storage_info_request();

	PB::Main received;
	UINT8* buffer = nullptr;
	if (!rpcRead(received, buffer)) {
		return false;
	}

	auto stat = received.storage_info_response();
	total = stat.total_space();
	free = stat.free_space();

	my_free(buffer);

	return true;
}

HANDLE protobuff::openSerial(CString port) {
	HANDLE serial = CreateFile(port, 
		GENERIC_READ | GENERIC_WRITE, 
		0, 0, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, 0
	);

	if (serial == INVALID_HANDLE_VALUE) {
		return INVALID_HANDLE_VALUE;
	}

	DCB serialParams = { 0 };
	serialParams.DCBlength = sizeof(serialParams);

	if (!GetCommState(serial, &serialParams)) {
		closeSerial(serial);
		return INVALID_HANDLE_VALUE;
	}

	serialParams.fBinary = true;
	serialParams.fDtrControl = DTR_CONTROL_ENABLE;
	serialParams.fRtsControl = RTS_CONTROL_ENABLE;
	serialParams.fDsrSensitivity = false;
	serialParams.fTXContinueOnXoff = false;
	serialParams.fOutX = true;
	serialParams.fInX = true;
	serialParams.fErrorChar = false;
	serialParams.fNull = false;
	serialParams.fAbortOnError = false;
	serialParams.fOutxCtsFlow = false;
	serialParams.fOutxDsrFlow = false;

	serialParams.BaudRate = CBR_115200;
	serialParams.ByteSize = 8;
	serialParams.StopBits = ONESTOPBIT;
	serialParams.Parity = NOPARITY;
	if (!SetCommState(serial, &serialParams)) {
		closeSerial(serial);
		return INVALID_HANDLE_VALUE;
	}

	// Set timeouts
	COMMTIMEOUTS timeout = { 0 };
	timeout.ReadIntervalTimeout = 50;
	timeout.ReadTotalTimeoutConstant = 50;
	timeout.ReadTotalTimeoutMultiplier = 50;
	timeout.WriteTotalTimeoutConstant = 50;
	timeout.WriteTotalTimeoutMultiplier = 10;

	if (!SetCommTimeouts(serial, &timeout)) {
		closeSerial(serial);
		return INVALID_HANDLE_VALUE;
	}

	return serial;
}

void protobuff::closeSerial(HANDLE serial) {
	if (serial != INVALID_HANDLE_VALUE) {
		CloseHandle(serial);
	}
}

bool protobuff::detectFlipper(HANDLE serial)
{
	if (serial == INVALID_HANDLE_VALUE) {
		return false;
	}

	while (true)
	{
		bool eol = false;
		auto line = ReadLine(serial, CodePage_ANSI, eol);
		
		if (eol) {
			return false;
		}

		if (line == L">: ") {
			return true;
		}
	}

	return false;
}

bool protobuff::loadStartupData(HANDLE serial)
{
	if (serial == INVALID_HANDLE_VALUE) {
		return false;
	}

	clearStartupData();

	WriteLine(serial, L"!\r", CodePage_ANSI);
	while (true)
	{
		bool eol = false;
		auto line = ReadLine(serial, CodePage_ANSI, eol);

		if (line == L">: " || eol) {
			break;
		}

		if (line.GetLength() > 0) {
			strvec params;
			Tokenize(line, params, ":");
			if (params.GetSize() == 2) {
				m_startupData.add(params[0], params[1]);
			}
		}
	}

	return m_startupData.size() > 0;
}

bool protobuff::startRPCSession(HANDLE serial)
{
	if (serial == INVALID_HANDLE_VALUE) {
		return false;
	}

	WriteLine(serial, flipperCLICommandRPC, CodePage_ANSI);
	while (true) {
		bool eol = false;
		auto line = ReadLine(serial, CodePage_ANSI, eol);

		if (line.IsEmpty() && !eol) {
			return true;
		}
	}

	return false;
}

int protobuff::getCommandId()
{
	return ++m_commandId;
}

bool protobuff::rpcSend(PB::Main message, bool hasNext, int commandId)
{
	auto cmdId = (commandId == -1) ? getCommandId() : commandId;

	message.set_command_id(cmdId);
	message.set_command_status(PB::OK);
	message.set_has_next(hasNext);

	if (message.IsInitialized()) {
		DWORD size = message.ByteSizeLong();
		DWORD wr = 0;
		UINT8 varint[20] = { 0 };
		int varintSize = encodeVarint(size, varint);
		bool result = WriteFile(m_serial, varint, varintSize, &wr, NULL);
		if (!result || wr < varintSize) {
			return false;
		}

		char* buf = static_cast<char*>(my_malloc(size));
		message.SerializeToArray(buf, size);
		result = WriteFile(m_serial, buf, size, &wr, NULL);
		if (!result || wr < size) {
			my_free(buf);
			return false;
		}

		my_free(buf);
		return true;
	}
	return false;
}

bool protobuff::rpcSendRead(PB::Main message, PB::Main& received, UINT8* buffer, bool hasNext, int commandId)
{
	rpcSend(message, hasNext, commandId);
	return rpcRead(received, buffer);
}

bool protobuff::rpcRead(PB::Main& received, UINT8* buffer, int commandId)
{
	auto cmdId = (commandId == -1) ? m_commandId : commandId;

	int counter = 0;
	while (true) {
		auto result = readData(received, buffer);
		if (!result) {
			return false;
		}
		if (received.command_id() == cmdId) {
			return true;
		}

		counter++;

		if (counter > 100) {
			return false;
		}
	}
}

int protobuff::encodeVarint(int value, UINT8 *output) {
	size_t outputSize = 0;
	while (value > 127) {
		output[outputSize] = ((uint8_t)(value & 127)) | 128;
		value >>= 7;
		outputSize++;
	}
	output[outputSize++] = ((uint8_t)value) & 127;
	return outputSize;
}

int protobuff::readVariantSize()
{
	DWORD MASK = 0xFFFFFFFF; // was (1 << 32) - 1: undefined behaviour, clang miscompiles it
	DWORD result = 0;
	DWORD shift = 0;
	DWORD r = 0;
	BYTE b = 0;
	DWORD big = 0;
	// A reply can be long in coming: a recursive delete of a big folder keeps
	// the Flipper busy for seconds, longer than the port's read timeouts.
	// Wait for its first byte up to replyTimeout; a port error ends the wait.
	const DWORD replyTimeout = 30000;
	const DWORD started = GetTickCount();
	while (true) {
		BOOL ok = ReadFile(m_serial, &b, sizeof(b), &r, NULL);
		if (r == 0) {
			if (ok && shift == 0 && GetTickCount() - started < replyTimeout)
				continue;
			return 0;
		}
		big = b;
		result += ((big & 0x7F) << shift);

		if ((b & 0x80) != 0x80) {
			result &= MASK;
			return result;
		}
		shift += 7;

		if (shift > 64) {
			return 0;
		}
	}
}

bool protobuff::readData(PB::Main& received, UINT8* buffer)
{
	int size = readVariantSize();
	if (size == 0) {
		return false;
	}

	buffer = static_cast<UINT8*>(my_malloc(size));
	DWORD r = 0;
	ReadFile(m_serial, buffer, size, &r, NULL);
	if (r < size) {
		my_free(buffer);
		return false;
	}

	if (received.ParseFromArray(buffer, size)) {
		return true;
	}
	my_free(buffer);
	return false;
}

simpvec protobuff::availablePorts()
{
	simpvec devices;
	CString queryName;

	for (int i(0); i < 255; i++)
	{
		queryName.Format(L"COM%d", i);
		auto device = static_cast<wchar_t*>(my_malloc(1024));
		int size = QueryDosDevice(queryName, device, 1024);
		if (size != 0) {
			devices.Add(i);
		}
	}
	
	devices.Reverse();
	return devices;
}

void protobuff::clearStartupData()
{
	m_startupData.clear();
}


