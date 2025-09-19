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

//getlist.h
#ifndef _GET_LIST_H_
#define _GET_LIST_H_

#ifndef STRUCT_SIZE_D
#define STRUCT_SIZE_D
typedef struct _SIZE_D
{
	DWORD     Begin;					//begin sector
	DWORD     Number;					//block numbers
} SIZE_D, *PSIZE_D;
typedef struct _SIZE_L
{
	ULONGLONG Begin;					//begin sector
	DWORD     Number;					//block numbers
} SIZE_L, *PSIZE_L;
#endif

typedef struct _UNUSED_FILE_DESC_
{
	BYTE	PartitionIndex;
	BYTE	FileType;		//该描述符记录的文件类型，一般是多个文件放到一个记录里，所以此变量暂时不用
	WORD	ListCount;		
	DWORD	TotalSize;		//size in sectors.
	SIZE_L	*pList;
}UNUSED_FILE_DESC, *PUNUSED_FILE_DESC;

#define MAX_UNUSED_FILES	8

extern SIZE_L	*g_CurrentUnusedList;
extern DWORD	g_dwCurrentUnusedListCount;

ATTRIBUTE *FindAttributeFromAttributeListEx(PATTRIBUTE AttrList, BOOL bAttrHeader, 
	ATTRIBUTE_TYPE AttrType, ULONG Vcn, PVOID Buffer, PWORD AttrOffset);
ATTRIBUTE *FindAttributeFromAttributeList(PATTRIBUTE AttrList, BOOL bAttrHeader, 
	ATTRIBUTE_TYPE AttrType, ULONG Vcn, PVOID Buffer);

DWORD GetUnusedDataList(BYTE PartitionIndex);
DWORD GetAllUnusedDataSize();
void ReleaseUnusedDataList();

#endif
