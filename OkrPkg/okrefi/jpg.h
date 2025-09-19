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

#define M_SOF0  0xc0
#define M_DHT   0xc4
#define M_EOI   0xd9
#define M_SOS   0xda
#define M_DQT   0xdb
#define M_DRI   0xdd
#define M_APP0  0xe0


#define W1 2841 /* 2048*sqrt(2)*cos(1*pi/16) */
#define W2 2676 /* 2048*sqrt(2)*cos(2*pi/16) */
#define W3 2408 /* 2048*sqrt(2)*cos(3*pi/16) */
#define W5 1609 /* 2048*sqrt(2)*cos(5*pi/16) */
#define W6 1108 /* 2048*sqrt(2)*cos(6*pi/16) */
#define W7 565  /* 2048*sqrt(2)*cos(7*pi/16) */


typedef struct {
	WORD  X;                //4 资源放置的左上角X坐标
	WORD  Y;                //6 资源放置的左上角Y坐标
	WORD  Width;            //4 宽度
	WORD  Height;           //6 高度
}JPGHEAD, *PJPGHEAD;

//ExtractJpegData将jpg文件数据解压成bitmap格式的图形，由于bitmap仅仅是像素点信息，需要一个描述符，所以需要提供一个
//JpgHeader来保存图像宽度、高度等信息
BOOL ExtractJpegData(PBYTE JpgData, JPGHEAD *JpgHeader, PBYTE *ppBitmap);

//DrawBitmapData是在指定位置上以Bitmap格式的图形数据进行绘画
BOOL DrawBitmapData(int x, int y, int width, int height, int srcwidth, int srcheight, PBYTE pBitmap, int bAlpha);

////只显示某种颜色(白色)，其余不显示，实现图片的透明度。
BOOL DrawBitmapDataFilterColor(int x, int y, int width, int height, int srcwidth, int srcheight, PBYTE pBitmap,int bAlpha);

//DrawJpegData是在指定位置上以jpeg格式的图形数据进行绘画，等于先解压jpeg数据，然后调用DrawBitmapData
BOOL DrawJpegData(int x, int y, int width, int height, PBYTE JpegData, int bAlpha);
