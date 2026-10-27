
LRESULT FUN_14063c030(longlong param_1,uint param_2,undefined8 param_3,undefined8 param_4)

{
  LRESULT LVar1;
  undefined8 local_38;
  ulonglong local_30;
  undefined8 local_28;
  undefined8 local_20;
  undefined8 local_18;
  undefined8 local_10;
  
  if (*(longlong *)(param_1 + 8) == 0) {
    return 0;
  }
  local_18 = 0;
  local_10 = 0;
  local_38 = *(undefined8 *)(*(longlong *)(param_1 + 8) + 0x40);
  local_30 = (ulonglong)param_2;
  local_28 = param_3;
  local_20 = param_4;
  LVar1 = SendMessageA(*(HWND *)(*(longlong *)(param_1 + 8) + 0x40),0x1530,(WPARAM)&local_38,
                       (longlong)*(int *)(param_1 + 0x46));
  return LVar1;
}

