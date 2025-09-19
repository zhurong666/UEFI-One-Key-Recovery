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

#include "okr.h"
#include "faceUIDefine.h"
#include "vga.h"
#include "diskcloneface.h"


#define		DISK_CLONE_PAGE_DISK_IMG_TOP		(WHITE_BG_TOP + 165)
#define		DISK_CLONE_PAGE_DISK_IMG_WIDTH		64
#define		DISK_CLONE_PAGE_DISK_IMG_HEIGHT		56

#define		SRC_DISK_BK_TOP						(WHITE_BG_TOP + 266)
#define		SRC_DISK_BK_WIDTH					945
#define		SRC_DISK_BK_HEIGHT					644

#define		COMBOBOX_DISK_TOP					(WHITE_BG_TOP + 148)
#define		SRC_COMBOBOX_DISK_WIDTH				723
#define		SRC_COMBOBOX_DISK_HEIGHT			90

#define		DST_COMBOBOX_DISK_WIDTH				687
#define		DST_COMBOBOX_DISK_HEIGHT			90

#define		ARROW_TOP							(WHITE_BG_TOP + 571)
#define		ARROW_WIDTH							100
#define		ARROW_HEIGHT						42

DWORD g_CIRCLE_COLOR[6] = { 0x00006CC1, 0x002490E5, 0x00AFDCFF, 0x00C4E3FC, 0x00E2F2FF, 0x00CCE0ED };
DWORD g_CircleColorNum = 6;
DWORD g_dwSecNumOnCircle = 6;

extern PAR_POINT g_CircleSectorPoint[16];

typedef struct stPARTITION_INFO_FOR_CIRCLE
{
	BYTE	PartitionIndex;
	ULONGLONG TotalSectors;
	float fPartitionSizePercent;
	int PartitionSizePercent;  //分区size所占百分比
	//BYTE	DiskNumber;
	int iParNumOnDisk;
	CHAR16	Text[20];			//Windows 系统  数据分区%d
	DWORD color;
	BYTE HasWindows;
	int iPartitionStartPercent;
	BOOL	bIsBitlocker;
} PARTITION_INFO_FOR_CIRCLE, *PPARTITION_INFO_FOR_CIRCLE;

typedef struct {
	int iOriIndex;
	DISKINFO stDisk;
} DISKINFO_TMP, *PDISKINFO_TMP;

///int iType: 0: Src disk  1: Dst disk
void UpdateDiskSize(int iDisk, int iType)
{
	MyLog(LOG_DEBUG, L"UpdateDiskSize %d. type %d", iDisk, iType);

	if (iDisk < 0 || iDisk >= g_disknum)
	{
		return;
	}

	float fMinscale = g_data.fMinscale;
	WORD dwLeft = 0;
	WORD dwTop = 0;
	WORD dwWidth = 0;
	WORD dwHeight = 0;

	CHAR16 buffer[100] = { 0 };

	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;

	StringInfo stStringInfo;
	stStringInfo.enumFontType = FZLTHJW;
	stStringInfo.iFontSize = CalcFontSize(30);

	UINT64 uiDisksize = g_disklist[iDisk].totalsector * 512;
	SetMem(buffer, 100, 0);
	UINT64 uiDisksizeGB = DivU64x32(uiDisksize, 1024 * 1024 * 1024);
	if (uiDisksizeGB > 1 * 1024)
	{
		SPrint(buffer, 100, STRING_DISK_CLONE_TOTAL_SIZE L" %d.%d TB", uiDisksizeGB / 1024, (uiDisksizeGB % 1024) / 10);
	}
	else
	{
		SPrint(buffer, 100, STRING_DISK_CLONE_TOTAL_SIZE L" %d GB", DivU64x32(uiDisksize, 1024 * 1024 * 1024));
	}

	WORD dwTextWidth = 0;
	GetStringLen(buffer, &stStringInfo, &dwTextWidth);

	if (0 == iType)
	{
		dwLeft = dwBGLeft + 52 * fMinscale + (SRC_DISK_BK_WIDTH * fMinscale - dwTextWidth) / 2;
	}
	else if (1 == iType)
	{
		dwLeft = dwBGLeft + 1165 * fMinscale + (SRC_DISK_BK_WIDTH * fMinscale - dwTextWidth) / 2;
	}

	//MyLog(LOG_DEBUG, L"dwLeft %d", dwLeft);

	dwTop = (SRC_DISK_BK_TOP + 580 + 8) * fMinscale;
	dwWidth = dwTextWidth + 60 * fMinscale;
	dwHeight = (30 + 20) * fMinscale;
	
	FillRect(dwLeft - 30 * fMinscale, dwTop - 10 * fMinscale, dwWidth, dwHeight, 0xFFFFFF);
	DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_CONTENT, buffer, &stStringInfo, TRUE);
}


//////////////////////////////////////////////////////////////////////////////////////////////////
//combobox的消息分派函数
//
void SRCCombobox_DispatchMsgEx(struct CONTROL* pCombobox, struct DM_MESSAGE * pdmessage)
{
	Combobox_DispatchMsg(pCombobox, pdmessage);

	if (pdmessage->message == WM_CONTEXT_CHANGE)
	{
		int iDiskIndex = GetSelectedDiskIndex(pCombobox);
		if (-1 != iDiskIndex)
		{
			hidemouse();
			UpdatePartInfo(iDiskIndex, 0);
			UpdateDiskSize(iDiskIndex, 0);
			showmouse();
		}
	}

	return;
}

void DSTCombobox_DispatchMsgEx(struct CONTROL* pCombobox, struct DM_MESSAGE * pdmessage)
{
	Combobox_DispatchMsg(pCombobox, pdmessage);

	if (pdmessage->message == WM_CONTEXT_CHANGE)
	{
		int iDiskIndex = GetSelectedDiskIndex(pCombobox);
		if (-1 != iDiskIndex)
		{
			hidemouse();
			UpdatePartInfo(iDiskIndex, 1);
			UpdateDiskSize(iDiskIndex, 1);
			showmouse();
		}
	}

	return;
}

void GetPartInfoForDrawCircle(int iDisk, PARTITION_INFO_FOR_CIRCLE *pstPartitions, int *piParNum, ULONGLONG *pullTotalSectors)
{
	//MyLog(LOG_DEBUG, L"GetPartInfoForDrawCircle disk %d\n", iDisk);

	if (NULL == pstPartitions || NULL == piParNum || NULL == pullTotalSectors)
	{
		return;
	}

	*piParNum = 0;
	*pullTotalSectors = 0;

	//Get partition on Disk
	ULONGLONG ullTotalSectors = 0;
	CHAR16	TextTmp[20] = { 0 };
	mymemset(TextTmp, 0, sizeof(TextTmp));

	int iParNumOnDisk = GetPartitionNumberOnDisk(iDisk);

	if (iParNumOnDisk > 0)
	{
		int iDataParNum = 1;
		int iParIndex = 0;
		for (int iIndex = 0; iIndex < g_dwTotalPartitions; iIndex++)
		{
			if (g_Partitions[iIndex].PartitionType == UNKNOWN_PARTITION)
			{
				continue;
			}

			if (g_Partitions[iIndex].DiskNumber == iDisk)
			{
				//MyLog(LOG_DEBUG, L"iIndex %d", iIndex);

				//Other partition
				if (iParIndex == g_dwSecNumOnCircle - 1)
				{
					//MyLog(LOG_DEBUG, L"iParIndex %d == g_dwSecNumOnCircle - 1 %d", iParIndex, g_dwSecNumOnCircle - 1);

					if (iParNumOnDisk > g_dwSecNumOnCircle)
					{
						//MyLog(LOG_DEBUG, L"iParNumOnDisk %d > g_dwSecNumOnCircle %d", iParNumOnDisk, g_dwSecNumOnCircle);

						pstPartitions[iParIndex].PartitionIndex = iIndex;
						pstPartitions[iParIndex].TotalSectors = g_disklist[iDisk].totalsector - ullTotalSectors;
						//pstPartitions[iParIndex].DiskNumber = iDisk;
						pstPartitions[iParIndex].iParNumOnDisk = iParNumOnDisk;

						ullTotalSectors += pstPartitions[iParIndex].TotalSectors;

						StrnCpy(pstPartitions[iParIndex].Text, STRING_PARTITION_TEXT_OTHER, sizeof(STRING_PARTITION_TEXT_OTHER));
					}
					else if (iParNumOnDisk == g_dwSecNumOnCircle)
					{
						//MyLog(LOG_DEBUG, L"iParNumOnDisk %d == g_dwSecNumOnCircle %d", iParNumOnDisk, g_dwSecNumOnCircle);

						pstPartitions[iParIndex].PartitionIndex = iIndex;
						pstPartitions[iParIndex].TotalSectors = g_Partitions[iIndex].TotalSectors;
						pstPartitions[iParIndex].iParNumOnDisk = iParNumOnDisk;

						if (g_Partitions[iIndex].PartitionType == SHD_BITLOCKER || g_Partitions[iIndex].PartitionType == SHD_BITLOCKERTOGO)
						{
							pstPartitions[iParIndex].bIsBitlocker = TRUE;
							StrnCpy(pstPartitions[iParIndex].Text, STRING_PARTITION_TEXT_BITLOCKER, sizeof(STRING_PARTITION_TEXT_BITLOCKER));
						}
						else
						{
							pstPartitions[iParIndex].bIsBitlocker = FALSE;

							if (g_Partitions[iIndex].HasWindows)
							{
								StrnCpy(pstPartitions[iParIndex].Text, STRING_PARTITION_TEXT_WINDOW, sizeof(STRING_PARTITION_TEXT_WINDOW));
								pstPartitions[iParIndex].HasWindows = g_Partitions[iIndex].HasWindows;
							}
							else
							{
								mymemset(TextTmp, 0, sizeof(TextTmp));
								SPrint(TextTmp, 20, STRING_PARTITION_TEXT_DATA, iDataParNum);

								StrnCpy(pstPartitions[iParIndex].Text, TextTmp, sizeof(TextTmp));
								iDataParNum++;
							}
						}

						ullTotalSectors += pstPartitions[iParIndex].TotalSectors;
					}

					iParIndex++;
					mymemset(TextTmp, 0, sizeof(&TextTmp));
					break;
				}

				pstPartitions[iParIndex].PartitionIndex = iIndex;
				pstPartitions[iParIndex].TotalSectors = g_Partitions[iIndex].TotalSectors;
				pstPartitions[iParIndex].iParNumOnDisk = iParNumOnDisk;
				
				if (g_Partitions[iIndex].PartitionType == SHD_BITLOCKER || g_Partitions[iIndex].PartitionType == SHD_BITLOCKERTOGO)
				{
					pstPartitions[iParIndex].bIsBitlocker = TRUE;
					StrnCpy(pstPartitions[iParIndex].Text, STRING_PARTITION_TEXT_BITLOCKER, sizeof(STRING_PARTITION_TEXT_BITLOCKER));
				}
				else
				{
					pstPartitions[iParIndex].bIsBitlocker = FALSE;

					if (g_Partitions[iIndex].HasWindows)
					{
						StrnCpy(pstPartitions[iParIndex].Text, STRING_PARTITION_TEXT_WINDOW, sizeof(STRING_PARTITION_TEXT_WINDOW));
						pstPartitions[iParIndex].HasWindows = g_Partitions[iIndex].HasWindows;
					}
					else
					{
						mymemset(TextTmp, 0, sizeof(TextTmp));
						SPrint(TextTmp, 20, STRING_PARTITION_TEXT_DATA, iDataParNum);

						StrnCpy(pstPartitions[iParIndex].Text, TextTmp, sizeof(TextTmp));
						iDataParNum++;
					}
				}

				ullTotalSectors += pstPartitions[iParIndex].TotalSectors;

				iParIndex++;
				mymemset(TextTmp, 0, sizeof(&TextTmp));

				//MyLog(LOG_DEBUG, L"iParIndex %d", iParIndex);
			}
		}

		//MyLog(LOG_DEBUG, L"TSec(%lld) < g_disklist[%d].totalsector(%lld)", 
		//	ullTotalSectors, iDisk, g_disklist[iDisk].totalsector);

		//MyLog(LOG_DEBUG, L"iParIndex(%d) < g_dwSecNumOnCircle (%d)",
		//	iParIndex, g_dwSecNumOnCircle);

		///剩余空间大于16MB (16*1024*1024/512=32768)，显示这部分size
		if (ullTotalSectors + 32768 < g_disklist[iDisk].totalsector && iParIndex < g_dwSecNumOnCircle)
		{
			//MyLog(LOG_DEBUG, L"ullTotalSectors < g_disklist[iDisk].totalsector && iParIndex < g_dwSecNumOnCircle");
			//MyLog(LOG_DEBUG, L"iParIndex %d", iParIndex);

			pstPartitions[iParIndex].PartitionIndex = iParIndex;
			pstPartitions[iParIndex].TotalSectors = g_disklist[iDisk].totalsector - ullTotalSectors;
			//pstPartitions[iParIndex].DiskNumber = iDisk;
			pstPartitions[iParIndex].iParNumOnDisk = iParNumOnDisk;

			ullTotalSectors += pstPartitions[iParIndex].TotalSectors;

			StrnCpy(pstPartitions[iParIndex].Text, STRING_PARTITION_TEXT_OTHER, sizeof(STRING_PARTITION_TEXT_OTHER));

			iParIndex++;
			mymemset(TextTmp, 0, sizeof(&TextTmp));

			//MyLog(LOG_DEBUG, L"iParIndex %d", iParIndex);
		}

		*piParNum = iParIndex;
		*pullTotalSectors = ullTotalSectors;
	}
	else
	{
		if (g_disklist[iDisk].totalsector > 32768)
		{
			MyLog(LOG_DEBUG, L"disk does not have par.");

			pstPartitions[0].PartitionIndex = 1;
			pstPartitions[0].TotalSectors = g_disklist[iDisk].totalsector;
			//pstPartitions[0].DiskNumber = iDisk;
			pstPartitions[0].iParNumOnDisk = 1;

			StrnCpy(pstPartitions[0].Text, STRING_PARTITION_TEXT_OTHER, sizeof(STRING_PARTITION_TEXT_OTHER));

			ullTotalSectors += pstPartitions[0].TotalSectors;

			*piParNum = 1;
			*pullTotalSectors = ullTotalSectors;
		}
	}

	//MyLog(LOG_DEBUG, L"===TotalSectors %lld, ParNum %d", ullTotalSectors, *piParNum);
	//for (int iIndexFlag = 0; iIndexFlag < *piParNum; iIndexFlag++)
	//{
	//	MyLog(LOG_DEBUG, L"Par %d Text: %s TotalSectors %lld", iIndexFlag, pstPartitions[iIndexFlag].Text, pstPartitions[iIndexFlag].TotalSectors);
	//}
}

void AverageDeletePercent(PARTITION_INFO_FOR_CIRCLE *pstPartitions, int iParNum)
{
	int iLargestParIndex = 0;
	int iLargeParNum = 0;  // > 20
	for (int iIndexFlag = 1; iIndexFlag < iParNum; iIndexFlag++)
	{
		if (pstPartitions[iLargestParIndex].PartitionSizePercent < pstPartitions[iIndexFlag].PartitionSizePercent)
		{
			iLargestParIndex = iIndexFlag;
		}

		if (pstPartitions[0].PartitionSizePercent > 20)
		{
			iLargeParNum++;
		}

		if (pstPartitions[iIndexFlag].PartitionSizePercent > 20)
		{
			iLargeParNum++;
		}
	}

	int iDeletePercent = 0;
	int iAverage = 0;
	if (iLargeParNum != 0)
	{
		iAverage = 10 / iLargeParNum;
	}

	//MyLog(LOG_DEBUG, L"LarParNum %d Ave %d LarPar %d", iLargeParNum, iAverage, iLargestParIndex);

	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		if (pstPartitions[iIndexFlag].PartitionSizePercent > 20)
		{
			pstPartitions[iIndexFlag].PartitionSizePercent -= iAverage;
			//MyLog(LOG_DEBUG, L"=%d Percent %d", iIndexFlag + 1, pstPartitions[iIndexFlag].PartitionSizePercent);

			iDeletePercent += iAverage;
		}
	}

	if (iDeletePercent < 10)
	{
		pstPartitions[iLargestParIndex].PartitionSizePercent -= (10 - iDeletePercent);
		//MyLog(LOG_DEBUG, L"LargestParIndex %d, Per %d", iLargestParIndex, pstPartitions[iLargestParIndex].PartitionSizePercent);
	}
}

void CalculatePercent(PARTITION_INFO_FOR_CIRCLE *pstPartitions, int iParNum, ULONGLONG ullTotalSectors)
{
	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		if (ullTotalSectors > 0)
		{
			pstPartitions[iIndexFlag].fPartitionSizePercent = (float)(pstPartitions[iIndexFlag].TotalSectors * 160) / ullTotalSectors;
			pstPartitions[iIndexFlag].PartitionSizePercent = (int)(pstPartitions[iIndexFlag].fPartitionSizePercent + 0.5);
		}
		//MyLog(LOG_DEBUG, L"=%d Percent %d", iIndexFlag + 1, pstPartitions[iIndexFlag].PartitionSizePercent);
	}

	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		if (pstPartitions[iIndexFlag].PartitionSizePercent <= 5 &&
			pstPartitions[iIndexFlag].PartitionSizePercent >= 0)
		{
			AverageDeletePercent(pstPartitions, iParNum);
			pstPartitions[iIndexFlag].PartitionSizePercent = 10;
		}
	}

	BOOL bAdd = TRUE;
	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		//if (pstPartitions[iIndexFlag].PartitionSizePercent < 5 &&
		//	pstPartitions[iIndexFlag].PartitionSizePercent >= 0)
		//{
		//	AverageDeletePercent(pstPartitions, iParNum);
		//	pstPartitions[iIndexFlag].PartitionSizePercent = 10;
		//}
		//else 
		if (pstPartitions[iIndexFlag].PartitionSizePercent < 160 &&
			pstPartitions[iIndexFlag].PartitionSizePercent >= 5)
		{
			//if (pstPartitions[iIndexFlag].PartitionSizePercent / 10 != 0)
			{
				if (pstPartitions[iIndexFlag].PartitionSizePercent % 10 > 5 && pstPartitions[iIndexFlag].PartitionSizePercent % 10 <= 9)
				{
					pstPartitions[iIndexFlag].PartitionSizePercent = (pstPartitions[iIndexFlag].PartitionSizePercent / 10 + 1) * 10;
				}
				else if (pstPartitions[iIndexFlag].PartitionSizePercent % 10 < 5 && pstPartitions[iIndexFlag].PartitionSizePercent % 10 > 0)
				{
					pstPartitions[iIndexFlag].PartitionSizePercent = (pstPartitions[iIndexFlag].PartitionSizePercent / 10) * 10;
				}
				else if (pstPartitions[iIndexFlag].PartitionSizePercent % 10 == 5)
				{
					if (bAdd)
					{
						pstPartitions[iIndexFlag].PartitionSizePercent = (pstPartitions[iIndexFlag].PartitionSizePercent / 10 + 1) * 10;
					}
					else
					{
						pstPartitions[iIndexFlag].PartitionSizePercent = (pstPartitions[iIndexFlag].PartitionSizePercent / 10) * 10;
					}
					bAdd = !bAdd;

					//int iTemp = (int)(pstPartitions[iIndexFlag].fPartitionSizePercent * 10) % 10;
					//if (iTemp >= 5)
					//{
					//	pstPartitions[iIndexFlag].PartitionSizePercent = (pstPartitions[iIndexFlag].PartitionSizePercent / 10 + 1) * 10;
					//}
					//else if (iTemp < 5)
					//{
					//	pstPartitions[iIndexFlag].PartitionSizePercent = (pstPartitions[iIndexFlag].PartitionSizePercent / 10) * 10;
					//}
				}
			}
		}
	}

	int iTotalPer = pstPartitions[0].PartitionSizePercent;
	int iLargestParIndex = 0;
	for (int iIndexFlag = 1; iIndexFlag < iParNum; iIndexFlag++)
	{
		iTotalPer += pstPartitions[iIndexFlag].PartitionSizePercent;
		if (pstPartitions[iLargestParIndex].PartitionSizePercent < pstPartitions[iIndexFlag].PartitionSizePercent)
		{
			iLargestParIndex = iIndexFlag;
		}
	}

	if (160 != iTotalPer)
	{
		if (iTotalPer > 160)
		{
			pstPartitions[iLargestParIndex].PartitionSizePercent -= iTotalPer - 160;
		}
		else if (iTotalPer < 160)
		{
			pstPartitions[iLargestParIndex].PartitionSizePercent += 160 - iTotalPer;
		}
	}

	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		pstPartitions[iIndexFlag].PartitionSizePercent /= 10;
		//MyLog(LOG_DEBUG, L"%d Percent %d Start %d", iIndexFlag + 1, pstPartitions[iIndexFlag].PartitionSizePercent, pstPartitions[iIndexFlag].iPartitionStartPercent);

		if (0 == iIndexFlag)
		{
			pstPartitions[iIndexFlag].iPartitionStartPercent = 1;
		}
		else
		{
			pstPartitions[iIndexFlag].iPartitionStartPercent = pstPartitions[iIndexFlag - 1].iPartitionStartPercent + pstPartitions[iIndexFlag - 1].PartitionSizePercent;
		}
		MyLog(LOG_DEBUG, L"%d Percent %d Start %d", iIndexFlag + 1, pstPartitions[iIndexFlag].PartitionSizePercent, pstPartitions[iIndexFlag].iPartitionStartPercent);
	}
}

void SetColor(PARTITION_INFO_FOR_CIRCLE *pstPartitions, int iParNum, DWORD *parrColor, int iarrColorNum)
{
	int iWndIndex = -1;
	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		if (pstPartitions[iIndexFlag].HasWindows)
		{
			iWndIndex = iIndexFlag;
			break;
		}
	}

	int iColorIndex = 0;
	//MyLog(LOG_DEBUG, L"iWndIndex %d", iWndIndex);
	if (-1 == iWndIndex)
	{
		for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
		{
			pstPartitions[iIndexFlag].color = g_CIRCLE_COLOR[iIndexFlag];
			//MyLog(LOG_DEBUG, L"Par[%d]:col 0x%x per %d colindex %d", iIndexFlag, pstPartitions[iIndexFlag].color, pstPartitions[iIndexFlag].PartitionSizePercent, iColorIndex);

			for (int iFlag = 0; iFlag < pstPartitions[iIndexFlag].PartitionSizePercent; iFlag++)
			{
				if (iColorIndex + iFlag < iarrColorNum)
				{
					parrColor[iColorIndex + iFlag] = pstPartitions[iIndexFlag].color;
				}
			}
			iColorIndex = iColorIndex + pstPartitions[iIndexFlag].PartitionSizePercent;
			//MyLog(LOG_DEBUG, L"after iColorIndex %d", iColorIndex);
		}
	}
	else
	{
		for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
		{
			if (iIndexFlag < iWndIndex)
			{
				if (iIndexFlag + g_CircleColorNum - iWndIndex < g_CircleColorNum)
				{
					pstPartitions[iIndexFlag].color = g_CIRCLE_COLOR[iIndexFlag + g_CircleColorNum - iWndIndex];
					//MyLog(LOG_DEBUG, L"Par[%d]:col 0x%x per %d colindex %d", iIndexFlag, pstPartitions[iIndexFlag].color, pstPartitions[iIndexFlag].PartitionSizePercent, iColorIndex);

					for (int iFlag = 0; iFlag < pstPartitions[iIndexFlag].PartitionSizePercent; iFlag++)
					{
						if (iColorIndex + iFlag < iarrColorNum)
						{
							parrColor[iColorIndex + iFlag] = pstPartitions[iIndexFlag].color;
						}
					}
					iColorIndex = iColorIndex + pstPartitions[iIndexFlag].PartitionSizePercent;
				}
			}
			else
			{
				if (iIndexFlag - iWndIndex >= 0 && iIndexFlag - iWndIndex < g_CircleColorNum)
				{
					pstPartitions[iIndexFlag].color = g_CIRCLE_COLOR[iIndexFlag - iWndIndex];
					//MyLog(LOG_DEBUG, L"Par[%d]:col 0x%x per %d colindex %d", iIndexFlag, pstPartitions[iIndexFlag].color, pstPartitions[iIndexFlag].PartitionSizePercent, iColorIndex);

					for (int iFlag = 0; iFlag < pstPartitions[iIndexFlag].PartitionSizePercent; iFlag++)
					{
						if (iColorIndex + iFlag < iarrColorNum)
						{
							parrColor[iColorIndex + iFlag] = pstPartitions[iIndexFlag].color;							
						}
					}
					iColorIndex = iColorIndex + pstPartitions[iIndexFlag].PartitionSizePercent;
				}
			}			
		}
	}

	////Test
	//for (int iFlag = 0; iFlag < 16; iFlag++)
	//{
	//	MyLog(LOG_DEBUG, L"parrColor[%d]: 0x%x", iFlag, parrColor[iFlag]);
	//}
}

void UpdateParSizeOnCircle(PARTITION_INFO_FOR_CIRCLE *pstPartitions, int iParNum, int iType)
{
	//MyLog(LOG_DEBUG, L"====UpdateParSizeOnCircle====");

	float fMinscale = g_data.fMinscale;
	WORD dwLeft = 0;
	WORD dwTop = 0;

	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;

	UINTN centerx = dwBGLeft + (52 + SRC_DISK_BK_WIDTH / 2) * fMinscale;

	if (0 == iType)
	{
		centerx = dwBGLeft + (52 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
	}
	else if (1 == iType)
	{
		centerx = dwBGLeft + (1165 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
	}

	UINTN centery = (WHITE_BG_TOP + 266 + SRC_DISK_BK_HEIGHT / 2 - 20) * fMinscale;
	UINTN radius = 225 * fMinscale;

	StringInfo stStringInfo;
	stStringInfo.enumFontType = FZLTHJW;
	stStringInfo.iFontSize = CalcFontSize(23);

	int iShowTextPos = 1;

	DWORD size = 0;
	CHAR16 sizeText[20] = { 0 };

	DWORD dwWidthText = 0;

	if (1 == iParNum)
	{
		size = DivU64x32(pstPartitions[0].TotalSectors, 2048);
		if (size > 1024)
		{
			size = DivU64x32(size, 1024);
			if (size > 1024)
			{
				SPrint(sizeText, 20, L"%d.%d TB", size / 1024, (size % 1024) / 10);
			}
			else
			{
				if (size <= 1)
				{
					size = 1;
				}
				SPrint(sizeText, 20, L"%d GB", size);
			}
		}
		else
		{
			if (size >= 1000 && size <= 1024)
			{
				size = 1;
				SPrint(sizeText, 20, L"%d GB", size);
			}
			else
			{
				if (size <= 1)
				{
					size = 1;
				}
				SPrint(sizeText, 20, L"%d MB", size);
			}
		}
		dwWidthText = 0;
		GetStringLen(sizeText, &stStringInfo, &dwWidthText);

		dwLeft = centerx - dwWidthText / 2;
		dwTop = centery - stStringInfo.iFontSize / 2;

		SetTextBKColor(COLOR_DEFAULT_BACKGROUND);
		DisplayStringEx(dwLeft, dwTop, COLOR_TEXT, sizeText, &stStringInfo, TRUE);
		SetMem(sizeText, 20, 0);

		return;
	}

	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		size = DivU64x32(pstPartitions[iIndexFlag].TotalSectors, 2048);
		if (size > 1024)
		{
			size = DivU64x32(size, 1024);
			if (size > 1024)
			{
				SPrint(sizeText, 20, L"%d.%d TB", size / 1024, (size % 1024) / 10);
			}
			else
			{
				if (size <= 1)
				{
					size = 1;
				}
				SPrint(sizeText, 20, L"%d GB", size);
			}
		}
		else
		{
			if (size >= 1000 && size <= 1024)
			{
				size = 1;
				SPrint(sizeText, 20, L"%d GB", size);
			}
			else
			{
				if (size <= 1)
				{
					size = 1;
				}
				SPrint(sizeText, 20, L"%d MB", size);
			}
		}
		dwWidthText = 0;
		GetStringLen(sizeText, &stStringInfo, &dwWidthText);
		//MyLog(LOG_DEBUG, L"dwWidthText %d", dwWidthText);

		//MyLog(LOG_DEBUG, L"Partitions[iIndexFlag].PartitionSizePercent % 2 == 0");

		iShowTextPos = pstPartitions[iIndexFlag].iPartitionStartPercent + pstPartitions[iIndexFlag].PartitionSizePercent / 2;
		//MyLog(LOG_DEBUG, L"ShowTextPos %d", iShowTextPos);
		//MyLog(LOG_DEBUG, L"CircleSectorPoint[%d] StartX %d StartY %d", iShowTextPos, g_CircleSectorPoint[iShowTextPos].uiStartX, g_CircleSectorPoint[iShowTextPos].uiStartY);

		if (iShowTextPos >= 1 && iShowTextPos <= 4)
		{
			dwLeft = g_CircleSectorPoint[iShowTextPos].uiStartX + 20 * fMinscale;
		}
		else if (iShowTextPos >= 5 && iShowTextPos <= 8)
		{
			dwLeft = g_CircleSectorPoint[iShowTextPos - 1].uiStartX + 20 * fMinscale;
		}
		else if (iShowTextPos >= 9 && iShowTextPos <= 12)
		{
			dwLeft = g_CircleSectorPoint[iShowTextPos].uiStartX - 20 * fMinscale - dwWidthText;
		}
		else if (iShowTextPos >= 13 && iShowTextPos <= 16)
		{
			dwLeft = g_CircleSectorPoint[iShowTextPos - 1].uiStartX - 20 * fMinscale - dwWidthText;
		}

		if (iShowTextPos >= 1 && iShowTextPos <= 4)
		{
			dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY - iShowTextPos * 8 * fMinscale;		
		}
		else if (iShowTextPos >= 5 && iShowTextPos <= 8)
		{
			dwTop = g_CircleSectorPoint[iShowTextPos - 1].uiStartY + (7 - iShowTextPos) * 8 * fMinscale;
		}
		else if (iShowTextPos >= 9 && iShowTextPos <= 10)
		{
			dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY - (iShowTextPos - 8) * 8 * fMinscale;
		}
		else if (iShowTextPos >= 11 && iShowTextPos <= 12)
		{
			dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY + (iShowTextPos - 9) * 8 * fMinscale;
		}
		else if (iShowTextPos >= 13 && iShowTextPos <= 14)
		{
			dwTop = g_CircleSectorPoint[iShowTextPos - 1].uiStartY - (16 - iShowTextPos) * 8 * fMinscale;
		}
		else if (iShowTextPos >= 15 && iShowTextPos <= 16)
		{
			dwTop = g_CircleSectorPoint[iShowTextPos - 1].uiStartY + (15 - iShowTextPos) * 8 * fMinscale;
		}
		//MyLog(LOG_DEBUG, L"Partitions[%d] sizeText: %s Left %d Top %d", iIndexFlag, sizeText, dwLeft, dwTop);

		DWORD color = (pstPartitions[iIndexFlag].color == g_CIRCLE_COLOR[0] || pstPartitions[iIndexFlag].color == g_CIRCLE_COLOR[1]) ? COLOR_TEXT : COLOR_DEFAULT_BACKGROUND;
		DWORD backcolor = (pstPartitions[iIndexFlag].color == g_CIRCLE_COLOR[0] || pstPartitions[iIndexFlag].color == g_CIRCLE_COLOR[1]) ? COLOR_DEFAULT_BACKGROUND : COLOR_TEXT;
		if (iIndexFlag >= 5 && pstPartitions[iIndexFlag].iParNumOnDisk > 6)
		{
			//MyLog(LOG_DEBUG, L"Partitions[%d] sizeText: %s Left %d Top %d", iIndexFlag, L"...", dwLeft, dwTop);
			SetTextBKColor(backcolor);
			//DisplayStringEx(dwLeft, dwTop, color, L"...", &stStringInfo, TRUE);
		}
		else
		{
			//MyLog(LOG_DEBUG, L"Partitions[%d] sizeText: %s Left %d Top %d", iIndexFlag, sizeText, dwLeft, dwTop);
			SetTextBKColor(backcolor);
			//DisplayStringEx(dwLeft, dwTop, color, sizeText, &stStringInfo, TRUE);
		}

		SetTextBKColor(backcolor);
		DisplayStringEx(dwLeft, dwTop, color, sizeText, &stStringInfo, TRUE);

		SetMem(sizeText, 10, 0);
	}
}

void UpdateParText(PARTITION_INFO_FOR_CIRCLE *pstPartitions, int iParNum, int iType)
{
	//MyLog(LOG_DEBUG, L"----UpdateParText----");

	float fMinscale = g_data.fMinscale;
	WORD dwLeft = 0;
	WORD dwTop = 0;

	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;

	UINTN centerx = dwBGLeft + (52 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
	if (0 == iType)
	{
		centerx = dwBGLeft + (52 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
	}
	else if (1 == iType)
	{
		centerx = dwBGLeft + (1165 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
	}

	UINTN centery = (WHITE_BG_TOP + 266 + SRC_DISK_BK_HEIGHT / 2 - 20) * fMinscale;;
	UINTN radius = 225 * fMinscale;

	StringInfo stStringInfo;
	stStringInfo.enumFontType = FZLTHJW;
	stStringInfo.iFontSize = CalcFontSize(26);

	int iShowTextPos = 1;

	DWORD dwWidthText = 0;
	WORD dwX = 0;
	WORD dwY = 0;

	if (1 == iParNum)
	{
		dwWidthText = 0;
		GetStringLen(pstPartitions[0].Text, &stStringInfo, &dwWidthText);

		dwLeft = centerx - dwWidthText / 2;
		dwTop = centery + radius + 18 * fMinscale;

		DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_TITLE,
			pstPartitions[0].Text,
			&stStringInfo, TRUE);

		return;
	}

	for (int iIndexFlag = 0; iIndexFlag < iParNum; iIndexFlag++)
	{
		dwWidthText = 0;
		GetStringLen(pstPartitions[iIndexFlag].Text, &stStringInfo, &dwWidthText);
		//MyLog(LOG_DEBUG, L"dwWidthText %d", dwWidthText);

		iShowTextPos = pstPartitions[iIndexFlag].iPartitionStartPercent + pstPartitions[iIndexFlag].PartitionSizePercent / 2;
		iShowTextPos -= 1;

		if (iShowTextPos >= 0 && iShowTextPos <= 7)
		{
			if (g_CircleSectorPoint[iShowTextPos].uiStartX > g_CircleSectorPoint[iShowTextPos + 1].uiStartX)
			{
				dwX = g_CircleSectorPoint[iShowTextPos].uiStartX - (g_CircleSectorPoint[iShowTextPos].uiStartX - g_CircleSectorPoint[iShowTextPos + 1].uiStartX) / 2;
			}
			else
			{
				dwX = g_CircleSectorPoint[iShowTextPos + 1].uiStartX - (g_CircleSectorPoint[iShowTextPos + 1].uiStartX - g_CircleSectorPoint[iShowTextPos].uiStartX) / 2;
			}
			dwLeft = dwX - 20 * fMinscale - dwWidthText;
		}
		else if (iShowTextPos >= 8 && iShowTextPos <= 15)
		{
			int iTempPos = iShowTextPos + 1;
			if (15 == iShowTextPos)
			{
				iTempPos = 0;
			}

			if (g_CircleSectorPoint[iShowTextPos].uiStartX < g_CircleSectorPoint[iTempPos].uiStartX)
			{
				dwX = g_CircleSectorPoint[iShowTextPos].uiStartX + (g_CircleSectorPoint[iTempPos].uiStartX - g_CircleSectorPoint[iShowTextPos].uiStartX) / 2;
			}
			else
			{
				dwX = g_CircleSectorPoint[iTempPos].uiStartX + (g_CircleSectorPoint[iShowTextPos].uiStartX - g_CircleSectorPoint[iTempPos].uiStartX) / 2;
			}
			dwLeft = dwX + 20 * fMinscale;
		}

		if (iShowTextPos >= 0 && iShowTextPos <= 7)
		{
			dwY = g_CircleSectorPoint[iShowTextPos + 1].uiStartY - g_CircleSectorPoint[iShowTextPos].uiStartY;
			//MyLog(LOG_DEBUG, L"dwY %d", dwY);
			if (dwY - stStringInfo.iFontSize > 20 * fMinscale)
			{
				dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY + (dwY - stStringInfo.iFontSize) / 2;
			}
			else
			{
				if (g_CircleSectorPoint[iShowTextPos].uiStartX > g_CircleSectorPoint[iShowTextPos+1].uiStartX)
				{
					dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY - 20 * fMinscale;
				}
				else
				{
					dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY + 20 * fMinscale;
				}				
			}
			
		}
		else if (iShowTextPos >= 8 && iShowTextPos <= 15)
		{
			int iTempPos = iShowTextPos + 1;
			if (15 == iShowTextPos)
			{
				iTempPos = 0;
			}

			dwY = g_CircleSectorPoint[iShowTextPos].uiStartY - g_CircleSectorPoint[iTempPos].uiStartY;
			//MyLog(LOG_DEBUG, L"dwY %d", dwY);
			if (dwY - stStringInfo.iFontSize > 20 * fMinscale)
			{
				dwTop = g_CircleSectorPoint[iTempPos].uiStartY + (dwY - stStringInfo.iFontSize) / 2;
			}
			else
			{
				if (g_CircleSectorPoint[iShowTextPos].uiStartX > g_CircleSectorPoint[iTempPos].uiStartX)
				{
					dwTop = g_CircleSectorPoint[iTempPos].uiStartY - 20 * fMinscale;
				}
				else
				{
					dwTop = g_CircleSectorPoint[iTempPos].uiStartY + 20 * fMinscale;
				}
			}
		}

		//if (pstPartitions[iIndexFlag].PartitionSizePercent % 2 != 0)
		//{
		//	///
		//	iShowTextPos = pstPartitions[iIndexFlag].iPartitionStartPercent + pstPartitions[iIndexFlag].PartitionSizePercent / 2;
		//	iShowTextPos -= 1;

		//	//MyLog(LOG_DEBUG, L"iShowTextPos %d", iShowTextPos);
		//	
		//	if (iShowTextPos >= 0 && iShowTextPos <= 7)
		//	{
		//		dwLeft = g_CircleSectorPoint[iShowTextPos].uiStartX - dwWidthText - (4 - iShowTextPos % 4) * 8 * fMinscale;
		//	}
		//	else if (iShowTextPos >= 8 && iShowTextPos <= 15)
		//	{
		//		dwLeft = g_CircleSectorPoint[iShowTextPos].uiStartX + (4 - iShowTextPos % 4) * 8 * fMinscale;
		//	}

		//	if (iShowTextPos >= 0 && iShowTextPos <= 3 ||
		//		iShowTextPos >= 12 && iShowTextPos <= 15)
		//	{
		//		dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY - (1 + iShowTextPos % 4) * 8 * fMinscale - stStringInfo.iFontSize;
		//	}
		//	else if (iShowTextPos >= 4 && iShowTextPos <= 11)
		//	{
		//		dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY + (1 + iShowTextPos % 4) * 8 * fMinscale;
		//	}
		//}
		//else// if (pstPartitions[iIndexFlag].PartitionSizePercent % 2 != 0)
		//{
		//	iShowTextPos = pstPartitions[iIndexFlag].iPartitionStartPercent + pstPartitions[iIndexFlag].PartitionSizePercent / 2;
		//	iShowTextPos -= 1;

		//	//MyLog(LOG_DEBUG, L"iShowTextPos %d", iShowTextPos);
		//	if (iShowTextPos >= 0 && iShowTextPos <= 7)
		//	{
		//		dwLeft = g_CircleSectorPoint[iShowTextPos].uiStartX - dwWidthText - (4 - iShowTextPos % 4) * 8 * fMinscale;
		//	}
		//	else if (iShowTextPos >= 8 && iShowTextPos <= 15)
		//	{
		//		dwLeft = g_CircleSectorPoint[iShowTextPos].uiStartX + (4 - iShowTextPos % 4) * 8 * fMinscale;
		//	}

		//	if (iShowTextPos >= 0 && iShowTextPos <= 3 ||
		//		iShowTextPos >= 12 && iShowTextPos <= 15)
		//	{
		//		dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY - (1 + iShowTextPos % 4) * 8 * fMinscale - stStringInfo.iFontSize;
		//	}
		//	else if (iShowTextPos >= 4 && iShowTextPos <= 11)
		//	{
		//		dwTop = g_CircleSectorPoint[iShowTextPos].uiStartY + (1 + iShowTextPos % 4) * 8 * fMinscale;
		//	}
		//}

		//MyLog(LOG_DEBUG, L"Pos %d dwX %d dwY %d", iShowTextPos, dwX, dwY);
		//MyLog(LOG_DEBUG, L"Par[%d].Text: %s  Left %d Top %d",
		//	iIndexFlag, pstPartitions[iIndexFlag].Text, dwLeft, dwTop);

		DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_TITLE,
			pstPartitions[iIndexFlag].Text,
			&stStringInfo, TRUE);
	}
}

//Draw part info
void UpdatePartInfo(int iDisk, int iType)
{
	MyLog(LOG_DEBUG, L"UpdatePartInfo...disk %d", iDisk);

	PARTITION_INFO_FOR_CIRCLE stPartitions[6];
	mymemset(stPartitions, 0, 6 * sizeof(PARTITION_INFO_FOR_CIRCLE));

	int iParIndex = 0;
	ULONGLONG ullTotalSectors = 0;
	GetPartInfoForDrawCircle(iDisk, stPartitions, &iParIndex, &ullTotalSectors);
	MyLog(LOG_DEBUG, L"=TotalSectors %lld, disksector: %lld ParNum %d", ullTotalSectors, g_disklist[iDisk].totalsector, iParIndex);

	CalculatePercent(stPartitions, iParIndex, ullTotalSectors);

	DWORD arrColor[16] = { 0 };
	SetColor(stPartitions, iParIndex, arrColor, 16);

	/////////////////////Draw Circle/////////////////////
	float fMinscale = g_data.fMinscale;
	WORD dwLeft = 0;
	WORD dwTop = 0;
	WORD dwWidth = 0;
	WORD dwHeight = 0;

	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;

	UINTN centerx = dwBGLeft + (52 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
	UINTN centery = (WHITE_BG_TOP + 266 + SRC_DISK_BK_HEIGHT / 2 - 20) * fMinscale;;
	UINTN radius = 225 * fMinscale;
	//DWORD color = 0x00006CC1;

	if (0 == iType)
	{
		centerx = dwBGLeft + (52 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
		centery = (WHITE_BG_TOP + 266 + SRC_DISK_BK_HEIGHT / 2 - 20) * fMinscale;
		radius = 225 * fMinscale;

		if (1440 == g_WindowWidth && 900 == g_WindowHeight)
		{
			centery = (WHITE_BG_TOP + 266 - 150 + SRC_DISK_BK_HEIGHT / 2 - 20) * fMinscale;
		}
	}
	else if (1 == iType)
	{
		centerx = dwBGLeft + (1165 + SRC_DISK_BK_WIDTH / 2) * fMinscale;
		centery = (WHITE_BG_TOP + 266 + SRC_DISK_BK_HEIGHT / 2 - 20) * fMinscale;
		radius = 225 * fMinscale;

		if (1440 == g_WindowWidth && 900 == g_WindowHeight)
		{
			centery = (WHITE_BG_TOP + 266 - 150 + SRC_DISK_BK_HEIGHT / 2 - 20) * fMinscale;
		}
	}

	if (0 == iType)
	{
		///////////////////////////////////////////////////////
		dwLeft = dwBGLeft + 52 * fMinscale;
		dwTop = (WHITE_BG_TOP + 266) * fMinscale;
		dwWidth = SRC_DISK_BK_WIDTH * fMinscale;
		dwHeight = SRC_DISK_BK_HEIGHT * fMinscale;

		if (1440 == g_WindowWidth && 900 == g_WindowHeight)
		{
			dwTop = (WHITE_BG_TOP + 266 - 150) * fMinscale;
		}
		FillRect(dwLeft, dwTop, dwWidth, dwHeight, COLOR_EXIT_MSG_BOX_BK);
		Linebox(dwLeft, dwTop, dwWidth, dwHeight, COLOR_LIST_SPLIT_LINE);

		//DrawCircleEx(centerx, centery, radius, arrColor);
		DrawCircleExByBuffer(centerx, centery, radius, arrColor);

		UpdateParSizeOnCircle(stPartitions, iParIndex, iType);
		UpdateParText(stPartitions, iParIndex, iType);
	}
	else if (1 == iType)
	{
		///////////////////////////////////////////////////////
		dwLeft = dwBGLeft + 1165 * fMinscale;
		dwTop = (WHITE_BG_TOP + 266) * fMinscale;
		dwWidth = SRC_DISK_BK_WIDTH * fMinscale;
		dwHeight = SRC_DISK_BK_HEIGHT * fMinscale;

		if (1440 == g_WindowWidth && 900 == g_WindowHeight)
		{
			dwTop = (WHITE_BG_TOP + 266 - 150) * fMinscale;
		}
		FillRect(dwLeft, dwTop, dwWidth, dwHeight, COLOR_EXIT_MSG_BOX_BK);
		Linebox(dwLeft, dwTop, dwWidth, dwHeight, COLOR_LIST_SPLIT_LINE);

		//DrawCircleEx(centerx, centery, radius, arrColor);
		DrawCircleExByBuffer(centerx, centery, radius, arrColor);
		UpdateParSizeOnCircle(stPartitions, iParIndex, iType);
		UpdateParText(stPartitions, iParIndex, iType);
	}
	
	//MyLog(LOG_DEBUG, L"UpdatePartInfo end");
}

BOOL SortDiskInfo(DISKINFO_TMP *arrDisklist, int iArrNum)
{
	//对分区信息进行排序
	DISKINFO_TMP diskInfoItem;
	for (WORD iIndex = 0; iIndex < iArrNum; iIndex++)
	{
		for (WORD jIndex = iIndex + 1; jIndex < iArrNum; jIndex++)
		{
			if (arrDisklist[iIndex].stDisk.totalsector < arrDisklist[jIndex].stDisk.totalsector)
			{
				CopyMem(&diskInfoItem, &arrDisklist[iIndex], sizeof(DISKINFO_TMP));
				CopyMem(&arrDisklist[iIndex], &arrDisklist[jIndex], sizeof(DISKINFO_TMP));
				CopyMem(&arrDisklist[jIndex], &diskInfoItem, sizeof(DISKINFO_TMP));
			}
		}
	}

	return TRUE;
}

void GetSrcDisk(CHAR16 *res, int *piCurSelect, int *piDiskNum)
{
	if (NULL == res || NULL == piCurSelect || NULL == piDiskNum)
	{
		MyLog(LOG_DEBUG, L"GetSrcDisk Invalid argument.\n");
		return;
	}

	DISKINFO_TMP arrDisklist[MAX_DISK_NUM];
	mymemset(arrDisklist, 0, sizeof(arrDisklist));

	for (WORD iIndex = 0; iIndex < g_disknum; iIndex++)
	{
		arrDisklist[iIndex].iOriIndex = iIndex;
		CopyMem(&arrDisklist[iIndex].stDisk, &g_disklist[iIndex], sizeof(DISKINFO));
	}

	SortDiskInfo(arrDisklist, g_disknum);

	int i = 0;
	*piCurSelect = -1;
	*piDiskNum = 0;

	CHAR16 buffer[30];
	SetMem(buffer, 30 * sizeof(CHAR16), 0);

	for (i = 0; i < g_disknum; i++)
	{
		if (GetPartitionNumberOnDisk(arrDisklist[i].iOriIndex) <= 0)
		{
			MyLog(LOG_DEBUG, L"Skip disk %d which partition number is 0.\n", i);
			continue;
		}

		if (!((arrDisklist[i].stDisk.uiDevicePathProtocolType == 3) && (arrDisklist[i].stDisk.uiDevicePathProtocolSubType == 5)))//本地盘
		{
			SetMem(buffer, 30 * sizeof(CHAR16), 0);
			//SPrint(buffer, 100, L"i:%d-%s-%d-%d\n", i, arrDisklist[i].diskname, arrDisklist[i].bHasOKR, arrDisklist[i].bHasWindows);
			SPrint(buffer, 30 * sizeof(CHAR16), L"%02d", arrDisklist[i].iOriIndex);
			//MyLog(LOG_DEBUG, buffer);
			StrCat(res, buffer);
			//MyLog(LOG_DEBUG, L"res:%s\n", res);

			if (-1 == *piCurSelect && arrDisklist[i].stDisk.bHasWindows)
			{
				*piCurSelect = *piDiskNum;
			}
			(*piDiskNum)++;
		}
	}

	for (i = 0; i < g_disknum; i++)
	{
		if (GetPartitionNumberOnDisk(arrDisklist[i].iOriIndex) <= 0)
		{
			MyLog(LOG_DEBUG, L"Skip disk %d which partition number is 0.\n", i);
			continue;
		}

		if ((arrDisklist[i].stDisk.uiDevicePathProtocolType == 3) && (arrDisklist[i].stDisk.uiDevicePathProtocolSubType == 5))//外接盘
		{			
			SetMem(buffer, 30 * sizeof(CHAR16), 0);
			//SPrint(buffer, 100, L"i:%d-%s-%d-%d\n", i, arrDisklist[i].diskname, arrDisklist[i].bHasOKR, arrDisklist[i].bHasWindows);
			SPrint(buffer, 30 * sizeof(CHAR16), L"%02d", arrDisklist[i].iOriIndex);
			//MyLog(LOG_DEBUG, buffer);
			StrCat(res, buffer);
			//MyLog(LOG_DEBUG, L"res:%s\n", res);

			if (-1 == *piCurSelect && arrDisklist[i].stDisk.bHasWindows)
			{
				*piCurSelect = *piDiskNum;
			}
			(*piDiskNum)++;
		}
	}

	if (-1 == *piCurSelect)
	{
		*piCurSelect = 0;
	}

	MyLog(LOG_DEBUG, L"GetSrcDisk res:%s CurSelect:%d disknum:%d\n", res, *piCurSelect, *piDiskNum);
}

void GetDstDisk(CHAR16 *res, int *piCurSelect, int *piDiskNum)
{
	if (NULL == res || NULL == piCurSelect || NULL == piDiskNum)
	{
		MyLog(LOG_DEBUG, L"GetDstDisk Invalid argument.\n");
		return;
	}

	DISKINFO_TMP arrDisklist[MAX_DISK_NUM];
	mymemset(arrDisklist, 0, sizeof(arrDisklist));

	for (WORD iIndex = 0; iIndex < g_disknum; iIndex++)
	{
		arrDisklist[iIndex].iOriIndex = iIndex;
		CopyMem(&arrDisklist[iIndex].stDisk, &g_disklist[iIndex], sizeof(DISKINFO));
	}
	
	SortDiskInfo(arrDisklist, g_disknum);

	int i = 0;
	*piCurSelect = 0;

	CHAR16 buffer[30];
	SetMem(buffer, 30 * sizeof(CHAR16), 0);
	ULONGLONG ullLarDiskSize = 0;

	for (i = 0; i < g_disknum; i++)
	{
		//MyLog(LOG_DEBUG, L"Filt not available disk.\n");
		if (!arrDisklist[i].stDisk.bHasOKR && !arrDisklist[i].stDisk.bHasWindows) //过滤掉有系统分区和有OKR的磁盘
		{
			if ((arrDisklist[i].stDisk.uiDevicePathProtocolType == 3) && (arrDisklist[i].stDisk.uiDevicePathProtocolSubType == 5))//外接盘
			{
				SetMem(buffer, 30 * sizeof(CHAR16), 0);
				SPrint(buffer, 30 * sizeof(CHAR16), L"%02d", arrDisklist[i].iOriIndex);
				//MyLog(LOG_DEBUG, buffer);
				StrCat(res, buffer);
				//MyLog(LOG_DEBUG, L"res:%s\n", res);

				if (ullLarDiskSize < arrDisklist[i].stDisk.totalsector)
				{
					*piCurSelect = *piDiskNum;
					ullLarDiskSize = arrDisklist[i].stDisk.totalsector;
				}

				(*piDiskNum)++;
			}
		}
	}

	for (i = 0; i < g_disknum; i++)
	{
		//MyLog(LOG_DEBUG, L"Filt not available disk.\n");
		if (!arrDisklist[i].stDisk.bHasOKR && !arrDisklist[i].stDisk.bHasWindows) //过滤掉有系统分区和有OKR的磁盘
		{
			if (!((arrDisklist[i].stDisk.uiDevicePathProtocolType == 3) && (arrDisklist[i].stDisk.uiDevicePathProtocolSubType == 5)))//本地盘
			{
				SetMem(buffer, 30 * sizeof(CHAR16), 0);
				SPrint(buffer, 30 * sizeof(CHAR16), L"%02d", arrDisklist[i].iOriIndex);
				//MyLog(LOG_DEBUG, buffer);
				StrCat(res, buffer);
				//MyLog(LOG_DEBUG, L"res:%s\n", res);

				if (ullLarDiskSize < arrDisklist[i].stDisk.totalsector)
				{
					*piCurSelect = *piDiskNum;
					ullLarDiskSize = arrDisklist[i].stDisk.totalsector;
				}

				(*piDiskNum)++;
			}
		}
	}

	MyLog(LOG_DEBUG, L"GetDstDisk res:%s CurSelect:%d diskNum:%d\n", res, *piCurSelect, *piDiskNum);
}

void UpdateSrcDiskCombobox(COMBOBOX *combobox)
{
	float fMinscale = g_data.fMinscale;
	WORD dwLeft = 0;
	WORD dwTop = 0;
	WORD dwWidth = 0;
	WORD dwHeight = 0;
	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;

	///
	dwLeft = dwBGLeft + 274 * fMinscale;
	dwTop = COMBOBOX_DISK_TOP * fMinscale;
	dwWidth = SRC_COMBOBOX_DISK_WIDTH * fMinscale;
	dwHeight = SRC_COMBOBOX_DISK_HEIGHT * fMinscale;

	CHAR16 res[100];
	SetMem(res, 100 * sizeof(CHAR16), 0);

	int iCurSelect = 0;
	int iDiskNum = 0;

	GetSrcDisk(res, &iCurSelect, &iDiskNum);
	MyLog(LOG_DEBUG, L"src res: %s CurSelect:%d", res, iCurSelect);
	
	Combobox_init(combobox, dwLeft, dwTop, dwWidth, dwHeight, res, 2, iDiskNum, 64 * fMinscale, iCurSelect);
	combobox->controlinfo.sendmessage = SRCCombobox_DispatchMsgEx;
}

void UpdateDstDiskCombobox(COMBOBOX *combobox)
{
	float fMinscale = g_data.fMinscale;
	WORD dwLeft = 0;
	WORD dwTop = 0;
	WORD dwWidth = 0;
	WORD dwHeight = 0;
	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;

	///
	dwLeft = dwBGLeft + 1423 * fMinscale;
	dwTop = COMBOBOX_DISK_TOP * fMinscale;
	dwWidth = DST_COMBOBOX_DISK_WIDTH * fMinscale;
	dwHeight = DST_COMBOBOX_DISK_HEIGHT * fMinscale;
		
	CHAR16 res[100];
	SetMem(res, 100 * sizeof(CHAR16), 0);

	int iCurSelect = 0;
	int iDiskNum = 0;

	GetDstDisk(res, &iCurSelect, &iDiskNum);
	MyLog(LOG_DEBUG, L"dst res: %s, CurSelect:%d DiskNum: %d\n", res, iCurSelect, iDiskNum);

	Combobox_init(combobox, dwLeft, dwTop, dwWidth, dwHeight, res, 2, iDiskNum, 64 * fMinscale, iCurSelect);
	combobox->controlinfo.sendmessage = DSTCombobox_DispatchMsgEx;
}

int GetSelectedDiskIndex(COMBOBOX *pcombo)
{
	int iDisk = -1;
	if (NULL != pcombo)
	{
		CHAR16 text[10] = { 0 };
		SetMem(text, 10 * sizeof(CHAR16), 0);

		StrnCpy(text, (CHAR16*)(pcombo->name) + pcombo->whichselect * pcombo->size_of_item, pcombo->size_of_item);
		iDisk = StrDecimalToUintn(text);
		if (iDisk < 0 || iDisk >= g_disknum)
		{
			iDisk = -1;
		}
	}

	MyLog(LOG_DEBUG, L"GetSelectedDiskIndex Disk: %d", iDisk);
	return iDisk;
}

////////////////////////Recovery face/////////////////////////////////////////
int DoCloneFace(int indexSource, int indexDes)
{
	int iReturnValue = -1;  //return value, reboot or shutdown
	
	MyLog(LOG_DEBUG, L"[DoCloneFace]Enter DoCloneFace.\n");
	//设置整个背景为蓝色
	ClearScreen();
	//绘制出磁盘克隆的界面
	struct BUTTON buttonctrl[1];
	struct WINDOW win;

	PROCESSBOX progress;
	int nRet;
	BYTE oldstate;
	RECT rc;
	//WORD x, y;

	//MyLog(LOG_ERROR, L"----DoCloneFace...\n");

	CopyMem(&rc, &g_data.rWnd, sizeof(RECT));

	oldstate = EnableMouse(FALSE);
	hidemouse();
	float fMinscale = g_data.fMinscale;

	WORD dwLeft = 0;
	WORD dwTop = 0;
	WORD dwWidth = 0;
	WORD dwHeight = 0;

	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;
	//DWORD dwBGTop = (g_WindowHeight - WHITE_BG_HEIGHT * fMinscale) / 2;

	//Backup button
	dwLeft = BACKUP_BUTTON_LEFT * fMinscale;
	dwTop = BACKUP_BUTTON_TOP * fMinscale;
	dwWidth = BACKUP_BUTTON_SIZE * fMinscale;
	dwHeight = BACKUP_BUTTON_SIZE * fMinscale;

	if (g_WindowWidth <= 1024 && g_WindowHeight <= 768)
	{
		dwLeft = BACKUP_BUTTON_LEFT * 0.5;
		dwTop = BACKUP_BUTTON_TOP * 0.5;
		dwWidth = BACKUP_BUTTON_SIZE * 0.5;
		dwHeight = BACKUP_BUTTON_SIZE * 0.5;
	}

	hidemouse();

	DrawLine(dwLeft - 1, dwTop - 1, dwWidth + 2, dwHeight + 2, COLOR_DEFAULT_BACKGROUND);

	//WORD presspcxGoBack = GetImageFileId(IMG_FILE_BUTTON_GO_BACK_PRESS); //IMG_FILE_BUTTON_GO_BACK_PRESS;
	//WORD focuspcxGoBack = GetImageFileId(IMAG_FILE_GOBACK_FOCUS); //IMAG_FILE_GOBACK_FOCUS;
	//WORD unfocuspcxGoBack = GetImageFileId(IMG_FILE_GOBACK); //IMG_FILE_GOBACK;
	////if (0.5 >= fMinscale)
	////{
	////	presspcxGoBack = IMG_FILE_BUTTON_GO_BACK_S_PRESS;
	////	focuspcxGoBack = IMG_FILE_BUTTON_GO_BACK_S_FOCUS;
	////	unfocuspcxGoBack = IMG_FILE_BUTTON_GO_BACK_S_UNFOCUS;
	////}
	//Button_init(&buttonctrl[0], dwLeft, dwTop, dwWidth, dwHeight,
	//	presspcxGoBack, focuspcxGoBack, unfocuspcxGoBack, 0);
	//Button_show((PCONTROL)&buttonctrl[0]);

	//buttonctrl[0].controlinfo.control_id = IDCANCEL;
	//buttonctrl[0].controlinfo.sendmessage = btn_default;

	//Window_init(&win, NULL);

	//ClearScreen();

	DrawWhiteBK();

	StringInfo stStringInfoRECOVERY_SYSTEM;
	stStringInfoRECOVERY_SYSTEM.enumFontType = FZLTZHJW;
	stStringInfoRECOVERY_SYSTEM.iFontSize = CalcFontSize(90); //90 * g_data.fFontScale;

	dwWidth = 0;
	GetStringLen(STRING_CLONE_DISK, &stStringInfoRECOVERY_SYSTEM, &dwWidth);
	dwLeft = (g_WindowWidth - dwWidth) / 2;
	dwTop = REC_PAGE_SUB_TITLE_TOP * fMinscale;
	if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (REC_PAGE_SUB_TITLE_TOP - 150) * fMinscale;
	}
	DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_TITLE, STRING_CLONE_DISK, &stStringInfoRECOVERY_SYSTEM, TRUE);

	StringInfo stStringInfoREMAIN_TIME;
	stStringInfoREMAIN_TIME.enumFontType = FZLTHJW;
	stStringInfoREMAIN_TIME.iFontSize = CalcFontSize(40); //40 * g_data.fFontScale;

	dwWidth = 0;
	GetStringLen(STRING_PREPARE_CLONE, &stStringInfoREMAIN_TIME, &dwWidth);

	dwLeft = (g_WindowWidth - dwWidth) / 2;
	dwTop = REC_PAGE_REAMIN_TIME_TEXT_TOP * fMinscale;
	if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (REC_PAGE_REAMIN_TIME_TEXT_TOP - 150) * fMinscale;
	}
	DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_CONTENT, STRING_PREPARE_CLONE, &stStringInfoREMAIN_TIME, TRUE);

	StringInfo stStringInfoRECOVERY_INFO;
	stStringInfoRECOVERY_INFO.enumFontType = FZLTHJW;
	stStringInfoRECOVERY_INFO.iFontSize = CalcFontSize(30); //(int)(30 * g_data.fFontScale + 0.5);

	dwWidth = 0;
	GetStringLen(STRING_CLONE_INFO, &stStringInfoRECOVERY_INFO, &dwWidth);
	dwLeft = (g_WindowWidth - dwWidth) / 2;
	dwTop = REC_PAGE_INFO_TOP * fMinscale;
	if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (REC_PAGE_INFO_TOP - 150) * fMinscale;
	}
	DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_CONTENT, STRING_CLONE_INFO, &stStringInfoRECOVERY_INFO, TRUE);

	dwLeft = (g_WindowWidth - REC_PAGE_PROGRESS_WIDTH * fMinscale) / 2;
	dwTop = REC_PAGE_PROGRESS_TOP * fMinscale;
	dwWidth = REC_PAGE_PROGRESS_WIDTH * fMinscale;
	dwHeight = PROGRESS_HEIGHT * fMinscale;
	if (g_WindowWidth <= 1024 && g_WindowHeight <= 768)
	{
		dwHeight = PROGRESS_HEIGHT * 0.5;
	}
	else if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (REC_PAGE_PROGRESS_TOP - 150) * fMinscale;
	}

	Processbox_init(&progress, dwLeft, dwTop, dwWidth, dwHeight);
	Processbox_show((PCONTROL)&progress);

	dwLeft = dwBGLeft;
	dwTop = REC_PAGE_TITLE_TOP * fMinscale;
	dwWidth = REC_PAGE_TITLE_WIDTH * fMinscale;
	dwHeight = REC_PAGE_TITLE_HEIGHT * fMinscale;

	WORD dwWidthBK = (MAIN_PAGE_TITLE_WIDTH + 10) * fMinscale;

	//linw:磁盘克隆的title替换图
	WORD unfocuspcxSysR = GetImageFileId(IMAG_FILE_DIS_CLONE_TITLE);

	if (g_WindowWidth <= 1024 && g_WindowHeight <= 768)
	{
		dwLeft = dwBGLeft;
		dwTop = (REC_PAGE_TITLE_TOP - 100) * 0.5;
		dwWidth = REC_PAGE_TITLE_WIDTH * 0.5;
		dwHeight = REC_PAGE_TITLE_HEIGHT * 0.5;
		dwWidthBK = (MAIN_PAGE_TITLE_WIDTH + 10) * 0.5;
	}
	else if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (REC_PAGE_TITLE_TOP - 150) * fMinscale;
	}

	DrawLine(dwLeft, dwTop, dwWidthBK, dwHeight, COLOR_DEFAULT_BACKGROUND);

	DisplayImgEx(dwLeft, dwTop, dwWidth, dwHeight, unfocuspcxSysR, FALSE);

	DisplayLogo();

	hidemouse();

	//nRet = DoClone(indexSource, indexDes, (PCONTROL)&progress);
	//nRet = DoCloneEx(indexSource, indexDes, (PCONTROL)&progress);
	nRet = DoCloneExEx(indexSource, indexDes, (PCONTROL)&progress);

	EnableMouse(oldstate);
	showmouse();

	MyLog(LOG_DEBUG, L"DoClone nRet:%d.\n", nRet);

	//克隆结束后，无论成功失败，都更新disk和partition状态
	GetDiskInfo();
	GetPartitionInfo();

	if (nRet == 0)
	{
		MyLog(LOG_DEBUG, L"[DoClone]DoClone Succed!!!\n");
		//如果克隆的磁盘有Windows，提示移除目标磁盘，如果是从SATA到NVME，执行解决首次进入windows蓝屏的问题，删除注册表
		MyLog(LOG_DEBUG, L"Begin process reg!\n");
		int iOSPartIndex = -1;
		if (GetPartitionOnDisk(indexDes, &iOSPartIndex))
		{
			MyLog(LOG_DEBUG, L"iOSPartIndex:%d\n", iOSPartIndex);
			if (iOSPartIndex >= 0 && iOSPartIndex < g_dwTotalPartitions)
			{
				//Delete reg
				MyLog(LOG_DEBUG, L"Excute DelRegNode!\n");
				DelRegNode(iOSPartIndex);
			}
			DrawMsgBoxEx(STRING_DISK_CLONE_SUC_REMOVE_INFO, IDOK, -1, TYPE_INFO);
		}
		else
		{
			//RecoverCompleteUIMsgbox(USER_COMMAND_DISKCLONE);
			RecoverCompleteUIMsgboxEx(USER_COMMAND_DISKCLONE, 1, STRING_DISK_CLONE_SUCCESS_DES);
		}

		iReturnValue = 0;
	}
	else if (nRet == -1)
	{
		MyLog(LOG_DEBUG, L"[DoClone]DoClone Read Failed!!!\n");
		RecoverCompleteUIMsgboxEx(USER_COMMAND_DISKCLONE, 0, STRING_ERROR_READ_CLONE);
	}
	else if (nRet == -2)
	{
		MyLog(LOG_DEBUG, L"[DoClone]DoClone Write Failed!!!\n");
		RecoverCompleteUIMsgboxEx(USER_COMMAND_DISKCLONE, 0, STRING_ERROR_WRITE_CLONE);
	}
	//else if (nRet == -3)
	//{
	//	//参数无效
	//	MyLog(LOG_DEBUG, L"[DoClone]DoClone Invalid parameter!!!\n");
	//}
	else
	{
		MyLog(LOG_DEBUG, L"[DoClone]DoClone failed!!!Ret %d\n", nRet);
		RecoverCompleteUIMsgboxEx(USER_COMMAND_DISKCLONE, 0, STRING_ERROR_CLONE);
	}

	MyLog(LOG_DEBUG, L"[DoClone]DoClone iReturnValue:%d.\n", iReturnValue);

	//logflush(TRUE);
	SaveLog(-1);

	return iReturnValue;
	//return 0;
}

//////////////////////////////////////////////////////////////////////////////////
//窗口消息函数
void SelectCloneDiskWindow_Dispatchmsg(PWINDOW pwin, struct DM_MESSAGE *dmmessage)
{
	Window_Dispatchmsg(pwin, dmmessage);

	if (pwin->ifexit == 1)
	{
		return;
	}

	//按下alt+x后退出程序，就会退出到shell，而不是重启
	if (IsAltPressed())
	{
		if (dmmessage->message == 'x' || dmmessage->message == 'X')
		{
			g_data.bExitToShell = TRUE;
		}
	}

	if (IsCtrlPressed())
	{
		switch (dmmessage->message)
		{
		case 'd':
		case 'D':
		case 'd' - 0x60:

			g_data.bDebug ^= TRUE;
			if (g_data.bDebug) {
				g_data.LogLevel = LOG_DEBUG;
				MyLog(LOG_MESSAGE, L"debug mode on.");
			}
			else {
				g_data.LogLevel = LOG_ERROR;
				MyLog(LOG_MESSAGE, L"debug mode off.");

				if (g_data.LogY != LOG_GRAPHIC_Y - 20)
					PutImgEx(LOG_GRAPHIC_X, LOG_GRAPHIC_Y, LOG_GRAPHIC_WIDTH, LOG_GRAPHIC_HEIGHT, g_data.dbgBackground);
				g_data.bRefeshDebugInfo = TRUE;
			}
			break;
		default:
			break;
		}
	}
}

/////////////////////////////////////////Select Clone Disk Face//////////////////////////////////////////////////////////
int SelectCloneDiskFace(int *piSrcDiskIndex, int *piDstDiskIndex)
{
	if (NULL == piSrcDiskIndex || NULL == piDstDiskIndex)
	{
		return -1;
	}

	struct BUTTON buttonctrl[3];
	struct WINDOW win;
	DWORD ret = -1;

	COMBOBOX srcCombobox;
	COMBOBOX dstCombobox;

	MyLog(LOG_ERROR, L"-------------SelectCloneDiskFace...\n");

	////Test
	//g_data.bDebug = TRUE;
	//if (g_data.bDebug) {
	//	g_data.LogLevel = LOG_DEBUG;
	//	MyLog(LOG_MESSAGE, L"debug mode on.");
	//}
	//else {
	//	g_data.LogLevel = LOG_ERROR;
	//	MyLog(LOG_MESSAGE, L"debug mode off.");

	//	if (g_data.LogY != LOG_GRAPHIC_Y - 20)
	//		PutImgEx(LOG_GRAPHIC_X, LOG_GRAPHIC_Y, LOG_GRAPHIC_WIDTH, LOG_GRAPHIC_HEIGHT, g_data.dbgBackground);
	//	g_data.bRefeshDebugInfo = TRUE;
	//}

	showmouse();

	/////////////////////////UI////////////////////////////////
	float fMinscale = g_data.fMinscale;
	WORD dwLeft = 0;
	WORD dwTop = 0;
	WORD dwWidth = 0;
	WORD dwHeight = 0;

	int disknum = 0;

	DWORD dwBGLeft = (g_WindowWidth - WHITE_BG_WIDTH * fMinscale) / 2;

	dwLeft = dwBGLeft + (WHITE_BG_WIDTH - SEL_BK_PAR_BK_BUTTON_WIDTH - SEL_BK_PAR_BK_BUTTON_RIGHT) * fMinscale;
	dwTop = SEL_BK_PAR_BK_BUTTON_TOP * fMinscale;
	dwWidth = SEL_BK_PAR_BK_BUTTON_WIDTH * fMinscale;
	dwHeight = SEL_BK_PAR_BK_BUTTON_HEIGHT * fMinscale;
	if (g_WindowWidth <= 1024 && g_WindowHeight <= 768)
	{
		dwHeight = SEL_BK_PAR_BK_BUTTON_HEIGHT * 0.5;
	}
	else if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (SEL_BK_PAR_BK_BUTTON_TOP - 150) * fMinscale;
	}
	Button_init(&buttonctrl[0], dwLeft, dwTop, dwWidth, dwHeight,
		IMG_FILE_BTN_BACKUP1_PRESS, IMG_FILE_BTN_BACKUP1_FOCUS, IMG_FILE_BTN_BACKUP1_NORMAL, 1);


	dwLeft = BACKUP_BUTTON_LEFT * fMinscale;
	dwTop = BACKUP_BUTTON_TOP * fMinscale;
	dwWidth = BACKUP_BUTTON_SIZE * fMinscale;
	dwHeight = BACKUP_BUTTON_SIZE * fMinscale;

	if (g_WindowWidth <= 1024 && g_WindowHeight <= 768)
	{
		dwLeft = BACKUP_BUTTON_LEFT * 0.5;
		dwTop = BACKUP_BUTTON_TOP * 0.5;
		dwWidth = BACKUP_BUTTON_SIZE * 0.5;
		dwHeight = BACKUP_BUTTON_SIZE * 0.5;
	}

	WORD presspcxGoBack = GetImageFileId(IMG_FILE_BUTTON_GO_BACK_PRESS);
	WORD focuspcxGoBack = GetImageFileId(IMAG_FILE_GOBACK_FOCUS);
	WORD unfocuspcxGoBack = GetImageFileId(IMG_FILE_GOBACK);

	Button_init(&buttonctrl[1], dwLeft, dwTop, dwWidth, dwHeight,
		presspcxGoBack, focuspcxGoBack, unfocuspcxGoBack, 0);

	buttonctrl[0].controlinfo.control_id = IDB_BTN_DISK_CLONE;
	buttonctrl[0].controlinfo.sendmessage = btn_default;

	buttonctrl[1].controlinfo.control_id = IDCANCEL;
	buttonctrl[1].controlinfo.sendmessage = btn_default;

	UpdateSrcDiskCombobox(&srcCombobox);
	UpdateDstDiskCombobox(&dstCombobox);

	Window_init(&win, NULL);
	win.msgfunc = SelectCloneDiskWindow_Dispatchmsg;
	win.windowID = 700;

	hidemouse();

	/////////Draw/////////
	ClearScreen();

	DrawWhiteBK();

	///////////////////////////////////////////////////////
	dwLeft = dwBGLeft + 52 * fMinscale;
	dwTop = (WHITE_BG_TOP + 266) * fMinscale;
	dwWidth = SRC_DISK_BK_WIDTH * fMinscale;
	dwHeight = SRC_DISK_BK_HEIGHT * fMinscale;

	if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (WHITE_BG_TOP + 266 - 150) * fMinscale;
	}
	FillRect(dwLeft, dwTop, dwWidth, dwHeight, COLOR_EXIT_MSG_BOX_BK);
	Linebox(dwLeft, dwTop, dwWidth, dwHeight, COLOR_LIST_SPLIT_LINE);

	///////////////////////////////////////////////////////
	dwLeft = dwBGLeft + 1165 * fMinscale;
	dwTop = (WHITE_BG_TOP + 266) * fMinscale;
	dwWidth = SRC_DISK_BK_WIDTH * fMinscale;
	dwHeight = SRC_DISK_BK_HEIGHT * fMinscale;

	if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (WHITE_BG_TOP + 266 - 150) * fMinscale;
	}
	FillRect(dwLeft, dwTop, dwWidth, dwHeight, COLOR_EXIT_MSG_BOX_BK);
	Linebox(dwLeft, dwTop, dwWidth, dwHeight, COLOR_LIST_SPLIT_LINE);

	Window_addctl(&win, (PCONTROL)&buttonctrl[0]);
	Window_addctl(&win, (PCONTROL)&buttonctrl[1]);
	Window_addctl(&win, (PCONTROL)&srcCombobox);
	Window_addctl(&win, (PCONTROL)&dstCombobox);

	//input sub title
	dwLeft = dwBGLeft + SEL_BK_PAR_SEL_POS_TEXT_LEFT * fMinscale;
	dwTop = SEL_BK_PAR_SEL_POS_TEXT_TOP * fMinscale;
	if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (SEL_BK_PAR_SEL_POS_TEXT_TOP - 150) * fMinscale;
	}
	StringInfo stStringInfoBACKUPHINT;
	stStringInfoBACKUPHINT.enumFontType = FZLTZHJW;
	stStringInfoBACKUPHINT.iFontSize = CalcFontSize(50);
	DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_TITLE, STRING_SELECT_SRC_DST_DISK, &stStringInfoBACKUPHINT, TRUE);
	   	  
	//info 1
	dwLeft = dwBGLeft + 50 * fMinscale;	
	dwTop = (WHITE_BG_TOP + 266 + 644 + 51) * fMinscale;
	StringInfo stStringInDiskClone;
	stStringInDiskClone.enumFontType = FZLTHJW;
	stStringInDiskClone.iFontSize = CalcFontSize(30);

	//if (g_WindowWidth <= 1024 && g_WindowHeight <= 768)
	//{
	//	dwTop = (WHITE_BG_TOP + 266 + 644 + 51) * 0.5;
	//}
	//else if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	//{
	//	dwTop = (WHITE_BG_TOP - 150 + WHITE_BG_HEIGHT - SEL_BK_PAR_INFO_PAR_TEXT_BOTTOM) * fMinscale;
	//}

	DisplayStringInRectEx(dwLeft, dwTop + stStringInDiskClone.iFontSize / 4, 1392, 240, COLOR_TEXT_INFO, STRING_DISK_CLONE_CONTENT_START, &stStringInDiskClone, 0);
	
	dwLeft = dwBGLeft + 50 * fMinscale + 20 * fMinscale;
	DisplayStringInRectEx(dwLeft, dwTop, 1392, 240, COLOR_TEXT_INFO, STRING_DISK_CLONE_CONTENT, &stStringInDiskClone, 0);

	////BTN
	dwLeft = dwBGLeft;
	dwTop = SEL_BK_PAR_TITLE_TOP * fMinscale;
	dwWidth = SEL_BK_PAR_TITLE_WIDTH * fMinscale;
	dwHeight = SEL_BK_PAR_TITLE_HEIGHT * fMinscale;
	WORD unfocuspcxSysBk = GetImageFileId(IMAG_FILE_DIS_CLONE_TITLE);
	if (g_WindowWidth <= 1024 && g_WindowHeight <= 768)
	{
		dwLeft = dwBGLeft;
		dwTop = (SEL_BK_PAR_TITLE_TOP - 100) * 0.5;
		dwWidth = SEL_BK_PAR_TITLE_WIDTH * 0.5;
		dwHeight = SEL_BK_PAR_TITLE_HEIGHT * 0.5;
	}
	else if (1440 == g_WindowWidth && 900 == g_WindowHeight)
	{
		dwTop = (SEL_BK_PAR_TITLE_TOP - 150) * fMinscale;
	}
	DisplayImgEx(dwLeft, dwTop, dwWidth, dwHeight, unfocuspcxSysBk, FALSE);

	///SRC Disk
	dwLeft = dwBGLeft + 52 * fMinscale;
	dwTop = DISK_CLONE_PAGE_DISK_IMG_TOP * fMinscale;
	dwWidth = DISK_CLONE_PAGE_DISK_IMG_WIDTH * fMinscale;
	dwHeight = DISK_CLONE_PAGE_DISK_IMG_HEIGHT * fMinscale;
	WORD unfocuspcxSrcDisk = GetImageFileId(IMG_FILE_CLONE_DISK_IMG);
	DisplayImgEx(dwLeft, dwTop, dwWidth, dwHeight, unfocuspcxSrcDisk, FALSE);

	StringInfo stStringInfoContent;
	stStringInfoContent.enumFontType = FZLTHJW;
	stStringInfoContent.iFontSize = CalcFontSize(30);

	dwLeft = dwBGLeft + (52 + DISK_CLONE_PAGE_DISK_IMG_WIDTH + 14) * fMinscale;
	dwTop = (WHITE_BG_TOP + 178) * fMinscale;
	DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_INFO, STRING_SRC_DISK, &stStringInfoContent, TRUE);

	int iDiskIndex = GetSelectedDiskIndex(&srcCombobox);
	if (-1 != iDiskIndex)
	{
		UpdatePartInfo(iDiskIndex, 0);
		UpdateDiskSize(iDiskIndex, 0);
	}

	///Dst Disk
	dwLeft = dwBGLeft + 1165 * fMinscale;
	dwTop = DISK_CLONE_PAGE_DISK_IMG_TOP * fMinscale;
	dwWidth = DISK_CLONE_PAGE_DISK_IMG_WIDTH * fMinscale;
	dwHeight = DISK_CLONE_PAGE_DISK_IMG_HEIGHT * fMinscale;
	WORD unfocuspcxDstDisk = GetImageFileId(IMG_FILE_CLONE_DISK_IMG);
	DisplayImgEx(dwLeft, dwTop, dwWidth, dwHeight, unfocuspcxDstDisk, FALSE);

	dwLeft = dwBGLeft + (1165 + DISK_CLONE_PAGE_DISK_IMG_WIDTH + 14) * fMinscale;
	dwTop = (WHITE_BG_TOP + 178) * fMinscale;
	DisplayStringEx(dwLeft, dwTop, COLOR_TEXT_INFO, STRING_DST_DISK, &stStringInfoContent, TRUE);
	
	iDiskIndex = GetSelectedDiskIndex(&dstCombobox);
	if (-1 != iDiskIndex)
	{
		UpdatePartInfo(iDiskIndex, 1);
		UpdateDiskSize(iDiskIndex, 1);
	}

	///ARROW
	dwLeft = (g_WindowWidth - ARROW_WIDTH * fMinscale) / 2;
	dwTop = ARROW_TOP * fMinscale;
	dwWidth = ARROW_WIDTH * fMinscale;
	dwHeight = ARROW_HEIGHT * fMinscale;
	WORD unfocuspcxDisk = GetImageFileId(IMG_FILE_CLONE_ARROW);
	DisplayImgEx(dwLeft, dwTop, dwWidth, dwHeight, unfocuspcxDisk, FALSE);

	DisplayLogo();

	showmouse();

	if (g_data.bDebug)
		MyLogString(NULL);

	do
	{
		Window_reset(&win);

		ret = Window_run(&win);

		*piSrcDiskIndex = GetSelectedDiskIndex(&srcCombobox);
		*piDstDiskIndex = GetSelectedDiskIndex(&dstCombobox);

		MyLog(LOG_DEBUG, L"src disk: %d, dst disk: %d", *piSrcDiskIndex, *piDstDiskIndex);

		///when select clone btn
		if (ret == IDB_BTN_DISK_CLONE)
		{
			MyLog(LOG_DEBUG, L"ret == IDB_BTN_DISK_CLONE");
			//linw:测试使用
			//int i = 0;
			//for (i = 0; i < g_disknum; i++)
			//{
			//	CHAR16 buffer[100];
			//	SetMem(buffer, 200, 0);
			//	SPrint(buffer, 100, L"i:%d - %a - %s\n", i, g_disklist[i].disksn, g_disklist[i].diskname);
			//	MyLog(LOG_DEBUG, buffer);
			//}
			//int iSourceIndex = (UINT8)getch() - 48;
			//int iDesIndex = (UINT8)getch() - 48;

			int iSourceIndex = *piSrcDiskIndex;
			int iDesIndex = *piDstDiskIndex;

			//linw:源与目标相同
			if (iSourceIndex == iDesIndex)
			{
				DrawMsgBoxEx(STRING_DISK_CLONE_SAMEDISK, IDOK, -1, TYPE_INFO);
				continue;
			}
			else if (g_disklist[iDesIndex].totalsector < g_disklist[iSourceIndex].totalsector)
			{
				DrawMsgBoxEx(STRING_DISK_CLONE_NOTENOUGHSPACE, IDOK, -1, TYPE_INFO);
				continue;
			}
			else if (IfExistBitlockerOnDisk(iSourceIndex))	//linw:源有BitLocker
			{
				DrawMsgBoxExWithQRCode(STRING_DISK_CLONE_SOUBITLOCK, IDOK, -1, TYPE_INFO, IMG_FILE_LEARN_BITLOCKER, 200);
				continue;
			}
			else if (IfExistBitlockerOnDisk(iDesIndex))	//linw:目标有BitLocker
			{
				DrawMsgBoxExWithQRCode(STRING_DISK_CLONE_DESBITLOCK, IDOK, -1, TYPE_INFO, IMG_FILE_LEARN_BITLOCKER, 200);
				continue;
			}
			else
			{
				if (!((g_disklist[iDesIndex].uiDevicePathProtocolType == 3) && (g_disklist[iDesIndex].uiDevicePathProtocolSubType == 5)))//linw:原机盘
				{
					if (DrawMsgBoxEx(STRING_DISK_CLONE_LOCALDISKTIP, IDOK, IDCANCEL, TYPE_ENQUIRE) == IDOK)
					{

					}
					else
					{
						continue;
					}
				}

				if (DrawMsgBoxEx(STRING_DISK_CLONE_LOCALDISKTIP2, IDOK, IDCANCEL, TYPE_ENQUIRE) == IDOK)
				{

				}
				else
				{
					continue;
				}
			}
			//MyLog(LOG_DEBUG, L"iSourceIndex:%d, iDesIndex:%d\n", iSourceIndex, iDesIndex);
			
			break;
		}
		else
		{
			break;
		}

		MyLog(LOG_DEBUG, L"SelectBackupPartFace ret %d", ret);
	} while (TRUE);

	return ret;
}