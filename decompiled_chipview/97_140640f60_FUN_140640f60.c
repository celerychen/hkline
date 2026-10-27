
undefined8 * FUN_140640f60(undefined8 *param_1,void *param_2,undefined8 param_3)

{
  *param_1 = UCalcJK::vftable;
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)(param_1 + 4));
  param_1[2] = param_3;
  param_1[3] = 0;
  ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::operator=
            ((CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> *)(param_1 + 4),"");
  memcpy(param_1 + 5,param_2,0x70);
  *(undefined4 *)(param_1 + 1) = 0;
  param_1[0x14] = 0;
  return param_1;
}

