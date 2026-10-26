
/* public: struct tag_INDEXINFO * __ptr64 __cdecl CMainCalcInterface::GetIndexInfo(unsigned
   char,long) __ptr64 */

tag_INDEXINFO * __thiscall
CMainCalcInterface::GetIndexInfo(CMainCalcInterface *this,uchar param_1,long param_2)

{
                    /* 0xa3510  18  ?GetIndexInfo@CMainCalcInterface@@QEAAPEAUtag_INDEXINFO@@EJ@Z */
  if (((param_1 < 5) && (param_2 < (int)(&DAT_180434610)[param_1])) && (-1 < param_2)) {
    return (tag_INDEXINFO *)((longlong)param_2 * 0x13e0 + (&DAT_1804345e8)[param_1]);
  }
  return (tag_INDEXINFO *)0x0;
}

