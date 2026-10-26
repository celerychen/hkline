
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* private: int __cdecl CMainCalcInterface::LoadIndex(void) __ptr64 */

int __thiscall CMainCalcInterface::LoadIndex(CMainCalcInterface *this)

{
  uint uVar1;
  undefined8 *puVar2;
  longlong lVar3;
  
                    /* 0xa32c0  26  ?LoadIndex@CMainCalcInterface@@AEAAHXZ */
  _DAT_180434610 = 0;
  _DAT_180434618 = 0;
  DAT_180434620 = 0;
  memset(DAT_1804345e8,0,0x1842f00);
  memset(DAT_1804345f0,0,0x9b4600);
  puVar2 = &DAT_1804345f8;
  lVar3 = 3;
  do {
    memset((void *)*puVar2,0,0x26d180);
    puVar2 = puVar2 + 1;
    lVar3 = lVar3 + -1;
  } while (lVar3 != 0);
  uVar1 = 0;
  do {
    FUN_1800a1d80(uVar1 & 0xff);
    uVar1 = uVar1 + 1;
  } while ((int)uVar1 < 5);
  return 1;
}

