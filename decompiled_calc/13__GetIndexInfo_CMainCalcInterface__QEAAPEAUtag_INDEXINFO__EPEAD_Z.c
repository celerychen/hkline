
/* public: struct tag_INDEXINFO * __ptr64 __cdecl CMainCalcInterface::GetIndexInfo(unsigned
   char,char * __ptr64) __ptr64 */

tag_INDEXINFO * __thiscall
CMainCalcInterface::GetIndexInfo(CMainCalcInterface *this,uchar param_1,char *param_2)

{
  char cVar1;
  char cVar2;
  char *pcVar3;
  longlong lVar4;
  int iVar5;
  
  iVar5 = 0;
                    /* 0xa3550  19  ?GetIndexInfo@CMainCalcInterface@@QEAAPEAUtag_INDEXINFO@@EPEAD@Z
                        */
  if (0 < (int)(&DAT_180434610)[param_1]) {
    do {
      pcVar3 = (char *)((longlong)iVar5 * 0x13e0 + 3 + (&DAT_1804345e8)[param_1]);
      lVar4 = (longlong)param_2 - (longlong)pcVar3;
      do {
        cVar1 = *pcVar3;
        cVar2 = pcVar3[lVar4];
        if (cVar1 != cVar2) break;
        pcVar3 = pcVar3 + 1;
      } while (cVar2 != '\0');
      if (cVar1 == cVar2) {
        return (tag_INDEXINFO *)((longlong)iVar5 * 0x13e0 + (&DAT_1804345e8)[param_1]);
      }
      iVar5 = iVar5 + 1;
    } while (iVar5 < (int)(&DAT_180434610)[param_1]);
  }
  return (tag_INDEXINFO *)0x0;
}

