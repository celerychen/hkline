
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_140337700(undefined8 param_1,longlong param_2,LONG param_3,LONG param_4,undefined4 param_5,
                  undefined4 param_6)

{
  undefined1 auStack_58 [32];
  POINT local_38;
  undefined4 local_30;
  LONG local_2c;
  undefined4 local_28;
  undefined4 local_24;
  LONG local_20;
  undefined4 local_1c;
  LONG local_18;
  LONG local_14;
  ulonglong local_10;
  
  local_10 = DAT_140c095f0 ^ (ulonglong)auStack_58;
  local_30 = param_5;
  local_28 = param_5;
  local_24 = param_6;
  local_1c = param_6;
  local_38.x = param_3;
  local_38.y = param_4;
  local_2c = param_4;
  local_20 = param_3;
  local_18 = param_3;
  local_14 = param_4;
  Polyline(*(HDC *)(param_2 + 8),&local_38,5);
  return;
}

