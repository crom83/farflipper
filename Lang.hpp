#ifndef lang_hpp
#define lang_hpp

enum
{
	MTitle,

	MOk,
	MCancel,
	MYes,
	MNo,
	MAlwaysYes,
	MAlwaysNo,
	MRetry,
	MSkip,

	//Config
	MConfTitle,

	MConfAddToDisk,
	MConfAddToDiskLabel,
	MConfPrefix,
  
	MConfGetTimestamp,

	MError,
	MDeviceNotFound,
	
	MFrom,
	MTo,
	MProgress,
	MTotal,
	MFiles,
	MBytes,

	MGetFile,
	MPutFile,
	MDelFile,
	MCreateDir,
	MMoveFile,
	MRenameFile,
	MCopyFile,
	MScanDirectory,

	MBreakWarn,

	MDirName,
	MCopyTitle,
	MCopyDest,
	MRenameFileDest,
	MCopyFileDest,
	MCopyWarnIfExists,
	MCopyError,
	MDeleteTitle,
	MDeleteWarn,
	MCopyDeleteError,

	MWarningTitle,

	MErrNoReply,
	MErrLocalRead,
	MErrLocalWrite,
	MErrBusy,
	MErrStorageNotReady,
	MErrExist,
	MErrNotExist,
	MErrInvalidParam,
	MErrDenied,
	MErrInvalidName,
	MErrInternal,
	MErrNotImplemented,
	MErrAlreadyOpen,
	MErrDirNotEmpty,
	MErrFlipper
};

#endif