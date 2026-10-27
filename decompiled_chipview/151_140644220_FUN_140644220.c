
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

undefined8 * FUN_140644220(undefined8 *param_1)

{
  void *pvVar1;
  longlong lVar2;
  undefined8 *puVar3;
  undefined2 *_Dst;
  
  FUN_140636180();
  *param_1 = UCb::vftable;
  *(undefined8 *)((longlong)param_1 + 0x24c) = 0;
  *(undefined8 *)((longlong)param_1 + 0x254) = 0;
  *(undefined8 *)((longlong)param_1 + 0x25c) = 0;
  *(undefined8 *)((longlong)param_1 + 0x264) = 0;
  *(undefined8 *)((longlong)param_1 + 0x26c) = 0;
  *(undefined8 *)((longlong)param_1 + 0x274) = 0;
  *(undefined8 *)((longlong)param_1 + 0x27c) = 0;
  *(undefined8 *)((longlong)param_1 + 0x284) = 0;
  _eh_vector_constructor_iterator_(param_1 + 0x97,0x1c,6,FUN_140641b40,FUN_140641c10);
  _eh_vector_constructor_iterator_(param_1 + 0xac,0x1c,6,FUN_140641b40,FUN_140641c10);
  *(undefined4 *)(param_1 + 0x49) = 100;
  *(undefined4 *)(param_1 + 0xe5) = 0;
  param_1[0xe4] = 0;
  param_1[0xdf] = 0;
  param_1[0x55] = 0;
  *(undefined4 *)(param_1 + 0x56) = 0;
  param_1[0xd5] = 0;
  param_1[0xd6] = 0;
  param_1[0xd7] = 0;
  *(undefined4 *)(param_1 + 0xd8) = 1;
  param_1[0x53] = 0;
  param_1[0x52] = 0;
  *(undefined4 *)((longlong)param_1 + 0x6c4) = 1;
  if ((_DAT_140d1629c < 0) || (2 < _DAT_140d1629c)) {
    _DAT_140d1629c = 1;
  }
  *(short *)(param_1 + 0xe2) = (short)_DAT_140d1629c;
  param_1[0xe3] = 0;
  param_1[0xe0] = 0;
  _Dst = (undefined2 *)((longlong)param_1 + 0x2b4);
  memset(_Dst,0,100);
  param_1[0xcd] = 0;
  param_1[0xce] = 0;
  param_1[0xcf] = 0;
  param_1[0xd0] = 0;
  param_1[0xd1] = 0;
  param_1[0xd2] = 0;
  param_1[0xd3] = 0;
  *(undefined4 *)(param_1 + 0xd4) = 0;
  *(undefined2 *)((longlong)param_1 + 0x6a4) = 0;
  param_1[0xd9] = 0;
  param_1[0xda] = 0;
  param_1[0xdb] = 0;
  param_1[0xdc] = 0;
  param_1[0xdd] = 0;
  param_1[0xde] = 0;
  param_1[199] = 0;
  param_1[0xc1] = 0;
  puVar3 = param_1 + 99;
  lVar2 = 0x32;
  do {
    *_Dst = 0;
    pvVar1 = operator_new__(8000);
    *puVar3 = pvVar1;
    memset(pvVar1,0,8000);
    _Dst = _Dst + 1;
    puVar3 = puVar3 + 1;
    lVar2 = lVar2 + -1;
  } while (lVar2 != 0);
  pvVar1 = operator_new__(8000);
  param_1[0x95] = pvVar1;
  pvVar1 = operator_new__(8000);
  param_1[0x96] = pvVar1;
  memset((void *)param_1[0x95],0,8000);
  memset((void *)param_1[0x96],0,8000);
  pvVar1 = operator_new__(12000);
  param_1[0x54] = pvVar1;
  memset(pvVar1,0,12000);
  *(undefined4 *)(param_1 + 0xcd) = 0x3f800000;
  FUN_140642bf0(param_1);
  return param_1;
}

