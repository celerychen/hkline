
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* private: int __cdecl CMainCalcInterface::CloseAll(void) __ptr64 */

int __thiscall CMainCalcInterface::CloseAll(CMainCalcInterface *this)

{
  int *piVar1;
  int iVar2;
  undefined1 auStack_138 [32];
  char local_118 [256];
  ulonglong local_18;
  
                    /* 0xa6b00  11  ?CloseAll@CMainCalcInterface@@AEAAHXZ */
  local_18 = DAT_1803397c8 ^ (ulonglong)auStack_138;
  if (*(int *)(this + 8) != 0) {
    iVar2 = 0;
    piVar1 = &DAT_180434610;
    do {
      if (*piVar1 < 0) break;
      piVar1 = piVar1 + 1;
      iVar2 = iVar2 + 1;
    } while ((longlong)piVar1 < 0x180434624);
    if (4 < iVar2) {
      FUN_1800a56a0();
      sprintf(local_118,"%sPriGS.dat");
      iVar2 = FUN_1800a6100(local_118,2);
      if (iVar2 != 1) {
        if (iVar2 == 0) {
          FUN_180079400(0,&DAT_180125ad0,0x30);
        }
        return 0;
      }
      sprintf(local_118,"%sPriCS.dat");
      FUN_1800a4d00(local_118);
      return 1;
    }
    FUN_180079400(0,&DAT_180125b60,0x30);
  }
  return 0;
}

