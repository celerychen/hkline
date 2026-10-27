
void FUN_14063d1e0(longlong param_1,
                  CStringT<char,class_StrTraitMFC_DLL<char,class_ATL::ChTraitsCRT<char>_>_> *param_2
                  )

{
  int iVar1;
  char *pcVar2;
  char *pcVar3;
  undefined8 uVar4;
  
  uVar4 = 0xfffffffffffffffe;
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::operator=
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)(param_1 + 0xa0),
             param_2);
  if ((*(longlong *)(param_1 + 0x18) != 0) && (DAT_140c47d48 != (code *)0x0)) {
    pcVar2 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                       ((CSimpleStringT<char,1> *)(param_1 + 0xa0));
    pcVar3 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                       ((CSimpleStringT<char,1> *)&DAT_1410f3e18);
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
              ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)param_2,
               "%scloud_cfg\\%s.cfg",pcVar3,pcVar2,uVar4);
    pcVar2 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                       ((CSimpleStringT<char,1> *)param_2);
    (*DAT_140c47d48)(*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x40),pcVar2,0);
  }
  if (((*(int *)(param_1 + 0x98) == 0) && (0 < DAT_140d13d0b)) && (DAT_140c47d40 != (code *)0x0)) {
    iVar1 = (*DAT_140c47d40)(*(undefined4 *)(param_1 + 0x7a),
                             *(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x40),0xb32,
                             *(undefined4 *)(param_1 + 0x5e));
    if (iVar1 != 0) {
      *(undefined4 *)(param_1 + 0x98) = 1;
      FUN_14063da20(*(undefined8 *)(param_1 + 0x18));
    }
  }
                    /* WARNING: Could not recover jumptable at 0x00014063d2d8. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)param_2);
  return;
}

