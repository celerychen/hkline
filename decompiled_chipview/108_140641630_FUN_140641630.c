
undefined8
FUN_140641630(longlong param_1,char param_2,undefined4 param_3,undefined4 param_4,undefined8 param_5
             )

{
  longlong lVar1;
  undefined8 uVar2;
  
  if (*(int *)(param_1 + 0xa0) == 0) {
    FUN_1406412e0();
  }
  if ((((*(int *)(param_1 + 0xa0) == 0) || (*(longlong *)(param_1 + 0x18) == 0)) ||
      (lVar1 = *(longlong *)(*(longlong *)(param_1 + 0x18) + 0x40), lVar1 == 0)) ||
     (*(int *)(param_1 + 0xa4) != 0)) {
    uVar2 = 0;
  }
  else {
    if (param_2 == '\0') {
      if (DAT_141152be8 != (code *)0x0) {
        (*DAT_141152be8)(lVar1,param_5,param_3);
        return 1;
      }
    }
    else if ((param_2 == '\x01') && (DAT_141152bf0 != (code *)0x0)) {
      (*DAT_141152bf0)(lVar1,param_5,param_4,param_3);
    }
    uVar2 = 1;
  }
  return uVar2;
}

