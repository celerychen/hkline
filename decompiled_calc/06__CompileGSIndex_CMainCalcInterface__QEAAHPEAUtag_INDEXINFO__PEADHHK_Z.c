
/* public: int __cdecl CMainCalcInterface::CompileGSIndex(struct tag_INDEXINFO * __ptr64,char *
   __ptr64,int,int,unsigned long) __ptr64 */

int __thiscall
CMainCalcInterface::CompileGSIndex
          (CMainCalcInterface *this,tag_INDEXINFO *param_1,char *param_2,int param_3,int param_4,
          ulong param_5)

{
  char cVar1;
  uint uVar2;
  int iVar3;
  longlong lVar4;
  char *pcVar5;
  undefined2 local_res10 [4];
  undefined2 local_28 [8];
  
                    /* 0xa6c20  12
                       ?CompileGSIndex@CMainCalcInterface@@QEAAHPEAUtag_INDEXINFO@@PEADHHK@Z */
  if (param_1 == (tag_INDEXINFO *)0x0) {
    return 0;
  }
  if (param_5 == 1) {
    if ((((param_2 != (char *)0x0) && (0 < param_3)) &&
        (uVar2 = *(uint *)(param_1 + 0x13dc), (uVar2 & 2) != 0)) &&
       (((uVar2 & 4) != 0 && ((uVar2 >> 10 & 1) == 0)))) {
      FUN_1800a5d20();
      lVar4 = -1;
      pcVar5 = *(char **)(param_1 + 0x13bc);
      do {
        if (lVar4 == 0) break;
        lVar4 = lVar4 + -1;
        cVar1 = *pcVar5;
        pcVar5 = pcVar5 + 1;
      } while (cVar1 != '\0');
      iVar3 = ~(uint)lVar4 - 1;
      if (param_3 < iVar3) {
        iVar3 = param_3;
      }
      strncpy(param_2,*(char **)(param_1 + 0x13bc),(longlong)iVar3);
      FUN_1800a5f10(param_1);
      return 1;
    }
  }
  else {
    if (*(longlong *)(param_1 + 0x13cc) == 0) {
      EnterCriticalSection((LPCRITICAL_SECTION)&DAT_180435b30);
      iVar3 = FUN_18009e090(&DAT_180435d90,param_1);
      if (((iVar3 == 0) && (param_2 != (char *)0x0)) && (0x3ff < param_3)) {
        local_28[0] = 0;
        local_res10[0] = 0;
        FUN_180067080(&DAT_180435d90,local_28,local_res10,param_2);
      }
      LeaveCriticalSection((LPCRITICAL_SECTION)&DAT_180435b30);
      if ((param_4 != 0) && (*(void **)(param_1 + 0x13cc) != (void *)0x0)) {
        operator_delete(*(void **)(param_1 + 0x13cc));
        *(undefined8 *)(param_1 + 0x13cc) = 0;
      }
      return iVar3;
    }
    if ((param_2 != (char *)0x0) && (1 < param_3)) {
      strncpy(param_2,"please delete lpszCompliedInfo",(longlong)(param_3 + -1));
    }
  }
  return 0;
}

