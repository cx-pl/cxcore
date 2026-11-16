// Generated compatibility declarations for native fallback builds.
typedef enum cxcore_System_IO_FileAttributes {
    cxcore_System_IO_FileAttributes_ReadOnly = 1,
    cxcore_System_IO_FileAttributes_Hidden = 2,
    cxcore_System_IO_FileAttributes_System = 4,
    cxcore_System_IO_FileAttributes_Device = 64,
    cxcore_System_IO_FileAttributes_Directory = 16,
    cxcore_System_IO_FileAttributes_Archive = 32,
    cxcore_System_IO_FileAttributes_Normal = 128,
    cxcore_System_IO_FileAttributes_Temporary = 256,
    cxcore_System_IO_FileAttributes_ReparsePoint = 1024,
    cxcore_System_IO_FileAttributes_Compressed = 2048,
    cxcore_System_IO_FileAttributes_Offline = 4096,
    cxcore_System_IO_FileAttributes_NotContentIndexed = 8192,
    cxcore_System_IO_FileAttributes_Encrypted = 16384
} cxcore_System_IO_FileAttributes;
CX_TYPEINFO_DECL(cxcore_System_IO_FileAttributes);
CX_STATIC_TYPE_DEF(cxcore_System_IO_Path);
CX_STATIC_TYPE_DEF(cxcore_System_IO_File);
CX_STATIC_TYPE_DEF(cxcore_System_IO_Directory);
CX_TYPE_DEF(cxcore_System_IO_FileSystemInfo) {
    struct cxcore_System_Object __base;
    struct cxcore_System_String* _fullName;
    cx_bool _directoryKind;
    cx_bool _initialized;
    cx_bool _exists;
    cx_bool _isReadOnly;
    cxcore_System_IO_FileAttributes _attributes;
    cx_long _length;
    struct cxcore_System_DateTime _creationTimeUtc;
    struct cxcore_System_DateTime _lastAccessTimeUtc;
    struct cxcore_System_DateTime _lastWriteTimeUtc;
};
CX_TYPE_DEF(cxcore_System_IO_DirectoryInfo) {
    struct cxcore_System_IO_FileSystemInfo __base;
};
CX_TYPE_DEF(cxcore_System_IO_FileInfo) {
    struct cxcore_System_IO_FileSystemInfo __base;
};
CX_STATIC_TYPE_DEF(cxcore_System_IO_FileAttributes);
CX_TYPE_DEF(cxcore_System_IO_Stream) {
    struct cxcore_System_Object __base;
};
CX_TYPE_DEF(cxcore_System_IO_TextReader) {
    struct cxcore_System_Object __base;
    cx_bool _hasPendingCharacter;
    cx_int _pendingCharacter;
};
CX_TYPE_DEF(cxcore_System_IO_TextWriter) {
    struct cxcore_System_Object __base;
    struct cxcore_System_String* _newLine;
};
CX_TYPE_DEF(cxcore_System_IO_StringReader) {
    struct cxcore_System_IO_TextReader __base;
    struct cxcore_System_String* _text;
    cx_uint _position;
    cx_bool _disposed;
};
CX_TYPE_DEF(cxcore_System_IO_StringWriter) {
    struct cxcore_System_IO_TextWriter __base;
    struct cxcore_System_StringBuilder* _builder;
    cx_bool _disposed;
};
CX_STATIC_TYPE_DEF(cxcore_System_IO_StreamReader);
CX_STATIC_TYPE_DEF(cxcore_System_IO_StreamWriter);
CX_STATIC_TYPE_DEF(cxcore_System_IO_SearchOption);
CX_TYPE_DEF(cxcore_System_IO_DirectoryEnumerator) {
    struct cxcore_System_Object __base;
    cx_ptr _handle;
    struct cxcore_System_String* _path;
    struct cxcore_System_String* _currentName;
    cx_bool _currentIsDirectory;
    cx_bool _currentIsLink;
    cx_bool _finished;
    cx_bool _disposed;
};
CX_STATIC_TYPE_DEF(cxcore_System_IO_DirectoryEntriesEnumerable);
CX_STATIC_TYPE_DEF(cxcore_System_IO_DirectoryEntriesEnumerator);
struct cxcore_System_IO_DirectoryEntriesEnumerable;
struct cxcore_System_IO_DirectoryEntriesEnumerator;
struct cxcore_System_IO_FileStream;
typedef enum cxcore_System_IO_FileAccess {
    cxcore_System_IO_FileAccess_Read,
    cxcore_System_IO_FileAccess_Write,
    cxcore_System_IO_FileAccess_ReadWrite
} cxcore_System_IO_FileAccess;
CX_TYPEINFO_DECL(cxcore_System_IO_FileAccess);
typedef enum cxcore_System_IO_FileMode {
    cxcore_System_IO_FileMode_CreateNew,
    cxcore_System_IO_FileMode_Create,
    cxcore_System_IO_FileMode_Open,
    cxcore_System_IO_FileMode_OpenOrCreate,
    cxcore_System_IO_FileMode_Truncate,
    cxcore_System_IO_FileMode_Append
} cxcore_System_IO_FileMode;
CX_TYPEINFO_DECL(cxcore_System_IO_FileMode);
typedef enum cxcore_System_IO_FileShare {
    cxcore_System_IO_FileShare_None = 0,
    cxcore_System_IO_FileShare_Read = 1,
    cxcore_System_IO_FileShare_Write = 2,
    cxcore_System_IO_FileShare_Delete = 4
} cxcore_System_IO_FileShare;
CX_TYPEINFO_DECL(cxcore_System_IO_FileShare);
typedef enum cxcore_System_IO_SearchOption {
    cxcore_System_IO_SearchOption_TopDirectoryOnly,
    cxcore_System_IO_SearchOption_AllDirectories
} cxcore_System_IO_SearchOption;
CX_TYPEINFO_DECL(cxcore_System_IO_SearchOption);
typedef enum cxcore_System_IO_SeekOrigin {
    cxcore_System_IO_SeekOrigin_Begin,
    cxcore_System_IO_SeekOrigin_Current,
    cxcore_System_IO_SeekOrigin_End
} cxcore_System_IO_SeekOrigin;
CX_TYPEINFO_DECL(cxcore_System_IO_SeekOrigin);
CX_TYPE_DEF(cxcore_System_ArgumentException) {
    struct cxcore_System_Exception __base;
    struct cxcore_System_String* _paramName;
};
CX_TYPE_DEF(cxcore_System_ArithmeticException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_Collections_KeyNotFoundException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_DependencyInjection_ServiceProviderDisposalException) {
    struct cxcore_System_Exception __base;
    struct cxcore_System_Collections_List* _errors;
};
CX_TYPE_DEF(cxcore_System_DependencyInjection_ServiceResolutionException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_FormatException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_IO_IOException) {
    struct cxcore_System_Exception __base;
    struct cxcore_System_String* _operation;
    struct cxcore_System_String* _path;
    struct cxcore_System_String* _nativeErrorDomain;
    cx_int _nativeErrorCode;
};
CX_TYPE_DEF(cxcore_System_IO_InvalidDataException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_IndexOutOfRangeException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_InvalidCastException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_InvalidOperationException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_NotImplementedException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_NotSupportedException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_NullReferenceException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_TimeoutException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_UnauthorizedAccessException) {
    struct cxcore_System_Exception __base;
};
CX_TYPE_DEF(cxcore_System_ArgumentNullException) {
    struct cxcore_System_ArgumentException __base;
};
CX_TYPE_DEF(cxcore_System_ArgumentOutOfRangeException) {
    struct cxcore_System_ArgumentException __base;
    struct cxcore_System_Nullable _actualValue;
};
CX_TYPE_DEF(cxcore_System_DivideByZeroException) {
    struct cxcore_System_ArithmeticException __base;
};
CX_TYPE_DEF(cxcore_System_IO_DirectoryNotFoundException) {
    struct cxcore_System_IO_IOException __base;
};
CX_TYPE_DEF(cxcore_System_IO_DriveNotFoundException) {
    struct cxcore_System_IO_IOException __base;
};
CX_TYPE_DEF(cxcore_System_IO_EndOfStreamException) {
    struct cxcore_System_IO_IOException __base;
};
CX_TYPE_DEF(cxcore_System_IO_FileNotFoundException) {
    struct cxcore_System_IO_IOException __base;
    struct cxcore_System_String* _fileName;
};
CX_TYPE_DEF(cxcore_System_IO_PathTooLongException) {
    struct cxcore_System_IO_IOException __base;
};
CX_TYPE_DEF(cxcore_System_ObjectDisposedException) {
    struct cxcore_System_InvalidOperationException __base;
    struct cxcore_System_String* _objectName;
};
CX_TYPE_DEF(cxcore_System_OverflowException) {
    struct cxcore_System_ArithmeticException __base;
};
CX_API cx_bool cxcore_System_IO_Directory_Exists(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_IO_DirectoryInfo* cxcore_System_IO_Directory_CreateDirectory(
    struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_Directory_Delete(
    struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_Directory_Delete__2(
    struct cxcore_System_String* path,
    cx_bool recursive
);
CX_API void cxcore_System_IO_Directory_Move(
    struct cxcore_System_String* source,
    struct cxcore_System_String* destination
);
CX_API struct cxcore_System_String* cxcore_System_IO_Directory_GetCurrentDirectory();
CX_API void cxcore_System_IO_Directory_SetCurrentDirectory(
    struct cxcore_System_String* path
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateFiles(
    struct cxcore_System_String* path
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateFiles__2(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateFiles__3(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateDirectories(
    struct cxcore_System_String* path
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateDirectories__2(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateDirectories__3(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateFileSystemEntries(
    struct cxcore_System_String* path
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateFileSystemEntries__2(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern
);
CX_API struct cx_iface_ref cxcore_System_IO_Directory_EnumerateFileSystemEntries__3(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetFiles(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetFiles__2(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetFiles__3(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetDirectories(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetDirectories__2(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetDirectories__3(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetFileSystemEntries(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetFileSystemEntries__2(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_Directory_GetFileSystemEntries__3(
    struct cxcore_System_String* path,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cxcore_System_IO_DirectoryInfo* cxcore_System_IO_Directory_GetParent(
    struct cxcore_System_String* path
);
CX_API cx_bool cxcore_System_IO_File_Exists(
    struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_File_Delete(
    struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_File_Copy(
    struct cxcore_System_String* source,
    struct cxcore_System_String* destination
);
CX_API void cxcore_System_IO_File_Copy__2(
    struct cxcore_System_String* source,
    struct cxcore_System_String* destination,
    cx_bool overwrite
);
CX_API void cxcore_System_IO_File_Move(
    struct cxcore_System_String* source,
    struct cxcore_System_String* destination
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_File_Create(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_File_Open(
    struct cxcore_System_String* path,
    cxcore_System_IO_FileMode mode
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_File_Open__2(
    struct cxcore_System_String* path,
    cxcore_System_IO_FileMode mode,
    cxcore_System_IO_FileAccess access
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_File_Open__3(
    struct cxcore_System_String* path,
    cxcore_System_IO_FileMode mode,
    cxcore_System_IO_FileAccess access,
    cxcore_System_IO_FileShare share
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_File_OpenRead(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_File_OpenWrite(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_File_ReadAllBytes(
    struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_File_WriteAllBytes(
    struct cxcore_System_String* path,
    struct cxcore_System_Collections_Array* bytes
);
CX_API struct cxcore_System_String* cxcore_System_IO_File_ReadAllText(
    struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_File_WriteAllText(
    struct cxcore_System_String* path,
    struct cxcore_System_String* contents
);
CX_API void cxcore_System_IO_File_AppendAllText(
    struct cxcore_System_String* path,
    struct cxcore_System_String* contents
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_File_ReadAllLines(
    struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_File_WriteAllLines(
    struct cxcore_System_String* path,
    struct cxcore_System_Collections_Array* lines
);
CX_API void cxcore_System_IO_File_AppendAllLines(
    struct cxcore_System_String* path,
    struct cxcore_System_Collections_Array* lines
);
CX_API struct cx_iface_ref cxcore_System_IO_File_ReadLines(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_FileSystemInfo_FullName___const_get(
    const struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API struct cxcore_System_String* cxcore_System_IO_FileSystemInfo_Name___const_get(
    const struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API cx_bool cxcore_System_IO_FileSystemInfo_Exists___get(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API cxcore_System_IO_FileAttributes cxcore_System_IO_FileSystemInfo_Attributes___get(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API cx_bool cxcore_System_IO_FileSystemInfo_IsReadOnly___get(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API struct cxcore_System_DateTime cxcore_System_IO_FileSystemInfo_CreationTimeUtc___get(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API struct cxcore_System_DateTime cxcore_System_IO_FileSystemInfo_LastAccessTimeUtc___get(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API void cxcore_System_IO_FileSystemInfo_LastAccessTimeUtc___set(
    struct cxcore_System_IO_FileSystemInfo* __this,
    struct cxcore_System_DateTime value    
);
CX_API struct cxcore_System_DateTime cxcore_System_IO_FileSystemInfo_LastWriteTimeUtc___get(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API void cxcore_System_IO_FileSystemInfo_LastWriteTimeUtc___set(
    struct cxcore_System_IO_FileSystemInfo* __this,
    struct cxcore_System_DateTime value    
);
CX_API void cxcore_System_IO_FileSystemInfo_Refresh(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API void cxcore_System_IO_FileSystemInfo_SetReadOnly(
    struct cxcore_System_IO_FileSystemInfo* __this,
    cx_bool value
);
CX_API void cxcore_System_IO_FileSystemInfo_Delete(
    struct cxcore_System_IO_FileSystemInfo* __this    
);
CX_API cx_char cxcore_System_IO_Path_DirectorySeparatorChar___const_get();
CX_API cx_char cxcore_System_IO_Path_AltDirectorySeparatorChar___const_get();
CX_API cx_char cxcore_System_IO_Path_PathSeparator___const_get();
CX_API cx_char cxcore_System_IO_Path_VolumeSeparatorChar___const_get();
CX_API struct cxcore_System_String* cxcore_System_IO_Path_Combine(
    struct cxcore_System_String* path1,
    struct cxcore_System_String* path2
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_Join(
    struct cxcore_System_String* path1,
    struct cxcore_System_String* path2
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetFullPath(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetFullPath__2(
    struct cxcore_System_String* path,
    struct cxcore_System_String* basePath
);
CX_API cx_bool cxcore_System_IO_Path_IsPathRooted(
    struct cxcore_System_String* path
);
CX_API cx_bool cxcore_System_IO_Path_IsPathFullyQualified(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetFileName(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetFileNameWithoutExtension(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetDirectoryName(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetExtension(
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_ChangeExtension(
    struct cxcore_System_String* path,
    struct cxcore_System_String* newExtension
);
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetTempPath();
CX_API struct cxcore_System_String* cxcore_System_IO_Path_GetTempFileName();
CX_API void cxcore_System_Threading_Tasks_ReusableValueTaskSource_SetException__2(
    struct cxcore_System_Threading_Tasks_ReusableValueTaskSource* __this,
    cx_uint version,
    struct cxcore_System_Exception* exception
);
CX_API void cxcore_System_ArgumentException___constructor(
    struct cxcore_System_ArgumentException* __this    
);
CX_API void cxcore_System_ArgumentException___constructor__4(
    struct cxcore_System_ArgumentException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* paramName,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_ArithmeticException___constructor(
    struct cxcore_System_ArithmeticException* __this    
);
CX_API void cxcore_System_ArithmeticException___constructor__2(
    struct cxcore_System_ArithmeticException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_ArithmeticException___constructor__3(
    struct cxcore_System_ArithmeticException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_Collections_KeyNotFoundException___constructor(
    struct cxcore_System_Collections_KeyNotFoundException* __this    
);
CX_API void cxcore_System_Collections_KeyNotFoundException___constructor__2(
    struct cxcore_System_Collections_KeyNotFoundException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_Collections_KeyNotFoundException___constructor__3(
    struct cxcore_System_Collections_KeyNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API cx_uint cxcore_System_DependencyInjection_ServiceProviderDisposalException_ErrorCount___const_get(
    const struct cxcore_System_DependencyInjection_ServiceProviderDisposalException* __this    
);
CX_API struct cxcore_System_Exception* cxcore_System_DependencyInjection_ServiceProviderDisposalException_GetError(
    const struct cxcore_System_DependencyInjection_ServiceProviderDisposalException* __this,
    cx_uint index
);
CX_API void cxcore_System_DependencyInjection_ServiceProviderDisposalException___constructor(
    struct cxcore_System_DependencyInjection_ServiceProviderDisposalException* __this,
    struct cxcore_System_Collections_List* errors
);
CX_API void cxcore_System_DependencyInjection_ServiceResolutionException___constructor(
    struct cxcore_System_DependencyInjection_ServiceResolutionException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_FormatException___constructor__3(
    struct cxcore_System_FormatException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_DirectoryInfo___constructor(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_IO_DirectoryInfo* cxcore_System_IO_DirectoryInfo_Parent___const_get(
    const struct cxcore_System_IO_DirectoryInfo* __this    
);
CX_API struct cxcore_System_IO_DirectoryInfo* cxcore_System_IO_DirectoryInfo_Create(
    struct cxcore_System_IO_DirectoryInfo* __this    
);
CX_API void cxcore_System_IO_DirectoryInfo_Delete(
    struct cxcore_System_IO_DirectoryInfo* __this    
);
CX_API void cxcore_System_IO_DirectoryInfo_Delete__2(
    struct cxcore_System_IO_DirectoryInfo* __this,
    cx_bool recursive
);
CX_API void cxcore_System_IO_DirectoryInfo_MoveTo(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* destination
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_DirectoryInfo_GetFiles(
    struct cxcore_System_IO_DirectoryInfo* __this    
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_DirectoryInfo_GetFiles__2(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_DirectoryInfo_GetFiles__3(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_DirectoryInfo_GetDirectories(
    struct cxcore_System_IO_DirectoryInfo* __this    
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_DirectoryInfo_GetDirectories__2(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern
);
CX_API struct cxcore_System_Collections_Array* cxcore_System_IO_DirectoryInfo_GetDirectories__3(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cx_iface_ref cxcore_System_IO_DirectoryInfo_EnumerateFiles(
    struct cxcore_System_IO_DirectoryInfo* __this    
);
CX_API struct cx_iface_ref cxcore_System_IO_DirectoryInfo_EnumerateFiles__2(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern
);
CX_API struct cx_iface_ref cxcore_System_IO_DirectoryInfo_EnumerateFiles__3(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API struct cx_iface_ref cxcore_System_IO_DirectoryInfo_EnumerateDirectories(
    struct cxcore_System_IO_DirectoryInfo* __this    
);
CX_API struct cx_iface_ref cxcore_System_IO_DirectoryInfo_EnumerateDirectories__2(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern
);
CX_API struct cx_iface_ref cxcore_System_IO_DirectoryInfo_EnumerateDirectories__3(
    struct cxcore_System_IO_DirectoryInfo* __this,
    struct cxcore_System_String* searchPattern,
    cxcore_System_IO_SearchOption searchOption
);
CX_API void cxcore_System_IO_FileInfo___constructor(
    struct cxcore_System_IO_FileInfo* __this,
    struct cxcore_System_String* path
);
CX_API struct cxcore_System_String* cxcore_System_IO_FileInfo_Extension___const_get(
    const struct cxcore_System_IO_FileInfo* __this    
);
CX_API cx_bool cxcore_System_IO_FileInfo_Exists___const_get(
    const struct cxcore_System_IO_FileInfo* __this    
);
CX_API cx_long cxcore_System_IO_FileInfo_Length___get(
    struct cxcore_System_IO_FileInfo* __this    
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_FileInfo_OpenRead(
    struct cxcore_System_IO_FileInfo* __this    
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_FileInfo_OpenWrite(
    struct cxcore_System_IO_FileInfo* __this    
);
CX_API struct cxcore_System_IO_FileStream* cxcore_System_IO_FileInfo_Create(
    struct cxcore_System_IO_FileInfo* __this    
);
CX_API struct cxcore_System_IO_FileInfo* cxcore_System_IO_FileInfo_CopyTo(
    struct cxcore_System_IO_FileInfo* __this,
    struct cxcore_System_String* destination
);
CX_API struct cxcore_System_IO_FileInfo* cxcore_System_IO_FileInfo_CopyTo__2(
    struct cxcore_System_IO_FileInfo* __this,
    struct cxcore_System_String* destination,
    cx_bool overwrite
);
CX_API void cxcore_System_IO_FileInfo_MoveTo(
    struct cxcore_System_IO_FileInfo* __this,
    struct cxcore_System_String* destination
);
CX_API void cxcore_System_IO_FileInfo_Delete(
    struct cxcore_System_IO_FileInfo* __this    
);
CX_API void cxcore_System_IO_FileStream___constructor(
    struct cxcore_System_IO_FileStream* __this,
    struct cxcore_System_String* path,
    cxcore_System_IO_FileMode mode,
    cxcore_System_IO_FileAccess access
);
CX_API void cxcore_System_IO_FileStream___constructor__2(
    struct cxcore_System_IO_FileStream* __this,
    struct cxcore_System_String* path,
    cxcore_System_IO_FileMode mode,
    cxcore_System_IO_FileAccess access,
    cxcore_System_IO_FileShare share
);
CX_API cx_bool cxcore_System_IO_FileStream_CanRead___get(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API cx_bool cxcore_System_IO_FileStream_CanWrite___get(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API cx_bool cxcore_System_IO_FileStream_CanSeek___get(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API cx_long cxcore_System_IO_FileStream_Length___get(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API cx_long cxcore_System_IO_FileStream_Position___get(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API void cxcore_System_IO_FileStream_Position___set(
    struct cxcore_System_IO_FileStream* __this,
    cx_long value    
);
CX_API void cxcore_System_IO_FileStream_Flush(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API cx_int cxcore_System_IO_FileStream_Read(
    struct cxcore_System_IO_FileStream* __this,
    struct cxcore_System_Collections_Array* buffer,
    cx_uint offset,
    cx_uint count
);
CX_API void cxcore_System_IO_FileStream_Write(
    struct cxcore_System_IO_FileStream* __this,
    struct cxcore_System_Collections_Array* buffer,
    cx_uint offset,
    cx_uint count
);
CX_API cx_long cxcore_System_IO_FileStream_Seek(
    struct cxcore_System_IO_FileStream* __this,
    cx_long offset,
    cxcore_System_IO_SeekOrigin origin
);
CX_API void cxcore_System_IO_FileStream_SetLength(
    struct cxcore_System_IO_FileStream* __this,
    cx_long value
);
CX_API cx_int cxcore_System_IO_FileStream_ReadByte(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API void cxcore_System_IO_FileStream_WriteByte(
    struct cxcore_System_IO_FileStream* __this,
    cx_byte value
);
CX_API void cxcore_System_IO_FileStream_Dispose(
    struct cxcore_System_IO_FileStream* __this    
);
CX_API struct cxcore_System_String* cxcore_System_IO_IOException_Operation___const_get(
    const struct cxcore_System_IO_IOException* __this    
);
CX_API struct cxcore_System_String* cxcore_System_IO_IOException_Path___const_get(
    const struct cxcore_System_IO_IOException* __this    
);
CX_API struct cxcore_System_String* cxcore_System_IO_IOException_NativeErrorDomain___const_get(
    const struct cxcore_System_IO_IOException* __this    
);
CX_API cx_int cxcore_System_IO_IOException_NativeErrorCode___const_get(
    const struct cxcore_System_IO_IOException* __this    
);
CX_API void cxcore_System_IO_IOException___constructor(
    struct cxcore_System_IO_IOException* __this    
);
CX_API void cxcore_System_IO_IOException___constructor__2(
    struct cxcore_System_IO_IOException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IO_IOException___constructor__3(
    struct cxcore_System_IO_IOException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_IOException___constructor__4(
    struct cxcore_System_IO_IOException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* operation,
    const struct cxcore_System_String* path,
    const struct cxcore_System_String* nativeErrorDomain,
    cx_int nativeErrorCode,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_IOException___constructor__5(
    struct cxcore_System_IO_IOException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* operation,
    const struct cxcore_System_String* path,
    const struct cxcore_System_String* nativeErrorDomain,
    cx_int nativeErrorCode
);
CX_API void cxcore_System_IO_InvalidDataException___constructor(
    struct cxcore_System_IO_InvalidDataException* __this    
);
CX_API void cxcore_System_IO_InvalidDataException___constructor__2(
    struct cxcore_System_IO_InvalidDataException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IO_InvalidDataException___constructor__3(
    struct cxcore_System_IO_InvalidDataException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IndexOutOfRangeException___constructor__2(
    struct cxcore_System_IndexOutOfRangeException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IndexOutOfRangeException___constructor__3(
    struct cxcore_System_IndexOutOfRangeException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_InvalidCastException___constructor__3(
    struct cxcore_System_InvalidCastException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_InvalidOperationException___constructor(
    struct cxcore_System_InvalidOperationException* __this    
);
CX_API void cxcore_System_InvalidOperationException___constructor__3(
    struct cxcore_System_InvalidOperationException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_NotImplementedException___constructor(
    struct cxcore_System_NotImplementedException* __this    
);
CX_API void cxcore_System_NotImplementedException___constructor__2(
    struct cxcore_System_NotImplementedException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_NotImplementedException___constructor__3(
    struct cxcore_System_NotImplementedException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_NotSupportedException___constructor(
    struct cxcore_System_NotSupportedException* __this    
);
CX_API void cxcore_System_NotSupportedException___constructor__2(
    struct cxcore_System_NotSupportedException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_NotSupportedException___constructor__3(
    struct cxcore_System_NotSupportedException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_NullReferenceException___constructor__3(
    struct cxcore_System_NullReferenceException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_Threading_Tasks_OperationCanceledException___constructor__3(
    struct cxcore_System_Threading_Tasks_OperationCanceledException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_Threading_Tasks_OperationCanceledException___constructor__4(
    struct cxcore_System_Threading_Tasks_OperationCanceledException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_Threading_Tasks_OperationCanceledException___constructor__5(
    struct cxcore_System_Threading_Tasks_OperationCanceledException* __this,
    const struct cxcore_System_String* message,
    struct cxcore_System_Threading_Tasks_CancellationToken cancellationToken
);
CX_API void cxcore_System_Threading_Tasks_OperationCanceledException___constructor__6(
    struct cxcore_System_Threading_Tasks_OperationCanceledException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException,
    struct cxcore_System_Threading_Tasks_CancellationToken cancellationToken
);
CX_API void cxcore_System_TimeoutException___constructor(
    struct cxcore_System_TimeoutException* __this    
);
CX_API void cxcore_System_TimeoutException___constructor__2(
    struct cxcore_System_TimeoutException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_TimeoutException___constructor__3(
    struct cxcore_System_TimeoutException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_UnauthorizedAccessException___constructor(
    struct cxcore_System_UnauthorizedAccessException* __this    
);
CX_API void cxcore_System_UnauthorizedAccessException___constructor__2(
    struct cxcore_System_UnauthorizedAccessException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_UnauthorizedAccessException___constructor__3(
    struct cxcore_System_UnauthorizedAccessException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_ArgumentNullException___constructor(
    struct cxcore_System_ArgumentNullException* __this    
);
CX_API void cxcore_System_ArgumentNullException___constructor__2(
    struct cxcore_System_ArgumentNullException* __this,
    const struct cxcore_System_String* paramName
);
CX_API void cxcore_System_ArgumentNullException___constructor__4(
    struct cxcore_System_ArgumentNullException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* paramName,
    const struct cxcore_System_Exception* innerException
);
CX_API struct cxcore_System_Nullable cxcore_System_ArgumentOutOfRangeException_ActualValue___const_get(
    const struct cxcore_System_ArgumentOutOfRangeException* __this    
);
CX_API void cxcore_System_ArgumentOutOfRangeException___constructor(
    struct cxcore_System_ArgumentOutOfRangeException* __this    
);
CX_API void cxcore_System_ArgumentOutOfRangeException___constructor__2(
    struct cxcore_System_ArgumentOutOfRangeException* __this,
    const struct cxcore_System_String* paramName
);
CX_API void cxcore_System_ArgumentOutOfRangeException___constructor__4(
    struct cxcore_System_ArgumentOutOfRangeException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* paramName,
    const struct cxcore_System_Object* actualValue
);
CX_API void cxcore_System_ArgumentOutOfRangeException___constructor__5(
    struct cxcore_System_ArgumentOutOfRangeException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* paramName,
    const struct cxcore_System_Object* actualValue,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_DivideByZeroException___constructor__3(
    struct cxcore_System_DivideByZeroException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_DirectoryNotFoundException___constructor(
    struct cxcore_System_IO_DirectoryNotFoundException* __this    
);
CX_API void cxcore_System_IO_DirectoryNotFoundException___constructor__2(
    struct cxcore_System_IO_DirectoryNotFoundException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IO_DirectoryNotFoundException___constructor__3(
    struct cxcore_System_IO_DirectoryNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_DirectoryNotFoundException___constructor__4(
    struct cxcore_System_IO_DirectoryNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_DirectoryNotFoundException___constructor__5(
    struct cxcore_System_IO_DirectoryNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* path,
    const struct cxcore_System_String* operation,
    const struct cxcore_System_String* nativeErrorDomain,
    cx_int nativeErrorCode
);
CX_API void cxcore_System_IO_DriveNotFoundException___constructor(
    struct cxcore_System_IO_DriveNotFoundException* __this    
);
CX_API void cxcore_System_IO_DriveNotFoundException___constructor__2(
    struct cxcore_System_IO_DriveNotFoundException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IO_DriveNotFoundException___constructor__3(
    struct cxcore_System_IO_DriveNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_DriveNotFoundException___constructor__4(
    struct cxcore_System_IO_DriveNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_EndOfStreamException___constructor(
    struct cxcore_System_IO_EndOfStreamException* __this    
);
CX_API void cxcore_System_IO_EndOfStreamException___constructor__2(
    struct cxcore_System_IO_EndOfStreamException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IO_EndOfStreamException___constructor__3(
    struct cxcore_System_IO_EndOfStreamException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API struct cxcore_System_String* cxcore_System_IO_FileNotFoundException_FileName___const_get(
    const struct cxcore_System_IO_FileNotFoundException* __this    
);
CX_API void cxcore_System_IO_FileNotFoundException___constructor(
    struct cxcore_System_IO_FileNotFoundException* __this    
);
CX_API void cxcore_System_IO_FileNotFoundException___constructor__2(
    struct cxcore_System_IO_FileNotFoundException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IO_FileNotFoundException___constructor__3(
    struct cxcore_System_IO_FileNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_FileNotFoundException___constructor__4(
    struct cxcore_System_IO_FileNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* fileName
);
CX_API void cxcore_System_IO_FileNotFoundException___constructor__5(
    struct cxcore_System_IO_FileNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* fileName,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_FileNotFoundException___constructor__6(
    struct cxcore_System_IO_FileNotFoundException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* fileName,
    const struct cxcore_System_String* operation,
    const struct cxcore_System_String* nativeErrorDomain,
    cx_int nativeErrorCode
);
CX_API void cxcore_System_IO_PathTooLongException___constructor(
    struct cxcore_System_IO_PathTooLongException* __this    
);
CX_API void cxcore_System_IO_PathTooLongException___constructor__2(
    struct cxcore_System_IO_PathTooLongException* __this,
    const struct cxcore_System_String* message
);
CX_API void cxcore_System_IO_PathTooLongException___constructor__3(
    struct cxcore_System_IO_PathTooLongException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_IO_PathTooLongException___constructor__4(
    struct cxcore_System_IO_PathTooLongException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* path
);
CX_API void cxcore_System_IO_PathTooLongException___constructor__5(
    struct cxcore_System_IO_PathTooLongException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* path,
    const struct cxcore_System_String* operation,
    const struct cxcore_System_String* nativeErrorDomain,
    cx_int nativeErrorCode
);
CX_API void cxcore_System_ObjectDisposedException___constructor(
    struct cxcore_System_ObjectDisposedException* __this    
);
CX_API void cxcore_System_ObjectDisposedException___constructor__2(
    struct cxcore_System_ObjectDisposedException* __this,
    const struct cxcore_System_String* objectName
);
CX_API void cxcore_System_ObjectDisposedException___constructor__4(
    struct cxcore_System_ObjectDisposedException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_String* objectName,
    const struct cxcore_System_Exception* innerException
);
CX_API void cxcore_System_OverflowException___constructor__3(
    struct cxcore_System_OverflowException* __this,
    const struct cxcore_System_String* message,
    const struct cxcore_System_Exception* innerException
);
extern cx_ptr cxcore_System_IO_DirectoryEnumerator_OpenNative(
    struct cxcore_System_String* path
);
extern cx_bool cxcore_System_IO_DirectoryEnumerator_MoveNextNative(
    cx_ptr handle,
    struct cxcore_System_String* path,
    struct cxcore_System_IO_DirectoryEnumerator* owner
);
extern void cxcore_System_IO_DirectoryEnumerator_CloseNative(
    cx_ptr handle,
    struct cxcore_System_String* path
);
extern void cxcore_System_IO_FileSystemInfo_RefreshNative(
    struct cxcore_System_String* path,
    struct cxcore_System_IO_FileSystemInfo* owner
);
extern void cxcore_System_IO_FileSystemInfo_SetTimestampNative(
    struct cxcore_System_String* path,
    cx_bool directoryKind,
    cx_int timeKind,
    cx_long milliseconds
);
extern void cxcore_System_IO_FileSystemInfo_SetReadOnlyNative(
    struct cxcore_System_String* path,
    cx_bool directoryKind,
    cx_bool readOnly
);
extern cx_bool cxcore_System_IO_DirectoryEntriesEnumerator_IsCaseSensitiveNative();
extern void cxcore_System_IO_DirectoryEntriesEnumerator___constructor(
    struct cxcore_System_IO_DirectoryEntriesEnumerator* __this,
    struct cxcore_System_String* path,
    struct cxcore_System_String* pattern,
    cx_int kind,
    cx_bool recursive
);
