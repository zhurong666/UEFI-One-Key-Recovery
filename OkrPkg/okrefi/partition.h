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

#ifndef _PART_H_
#define _PART_H_

#include "biosdisk.h"

#define MAX_NUM_PARTITIONS		64

#define MAX_NUM_VALID_DATA_INFO		5

typedef struct STRUCT_VALID_DATA_INFO
{
	ULONGLONG ullValidDataStartSector;
	ULONGLONG ullValidDataEndSector;
	ULONGLONG ullValidDataTotalSector;
}VALID_DATA_INFO, *PVALID_DATA_INFO;

//extern PARTITION * g_part;
extern DWORD g_dwTotalPartitions;			//所有硬盘的总分区数
extern WIN32_PARTITIONINFO g_Partitions[MAX_NUM_PARTITIONS];//所有硬盘的全部分区信息，如果超过32个，就不支持了
	
typedef INTN FUNCGetData (ULONGLONG sector,ULONGLONG num,VOID *private);

PATTRIBUTE  FindAttribute(PFILE_RECORD_HEADER FileRecord, ATTRIBUTE_TYPE AttrType);
BOOL  FindRun (PNONRESIDENT_ATTRIBUTE attr, ULONGLONG vcn, PULONGLONG lcn, PULONG count);
ULONG RunCount(PBYTE run);
ULONGLONG  RunLCN(PBYTE run);
ULONG  RunLength(PBYTE run);
BOOL  FixupInode(PVOID Inode, DWORD InodeSize);

int  IsUnSupportedPartition(WORD pid);

int  GetPartitionIndex(WORD DiskNumber, DWORD Index);
DWORD  GetPartitionInfo();
void  InitPartition();
 void CleanPartition();
INTN GetData(ULONGLONG sector,ULONGLONG num,VOID *private);

DWORD GetExt3BitmapSector(WIN32_PARTITIONINFO *Partition, DWORD GroupIndex);

int ScanPartitionData(WORD partindex ,FUNCGetData getdatafunc,VOID *private,PBYTE test);

int GetBitmapValidSector(WORD partindex, ULONGLONG *pValidSector);

int GetBitmapValidSectorList(WORD partindex, PVALID_DATA_INFO pValidList, int *piValidListNum);

int GetPartitionNumberOnDisk(int iDiskNum);

#endif
