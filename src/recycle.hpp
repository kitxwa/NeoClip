#pragma once
#include "runtime.hpp"
#include <shobjidl.h>
#include <wrl/client.h>
namespace recycle {
inline bool ordinary(const fs::path& file){
 auto flags=GetFileAttributesW(file.c_str());
 return flags!=INVALID_FILE_ATTRIBUTES&&!(flags&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
}
// No DeleteFile fallback if the Shell cannot recycle this item.
inline bool send(const fs::path& file){
 using Microsoft::WRL::ComPtr;
 if(!ordinary(file)||GetDriveTypeW(file.root_path().c_str())!=DRIVE_FIXED)return false;
 ComPtr<IFileOperation> op;
 ComPtr<IShellItem> item;
 if(FAILED(CoCreateInstance(CLSID_FileOperation,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(op.GetAddressOf()))))return false;
 if(FAILED(SHCreateItemFromParsingName(file.c_str(),nullptr,IID_PPV_ARGS(item.GetAddressOf()))))return false;
 constexpr DWORD recycleOnDelete=0x00080000;
 if(FAILED(op->SetOperationFlags(FOF_NO_UI|FOF_ALLOWUNDO|recycleOnDelete))||
    FAILED(op->DeleteItem(item.Get(),nullptr))||FAILED(op->PerformOperations()))return false;
 BOOL aborted=TRUE;
 if(FAILED(op->GetAnyOperationsAborted(&aborted))||aborted)return false;
 std::error_code ec;
 return !fs::exists(file,ec)&&!ec;
}
}
