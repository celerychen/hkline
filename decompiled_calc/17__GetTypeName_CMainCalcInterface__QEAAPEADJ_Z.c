
/* public: char * __ptr64 __cdecl CMainCalcInterface::GetTypeName(long) __ptr64 */

char * __thiscall CMainCalcInterface::GetTypeName(CMainCalcInterface *this,long param_1)

{
                    /* 0xa47b0  23  ?GetTypeName@CMainCalcInterface@@QEAAPEADJ@Z */
  if (-1 < param_1) {
    if ((ulonglong)(longlong)param_1 < (ulonglong)((DAT_180587f90 - DAT_180587f88) / 0x2c)) {
      return (char *)((longlong)param_1 * 0x2c + 8 + DAT_180587f88);
    }
  }
  return "None";
}

