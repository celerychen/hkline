
void FUN_140641240(undefined8 *param_1)

{
  longlong *plVar1;
  
  *param_1 = UCalcJK::vftable;
  if ((*(int *)(param_1 + 0x14) != 0) && (param_1[3] != 0)) {
    if (*(int *)((longlong)param_1 + 0xa4) == 0) {
      (*DAT_141152be0)(*(undefined8 *)(param_1[3] + 0x40),2,0,0,0xfffffffffffffffe);
    }
    else {
      FUN_140641000(param_1,1);
    }
  }
  if ((longlong *)param_1[3] != (longlong *)0x0) {
    (**(code **)(*(longlong *)param_1[3] + 0xd0))();
    plVar1 = (longlong *)param_1[3];
    if (plVar1 != (longlong *)0x0) {
      (**(code **)(*plVar1 + 8))(plVar1,1);
    }
    param_1[3] = 0;
  }
                    /* WARNING: Could not recover jumptable at 0x0001406412d5. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)(param_1 + 4));
  return;
}

