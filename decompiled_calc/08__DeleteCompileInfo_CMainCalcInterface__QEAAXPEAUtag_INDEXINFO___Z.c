
/* public: void __cdecl CMainCalcInterface::DeleteCompileInfo(struct tag_INDEXINFO * __ptr64)
   __ptr64 */

void __thiscall
CMainCalcInterface::DeleteCompileInfo(CMainCalcInterface *this,tag_INDEXINFO *param_1)

{
                    /* 0xa34d0  14
                       ?DeleteCompileInfo@CMainCalcInterface@@QEAAXPEAUtag_INDEXINFO@@@Z */
  if ((param_1 != (tag_INDEXINFO *)0x0) && (*(void **)(param_1 + 0x13cc) != (void *)0x0)) {
    operator_delete(*(void **)(param_1 + 0x13cc));
    *(undefined8 *)(param_1 + 0x13cc) = 0;
  }
  return;
}

