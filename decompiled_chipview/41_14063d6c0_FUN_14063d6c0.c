
undefined8 *
FUN_14063d6c0(undefined8 *param_1,undefined8 param_2,undefined8 param_3,undefined8 param_4)

{
  void *pvVar1;
  undefined8 uVar2;
  
  FUN_14063bcc0(param_1,param_2,&DAT_140a94146,param_4,0xfffffffffffffffe);
  *param_1 = UBigDataCtrl::vftable;
  pvVar1 = operator_new(0xa8);
  uVar2 = 0;
  if (pvVar1 != (void *)0x0) {
    uVar2 = FUN_14063d060(pvVar1,param_2,param_1);
  }
  param_1[0x11] = uVar2;
  return param_1;
}

