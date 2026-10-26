
/* public: struct tagIndexDateInfo * __ptr64 __cdecl CMainCalcInterface::GetIndexDateInfo(unsigned
   char,char * __ptr64) __ptr64 */

tagIndexDateInfo * __thiscall
CMainCalcInterface::GetIndexDateInfo(CMainCalcInterface *this,uchar param_1,char *param_2)

{
  longlong *plVar1;
  tagIndexDateInfo *ptVar2;
  undefined *puVar3;
  undefined8 in_R9;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_res20 [8];
  undefined8 uVar4;
  undefined1 local_10 [8];
  
                    /* 0xa6da0  17
                       ?GetIndexDateInfo@CMainCalcInterface@@QEAAPEAUtagIndexDateInfo@@EPEAD@Z */
  uVar4 = 0xfffffffffffffffe;
  if (param_2 == (char *)0x0) {
    FUN_18007b670();
    ptVar2 = (tagIndexDateInfo *)0x0;
  }
  else {
    ptVar2 = (tagIndexDateInfo *)0x0;
    if (param_1 == '\0') {
      puVar3 = &DAT_1804037a8;
    }
    else if (param_1 == '\x01') {
      puVar3 = &DAT_1804037c8;
    }
    else if (param_1 == '\x02') {
      puVar3 = &DAT_1804037e8;
    }
    else {
      if (param_1 != '\x03') {
        return (tagIndexDateInfo *)0x0;
      }
      puVar3 = &DAT_180403808;
    }
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_res20,param_2);
    plVar1 = (longlong *)FUN_180060f00(puVar3,local_10,local_res20,in_R9,uVar4);
    if (*plVar1 != *(longlong *)(puVar3 + 8)) {
      ptVar2 = (tagIndexDateInfo *)(*plVar1 + 0x20);
    }
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_res20);
  }
  return ptVar2;
}

