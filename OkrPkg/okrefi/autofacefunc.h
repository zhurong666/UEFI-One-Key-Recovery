/**
* Copyright (c) 2022-present Lenovo
*
* This program/include file is free software; you can redistribute it and/or
* modify it under the terms of the GNU General Public License as published
* by the Free Software Foundation; either version 2 of the License, or
* (at your option) any later version.
*
* This program/include file is distributed in the hope that it will be
* useful, but WITHOUT ANY WARRANTY; without even the implied warranty
* of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
* GNU General Public License for more details.
*
* You should have received a copy of the GNU General Public License
* along with this program (in the main directory of the NTFS-3G
* distribution in the file COPYING); if not, write to the Free Software
* Foundation,Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
**/

#ifndef _OKR_AUTOFACEFUNC_H_
#define _OKR_AUTOFACEFUNC_H_

#include "commondef.h"

#define LENOVO_BACKUP_RESTORE_NAME	L"OKRFunKey"
#define LENOVO_DM_VARIABLE \
{ \
	 0x27A0192B, 0xF890, 0x43E7, { 0xAD, 0xBE, 0xE9, 0x37, 0x2A, 0x64, 0x5E, 0x6 }\
}

typedef struct _LENOVO_BACKUP_RESTORE_DATA {
	BYTE    VariableData;
} LENOVO_BACKUP_RESTORE_DATA;

BOOL GetAutoFuncFlagFromBIOS(BYTE* value);
BOOL GetAutoFuncFlagFromConfigFile(BYTE* value);

void ClearAutoFuncFlagInBIOS();
void ClearAutoFuncFlagInConfigFile();
BOOL AutoBRHasFactoryBackup(int* iLenovoPart);
BOOL AutoBRDetectAvailableDataPartition(int* iAvailablePartIndex, BOOL* bHasBitLocker, BOOL* available);
BOOL IsPartHasEnoughSpace(int iPartIndex);
void SaveAutoBackupFileLocation(int iBackupPartIndex);
void DeletePreAutoBackupFile();
BOOL DetectRestoreImge(WORD* recoverfilepartindex, DWORD* backupfileID);
BOOL GetAutoBackupLocationFromConfigFile(CHAR8* disksn, ULONGLONG* BootBegin, DWORD* Time);
BOOL GetFactoryImageFromLenPart(WORD* recoverfilepartindex, DWORD* backupfileID);
#endif