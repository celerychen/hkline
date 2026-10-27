
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_14063d8f0(longlong param_1,undefined4 param_2,undefined4 param_3)

{
  undefined1 auStack_48 [32];
  undefined8 local_28;
  undefined4 local_20;
  undefined4 local_1c;
  ulonglong local_18;
  
  local_18 = DAT_140c095f0 ^ (ulonglong)auStack_48;
  if (*(longlong *)(param_1 + 0x88) != 0) {
    local_28 = 0;
    local_20 = param_2;
    local_1c = param_3;
    FUN_14063d470(*(longlong *)(param_1 + 0x88),&local_28);
  }
  return;
}

