// ==========================================================================
//  Made by "broskie38." on unknowncheats !!
// ==========================================================================

#pragma once

#include <ntifs.h>
#include <ntddk.h>

typedef NTSTATUS (NTAPI* fnRtlCreateSecurityDescriptor)(PSECURITY_DESCRIPTOR, ULONG);
typedef NTSTATUS (NTAPI* fnRtlSetDaclSecurityDescriptor)(PSECURITY_DESCRIPTOR, BOOLEAN, PACL, BOOLEAN);
typedef VOID (NTAPI* fnRtlInitUnicodeString)(PUNICODE_STRING, PCWSTR);
typedef NTSTATUS (NTAPI* fnPsCreateSystemThread)(PHANDLE, ULONG, POBJECT_ATTRIBUTES, HANDLE, PCLIENT_ID, PKSTART_ROUTINE, PVOID);
typedef VOID (NTAPI* fnPsTerminateSystemThread)(NTSTATUS);
typedef PEPROCESS (NTAPI* fnIoGetCurrentProcess)(VOID);
typedef NTSTATUS (NTAPI* fnObReferenceObjectByHandle)(HANDLE, ACCESS_MASK, POBJECT_TYPE, KPROCESSOR_MODE, PVOID*, POBJECT_HANDLE_INFORMATION);
typedef VOID (NTAPI* fnObfDereferenceObject)(PVOID);
typedef NTSTATUS (NTAPI* fnZwClose)(HANDLE);
typedef NTSTATUS (NTAPI* fnZwCreateSection)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PLARGE_INTEGER, ULONG, ULONG, HANDLE);
typedef NTSTATUS (NTAPI* fnMmMapViewInSystemSpace)(PVOID, PVOID*, PSIZE_T);
typedef NTSTATUS (NTAPI* fnMmUnmapViewInSystemSpace)(PVOID);
typedef NTSTATUS (NTAPI* fnPsLookupProcessByProcessId)(HANDLE, PEPROCESS*);
typedef NTSTATUS (NTAPI* fnZwCreateEvent)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, EVENT_TYPE, BOOLEAN);
typedef NTSTATUS (NTAPI* fnZwWaitForSingleObject)(HANDLE, BOOLEAN, PLARGE_INTEGER);
typedef NTSTATUS (NTAPI* fnZwSetEvent)(HANDLE, PLONG);
typedef PPEB (NTAPI* fnPsGetProcessPeb)(PEPROCESS);
typedef PVOID (NTAPI* fnPsGetProcessSectionBaseAddress)(PEPROCESS);
typedef NTSTATUS (NTAPI* fnMmCopyVirtualMemory)(PEPROCESS, PVOID, PEPROCESS, PVOID, SIZE_T, KPROCESSOR_MODE, PSIZE_T);
typedef BOOLEAN (NTAPI* fnMmIsAddressValid)(PVOID);
typedef LONG (NTAPI* fnKeSetEvent)(PVOID, KPRIORITY, BOOLEAN);
typedef NTSTATUS (NTAPI* fnKeWaitForSingleObject)(PVOID, KWAIT_REASON, KPROCESSOR_MODE, BOOLEAN, PLARGE_INTEGER);

extern fnRtlCreateSecurityDescriptor rtlCreateSecurityDescriptor;
extern fnRtlSetDaclSecurityDescriptor rtlSetDaclSecurityDescriptor;
extern fnRtlInitUnicodeString rtlInitUnicodeString;
extern fnPsCreateSystemThread psCreateSystemThread;
extern fnPsTerminateSystemThread psTerminateSystemThread;
extern fnIoGetCurrentProcess ioGetCurrentProcess;
extern fnObReferenceObjectByHandle obReferenceObjectByHandle;
extern fnObfDereferenceObject obfDereferenceObject;
extern fnZwClose zwClose;
extern fnZwCreateSection zwCreateSection;
extern fnMmMapViewInSystemSpace mmMapViewInSystemSpace;
extern fnMmUnmapViewInSystemSpace mmUnmapViewInSystemSpace;
extern fnPsLookupProcessByProcessId psLookupProcessByProcessId;
extern fnZwCreateEvent zwCreateEvent;
extern fnZwWaitForSingleObject zwWaitForSingleObject;
extern fnZwSetEvent zwSetEvent;
extern fnPsGetProcessPeb psGetProcessPeb;
extern fnPsGetProcessSectionBaseAddress psGetProcessSectionBaseAddress;
extern fnMmCopyVirtualMemory mmCopyVirtualMemory;
extern fnMmIsAddressValid mmIsAddressValid;
extern fnKeSetEvent keSetEvent;
extern fnKeWaitForSingleObject keWaitForSingleObject;

bool resolveAll();
