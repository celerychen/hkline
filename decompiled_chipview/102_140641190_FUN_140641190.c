
void FUN_140641190(longlong param_1,
                  CStringT<char,class_StrTraitMFC_DLL<char,class_ATL::ChTraitsCRT<char>_>_> *param_2
                  )

{
  char *pcVar1;
  longlong lVar2;
  char *pcVar3;
  byte bVar4;
  
  bVar4 = (CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)(param_1 + 0x20) ==
          (CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)0x0;
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::operator=
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)(param_1 + 0x20),
             param_2);
  pcVar1 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                     ((CSimpleStringT<char,1> *)(param_1 + 0x20));
  lVar2 = 5;
  pcVar3 = "gtjy";
  do {
    if (lVar2 == 0) break;
    lVar2 = lVar2 + -1;
    bVar4 = *pcVar1 == *pcVar3;
    pcVar1 = pcVar1 + 1;
    pcVar3 = pcVar3 + 1;
  } while ((bool)bVar4);
  *(uint *)(param_1 + 0xa4) = (uint)bVar4;
                    /* WARNING: Could not recover jumptable at 0x000140641202. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)param_2);
  return;
}

