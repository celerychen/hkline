
/* private: void __cdecl CMainCalcInterface::ResetSystem(unsigned char) __ptr64 */

void __thiscall CMainCalcInterface::ResetSystem(CMainCalcInterface *this,uchar param_1)

{
                    /* 0xa41c0  31  ?ResetSystem@CMainCalcInterface@@AEAAXE@Z */
  if (param_1 == 0xff) {
    LoadIndex(this);
    return;
  }
  FUN_1800a1d80(param_1);
  return;
}

