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

#include "faceFunc.h"
#include "okr.h"

int CheckSystemPartition()
{
	int iRet = 0;

	int result = ProbeSystemPartition();
	//if (result == FALSE)
	if (result == 0)
	{
		////关闭提示框
		ShowWaitMsgOnce();
		DrawMsgBoxEx(STRING_HINTNOSYSPART, IDOK, IDCANCEL, TYPE_INFO);
		return -1;
	}
	else if (result == -1)
	{
		////关闭提示框
		ShowWaitMsgOnce();
		DrawMsgBoxEx(STRING_FIND_SYS_ERROR, IDOK, IDCANCEL, TYPE_INFO);
		return -1;
	}
	else if (result == -2)
	{
		////关闭提示框
		if (g_data.bIsAutoFunc)
		{
			//DrawMsgBoxTwoLine(STRING_BITLOCKER_NO_SYSTEM, STRING_CLOSE_BITLOCKER, IDB_AUTO_REBOOT, -1, TYPE_INFO);
			DrawMsgBoxEx(STRING_BITLOCKER_NO_SYSTEM, IDB_AUTO_REBOOT, -1, TYPE_INFO);
		}
		else
		{
			ShowWaitMsgOnce();
			DrawMsgBoxTwoLine(STRING_BITLOCKER_NO_SYSTEM, STRING_CLOSE_BITLOCKER, IDOK, -1, TYPE_INFO);
		}
		//DrawMsgBoxEx(STRING_BITLOCKER_NO_SYSTEM, IDOK, -1, TYPE_INFO);
		return -1;
	}
	else if (result == -3)
	{
		////关闭提示框
		ShowWaitMsgOnce();
		DrawMsgBoxEx(STRING_MULTI_OS, IDOK, -1, TYPE_INFO);
		return -1;
	}

	return iRet;
}

int IsHasLabelTextData(int iPartitionIndex)
{
	int bHasLabelTextData = 0;

	if (g_Partitions[iPartitionIndex].Label != NULL && g_Partitions[iPartitionIndex].Label[0] != 0)
	{
		StringInfo stStringInfo;
		DWORD dwCharLen = 0;
		stStringInfo.enumFontType = FZLTHJW;
		stStringInfo.iFontSize = CalcFontSize(FONT_LIST_ITEM_TEXT_SIZE);

		for (int iFlag = 0; iFlag < StrLen(g_Partitions[iPartitionIndex].Label); iFlag++)
		{
			dwCharLen = GetCharWidth(g_Partitions[iPartitionIndex].Label[iFlag], &stStringInfo);
			//MyLog(LOG_DEBUG, L"Label len %d par %d pos %d char: %c\n", dwCharLen, iPartitionIndex, iFlag, g_Partitions[iPartitionIndex].Label[iFlag]);
			if (dwCharLen == 0)
			{
				break;
			}
		}

		if (0 != dwCharLen)
		{
			bHasLabelTextData = 1;
		}
	}

	return bHasLabelTextData;
}
