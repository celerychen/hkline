
/* public: char * __ptr64 __cdecl CMainCalcInterface::GetIndexCode(unsigned char,long) __ptr64 */

char * __thiscall
CMainCalcInterface::GetIndexCode(CMainCalcInterface *this,uchar param_1,long param_2)

{
  int iVar1;
  longlong lVar2;
  
                    /* 0xa3670  16  ?GetIndexCode@CMainCalcInterface@@QEAAPEADEJ@Z */
  iVar1 = 0;
  if (0 < (int)(&DAT_180434610)[param_1]) {
    lVar2 = 0;
    do {
      if (*(short *)(lVar2 + (&DAT_1804345e8)[param_1]) == param_2) {
        return (char *)((longlong)iVar1 * 0x13e0 + 3 + (&DAT_1804345e8)[param_1]);
      }
      iVar1 = iVar1 + 1;
      lVar2 = lVar2 + 0x13e0;
    } while (iVar1 < (int)(&DAT_180434610)[param_1]);
  }
  return (char *)0x0;
}

