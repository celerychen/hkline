
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */
/* public: void __cdecl CMainCalcInterface::SetSysLimited(int,int,long,long,char * __ptr64,char *
   __ptr64) __ptr64 */

void __thiscall
CMainCalcInterface::SetSysLimited
          (CMainCalcInterface *this,int param_1,int param_2,long param_3,long param_4,char *param_5,
          char *param_6)

{
  char *pcVar1;
  
                    /* 0xa33b0  33  ?SetSysLimited@CMainCalcInterface@@QEAAXHHJJPEAD0@Z */
  DAT_180339e64 = param_1;
  DAT_180339e68 = param_2;
  DAT_180339e6c = param_3;
  if (param_5 == (char *)0x0) {
    DAT_180339e78 = DAT_180125700;
    _DAT_180339e70 = DAT_1801256f8;
  }
  else {
    strncpy(&DAT_180339e70,param_5,0x1e);
    DAT_180339e8e = 0;
    pcVar1 = strstr(&DAT_180339e70,&DAT_1801256e8);
    if (pcVar1 != (char *)0x0) {
      DAT_180339948 = 1;
    }
  }
  if (param_6 == (char *)0x0) {
    _DAT_180339e90 = DAT_1801256f8;
    DAT_180339e98 = DAT_180125700;
  }
  else {
    strncpy(&DAT_180339e90,param_6,0x1e);
    DAT_180339eae = 0;
  }
  DAT_180435c20 = param_4;
  if (param_4 != 0) {
    DAT_180435c10 = 1;
  }
  return;
}

