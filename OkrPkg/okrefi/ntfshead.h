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

#ifndef _NTFS_H_
#define _NTFS_H_

#include "commondef.h"
//#include "NativeApi.h"
#define INODE_MFT				0
#define INODE_MFT_MIRROR		1
#define INODE_LOG_FILE			2
#define INODE_VOLUME			3
#define INODE_ATTRDEF			4
#define INODE_ROOT_DIRECTORY	5
#define INODE_BITMAP			6
#define INVALID_INDEX           0xffffffff

typedef ULONGLONG USN;
typedef CHAR8 CHAR;
typedef BYTE   UCHAR;
typedef CHAR16 WCHAR;

typedef struct FAT_DIRECTORY_ENTRY{
	BYTE filename[11];       //0
	BYTE fileattr;          //11
	BYTE *longname;       //12
	DWORD reserved;         //16
	WORD firstclr_hi;       //20
	WORD filetime;          //22
	WORD filedate;          //24
	WORD firstclr;          //26
	DWORD filesize;         //28
}FAT_DIRECTORY_ENTRY, *PFAT_DIRECTORY_ENTRY;

#pragma pack(1)

typedef struct _SECLIST_{
	ULONGLONG beginsector;
	ULONGLONG sectornumber;
} SECLIST,*PSECLIST,MFTSECLIST,*PMFTSECLIST;

typedef struct _VCNLIST_{
	ULONGLONG beginvcn;
	ULONGLONG vcnnumber;
} VCNLIST,*PVCNLIST;

typedef struct _DATAATTRLIST_{
	DWORD inodenum;
	DWORD begincluster;
} DATAATTRLIST,*PDATAATTRLIST;

// UPDATE_SEQUENCE_ARRAY(简称USA) 不是属性, 而是表结构中的一个结构字段, 是NTFS使用的一种校验技术.
// 简单的说就是对需要存放多扇区的记录(如MFT或是INDX表), 在每个扇区的最后一个WORD写上一个相同的值(UPDATE SEQUENCE NUMBER, 简称USN), 
// 而相应位置上原来的值则依次保存在一个指定的位置上, 这个位置就叫UPDATE_SEQUENCE_ARRAY, 
// 它的第一项就是USN, 后续的项就是从各扇区相同位置保存过来的原始值.
// 当读入一个MFT表(或INDX表)时, 如果各扇区的最后一个WORD的值与USN不同, 则表示写入时有问题, 这个MFT表可能已被损坏.

// 文件记录头
typedef struct {
	ULONG Type;						//0x00 固定值'FILE'  
	USHORT UsaOffset;				//0x04 更新序列号偏移, 与操作系统有关  
	USHORT UsaCount;				//0x06 固定列表大小
	USN Usn;						//0x08 日志文件序列号(LSN)  
} NTFS_RECORD_HEADER, *PNTFS_RECORD_HEADER;

// 文件记录体
//sizeof(FILE_RECORD_HEADER)==48 
typedef struct{
	NTFS_RECORD_HEADER Ntfs;		//0x00 MFT表头 
	USHORT SequenceNumber;			//0x10 序列号(用于记录文件被反复使用的次数)  
	USHORT LinkCount;				//0x12 硬连接数   记录硬连接的数目，只出现在基本文件记录中
	USHORT AttributesOffset;		//0x14 第一个属性偏移  
	USHORT Flags;					//0x16 falgs, 00表示删除文件,01表示正常文件,02表示删除目录,03表示正常目录  // 0x0001 = InUse, 0x0002 =Directory
	ULONG BytesInUse;				//0x18 文件记录实时大小(字节)，记录头和属性的总长度，即文件记录的实际长度文件,即记录在磁盘上实际占用的字节空间。 当前MFT表项长度,到FFFFFF的长度+4  
	ULONG BytesAllocated;			//0x1C 文件记录分配大小(字节)  
	ULONGLONG BaseFileRecord;		//0x20 = 0 基础文件记录 File reference to the base FILE record
									//	对于基本文件记录，其值为0，如果不为0，则是一个主文件表的文件索引号， 
									//	指向所属的基本文件记录中的文件记录号， 
									//	在基本文件记录中包含有扩展文件记录的信息，存储在“属性列表ATTRIBUTE_LIST”属性中
	USHORT NextAttributeNumber;		//0x28 下一个自由ID号
} FILE_RECORD_HEADER, *PFILE_RECORD_HEADER;

typedef enum {

	AttributeStandardInformation=0x10,	//常驻属性，诸如只读、存档等文件属性； 时间戳：文件创建时、最后一次修改时； 多少目录指向该文件（硬链接计数hard link count）
	AttributeAttributeList=0x20,		//由于属性值可能会增长，可能是非驻留属性。当一个文件要求多个MFT文件记录时 会有该属性。属性列表，包括构成该文件的这些属性，以及每个属性所在的MFT文件记录的文件引用 
	AttributeFileName=0x30,				//常驻属性，文件名属性可以有多个：1.长文件名自动为其短文件名(以便MS-DOS和16位程序访问) 2.当该文件存在硬链接时
	AttributeObjectId=0x40,				//常驻属性，一个文件或目录的64字节标识符，其中低16字节对于该卷来说是唯一的链接-跟踪服务将对象ID分配给外壳快捷方式和OLE链接源文件。NTFS提供了相应的API，因为文件和目录可以通过其对象ID，而不是通过其文件名打开
	AttributeSecurityDescriptor=0x50,	//出现于$Secure元数据文件中，为与NTFS以前版本保持向后兼容，所有具有相同安全描述符的文件或目录，共享同样的安全描述。以前版本的NTFS将私有的安全描述符信息与每个文件和目录存储在一起。 
	AttributeVolumeName=0x60,			//仅出现于$Volume元数据文件中，保存了该卷的版本和label信息
	AttributeVolumeInformation=0x70,	//仅出现于$Volume元数据文件中，保存了该卷的版本和label信息
	AttributeData=0x80,					//由于属性值可能会增长，可能是非驻留属性。文件内容，一个文件仅有一个未命名的数据属性，但可有额外多个命名数据属性。即一个文件可以有多个数据流，目录没有默认的数据属性，但可有多个可选的命名的数据属性 
	
	//以下三个用于实现大目录的文件名分配和位图索引
	AttributeIndexRoot=0x90,			//常驻属性，索引根属性，该属性是实现NTFS的B+树索引的根节点
	AttributeIndexAllocation=0xa0,		//常驻属性，索引分配属性，也是一个索引的基本结构，存储着组成索引的B+树目录索引子节点的定位信息
	AttributeBitmap=0xb0,


	AttributeReparsePoint=0xc0,			//存储了一个文件的重解析点数据，NTFS的交接(junction)和挂载点包含此属性

	//以下两个为扩展属性，现已不再被主动使用，之所以提供是为与OS/2程序保持向后兼容
	AttributeEAInformation=0xd0,
	AttributeEA=0xe0,

	AttributePropertySet=0xf0,
	AttributeLoggedUtilityStream=0x100
} ATTRIBUTE_TYPE;

//属性定义
typedef struct {
	//属性头
	union{
		ATTRIBUTE_TYPE AttributeType;	//0x00 属性类型 
		ULONG padding1;
	} ;
	ULONG Length;						//0x04 总长度,包含属性类型和属性体在内的长度(Header+body长度)  
	BOOLEAN Nonresident;				//0x08 是否为常驻属性，0是常驻，1是非常驻
	UCHAR NameLength;					//0x09 操作属性名长度, 0表示没有属性名，Unicode编码，一个字符占两字节
	USHORT NameOffset;					//0x0A 属性名偏移(从属性起始位置的偏移)  
										//		NameLength 如果不为零,则用这个值去寻址数据偏移  
	USHORT Flags;						//0x0C ATTRIBUTE_xxx flags 0x0001 = Compressed  0X4000为加密标记  0X8000为系数文件标志 
	USHORT AttributeNumber;				//0x0E The file-record-unique attribute instance number for this attribute. 
} ATTRIBUTE, *PATTRIBUTE;

// 数据流属性 ATTRIBUTE.AttributeType == 0x80  
//常驻属性定义
typedef struct {
	ATTRIBUTE Attribute;				//0x00 属性
	ULONG ValueLength;					//0x10 Data部分长度
	USHORT ValueOffset;					//0x14 Data内容起始偏移 
	USHORT Flags;						//0x16 索引标志 0x0001= Indexed
} RESIDENT_ATTRIBUTE, *PRESIDENT_ATTRIBUTE;

// 数据流属性 ATTRIBUTE.AttributeType == 0x80  
//非常驻属性定义
typedef struct {
	ATTRIBUTE Attribute;				//0x00
	ULONGLONG LowVcn;					//0x10 LowVcn 起始VCN  起始簇号
	ULONGLONG HignVcn;					//0x18 HighVcn  结束VCN  结束簇号
	USHORT RunArrayOffset;				//0x20 数据运行(Data Run)的偏移
	UCHAR CompressionUnit;				//0x22 压缩引擎  
	UCHAR AlignmentOrReserved[5];		
	//uint32 Padding0; 					//0x24 填充  
	//uint32  IndexedFlag;				//0x28 为属性值分配大小(按分配的簇的字节数计算)  
	ULONGLONG AllocatedSize;			//0x30 属性值实际大小 
	ULONGLONG DataSize;					//0x38 属性值压缩大小  
	ULONGLONG InitializedSize;			//0x40 实际数据大小
	ULONGLONG CompressedSize;			//0x48 压缩后大小	// Only when compressed
} NONRESIDENT_ATTRIBUTE, *PNONRESIDENT_ATTRIBUTE;

/*
// 基础信息ATTRIBUTE.AttributeType == 0x10
typedef struct {
	ULONGLONG CreationTime;			// 创建时间
	ULONGLONG ChangeTime;			// 修改时间 
	ULONGLONG LastWriteTime;		// 最后写入时间  
	ULONGLONG LastAccessTime;		// 最后访问时间 
	ULONG FileAttributes;			// 文件属性  
	ULONG AlignmentOrReservedOrUnknown[3];
	ULONG QuotaId;					// NTFS 3.0 only
	ULONG SecurityId;				// NTFS 3.0 only
	ULONGLONG QuotaCharge;			// NTFS 3.0 only
	USN Usn;						// NTFS 3.0 only
} STANDARD_INFORMATION, *PSTANDARD_INFORMATION;
*/

// 属性列表ATTRIBUTE.AttributeType == 0x20 
typedef struct {
	union{
		ATTRIBUTE_TYPE AttributeType;
		ULONG padding1;
	} ;
	USHORT Length;
	UCHAR NameLength;
	UCHAR NameOffset;
	ULONGLONG LowVcn;
	ULONGLONG FileReferenceNumber;
	USHORT AttributeNumber;
	USHORT AlignmentOrReserved[3];
} ATTRIBUTE_LIST, *PATTRIBUTE_LIST;

// 文件属性ATTRIBUTE.AttributeType == 0x30 
typedef struct {
	ULONGLONG DirectoryFileReferenceNumber;			//0x00 父目录记录号(前个字节)
	ULONGLONG CreationTime;							//0x08 文件创建时间
	ULONGLONG ChangeTime;							//0x10 文件修改时间 
	ULONGLONG LastWriteTime;						//0x18 MFT更新的时间 
	ULONGLONG LastAccessTime;						//0x20 最后一次访问时间 
	ULONGLONG AllocateSize;							//0x28 文件分配大小
	ULONGLONG DataSize;								//0x30 文件实际大小
	ULONG FileAttributes;							//0x38 标志,如目录\压缩\隐藏等
	ULONG AlignmentOrReserved;						//0x3C 用于EAS和重解析 
	UCHAR NameLength;								//0x40 以字符计的文件名长度,没字节占用字节数由下一字节命名空间确定
													//		文件名命名空间, 0 POSIX大小写敏感,1 win32空间,2 DOS空间, 3 win32&DOS空间   
	UCHAR NameType;									//0x41   0x01 = Long, 0x02 = Short
	WCHAR Name[1];									//0x42 以Unicode方式标识的文件名 
} FILENAME_ATTRIBUTE, *PFILENAME_ATTRIBUTE;

/*
typedef struct {
	GUID ObjectId;
	union {
		struct {
			GUID BirthVolumeId;
			GUID BirthObjectId;
			GUID DomainId;
		};
		UCHAR ExtendedInfo[48];
	};
} OBJECTID_ATTRIBUTE, *POBJECTID_ATTRIBUTE;
*/
typedef struct {
	ULONG Unknown[2];
	UCHAR MajorVersion;
	UCHAR MinorVersion;
	USHORT Flags;
} VOLUME_INFORMATION, *PVOLUME_INFORMATION;

typedef struct {
	ULONG EntriesOffset;
	ULONG IndexBlockLength;
	ULONG AllocationSize;
	ULONG Flags;		// 0x00 = Small directory, 0x01 = Large directory
} DIRECTORY_INDEX, *PDIRECTORY_INDEX;

typedef	struct {
	union{
		ATTRIBUTE_TYPE Type;
		ULONG padding1;
	} ;
	ULONG CollationRule;
	ULONG BytesPerIndexBlock;
	ULONG ClusterPerIndexBlock;
	DIRECTORY_INDEX DirectoryIndex;
} INDEX_ROOT, *PINDEX_ROOT;

typedef struct {
	NTFS_RECORD_HEADER Ntfs;
	ULONGLONG IndexBlockVcn;
	DIRECTORY_INDEX DirectoryIndex;
} INDEX_BLOCK_HEADER, *PINDEX_BLOCK_HEADER;

typedef struct {
	ULONGLONG FileReferenceNumber;
	USHORT Length;
	USHORT AttributeLength;
	ULONG Flags;			// 0x01 = Has trailing VCN ,0x02 = Last entry
	FILENAME_ATTRIBUTE Name;
	// ULONGLONG Vcn;		// VCN in IndexAllocation of earlier entries
} DIRECTORY_ENTRY, *PDIRECTORY_ENTRY;

typedef struct {
	ULONG ReparseTag;
	USHORT ReparseDataLength;
	USHORT Reserved;
	UCHAR ReparseData[1];
} REPARSE_POINT, *PREPARSE_POINT;

typedef struct {
	ULONG EaLength;
	ULONG EaQueryLength;
} EA_INFORMATION, *PEA_INFORMATION;

typedef struct {
	ULONG NextEntryOffset;
	UCHAR Flags;
	UCHAR EaNameLength;
	USHORT EaValueLength;
	CHAR EaName[1];
	// UCHAR EaData[1];
} EA_ATTRIBUTE, *PEA_ATTRIBUTE;

typedef struct {
	WCHAR AttributeName[64];
	ULONG AttributeNumber;
	ULONG Unknown[2];
	ULONG Flags;
	ULONGLONG MinimumSize;
	ULONGLONG MaximumSize;
} ATTRIBUTE_DEFINITION, *PATTRIBUTE_DEFINITION;

typedef struct {
	ULONG ulEmptySectorNumNtfs;
	ULONG ulBitmapSectorNumAboutEmptySector;
	ULONG ulBitmapSectorOffsetAboutEmptySector;
	ULONG ulBitmapBytesAboutEmptySector;
} DATAFOREMPTYSECTORBYBITMAP, *PDATAFOREMPTYSECTORBYBITMAP;

//
// File System Control commands related to defragging
//
// #define	FSCTL_READ_MFT_RECORD			0x90068
// #define FSCTL_GET_VOLUME_BITMAP			0x9006F
// #define FSCTL_GET_RETRIEVAL_POINTERS	0x90073
// #define FSCTL_MOVE_FILE					0x90074

//
// Error codes returned by NtFsControlFile (see NTSTATUS.H)
//
//#define STATUS_SUCCESS			         ((NTSTATUS)0x00000000L)
//#define STATUS_BUFFER_OVERFLOW           ((NTSTATUS)0x80000005L)
//#define STATUS_INVALID_PARAMETER         ((NTSTATUS)0xC000000DL)
//#define STATUS_BUFFER_TOO_SMALL          ((NTSTATUS)0xC0000023L)
//#define STATUS_ALREADY_COMMITTED         ((NTSTATUS)0xC0000021L)
//#define STATUS_INVALID_DEVICE_REQUEST    ((NTSTATUS)0xC0000010L)


//--------------------------------------------------------------------
//       F S C T L  S P E C I F I C   T Y P E D E F S  
//--------------------------------------------------------------------


//
// This is the definition for a VCN/LCN (virtual cluster/logical cluster)
// mapping pair that is returned in the buffer passed to 
// FSCTL_GET_RETRIEVAL_POINTERS
//
typedef struct {
	ULONGLONG			Vcn;
	ULONGLONG			Lcn;
} MAPPING_PAIR, *PMAPPING_PAIR;

//
// This is the definition for the buffer that FSCTL_GET_RETRIEVAL_POINTERS
// returns. It consists of a header followed by mapping pairs
//
typedef struct {
	ULONG				NumberOfPairs;
	ULONGLONG			StartVcn;
	MAPPING_PAIR		Pair[1];
} GET_RETRIEVAL_DESCRIPTOR, *PGET_RETRIEVAL_DESCRIPTOR;


//
// This is the definition of the buffer that FSCTL_GET_VOLUME_BITMAP
// returns. It consists of a header followed by the actual bitmap data
//
typedef struct {
	ULONGLONG			StartLcn;
	ULONGLONG			ClustersToEndOfVol;
	BYTE				Map[1];
} BITMAP_DESCRIPTOR, *PBITMAP_DESCRIPTOR; 


//
// This is the definition for the data structure that is passed in to
// FSCTL_MOVE_FILE
//
//typedef struct {
//	HANDLE            FileHandle; 
//	ULONG             Reserved;   
//	LARGE_INTEGER     StartVcn; 
//	LARGE_INTEGER     TargetLcn;
//	ULONG             NumVcns; 
//	ULONG             Reserved1;	
//} MOVEFILE_DESCRIPTOR, *PMOVEFILE_DESCRIPTOR;


//--------------------------------------------------------------------
//     N T F S C O N T R O L F I L E   D E F I N I T I O N S
//--------------------------------------------------------------------

//
// Prototype for NtFsControlFile and data structures
// used in its definition
//
//typedef ULONG NTSTATUS;
//#ifndef _NTDEF_
//typedef __success(return >= 0) LONG NTSTATUS, *PNTSTATUS;
//#endif

//#ifndef STRU_IO_STATUS_BLOCK 
//#define STRU_IO_STATUS_BLOCK
//
// Io Status block (see NTDDK.H)
//
//typedef struct _IO_STATUS_BLOCK {
//    NTSTATUS Status;
//    ULONG Information;
//} IO_STATUS_BLOCK, *PIO_STATUS_BLOCK;
//#endif

//--------------------------------------------------------------------
//                         D E F I N E S
//--------------------------------------------------------------------


//
// Invalid longlong number
//
#define LLINVALID		((ULONGLONG) -1)

#pragma pack()

#endif
