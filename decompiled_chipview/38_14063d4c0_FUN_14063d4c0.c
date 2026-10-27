
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_14063d4c0(longlong param_1,CDC *param_2)

{
  undefined8 uVar1;
  undefined1 auStack_88 [32];
  undefined4 local_68;
  undefined4 local_60;
  undefined *local_58;
  LONG local_48;
  LONG LStack_44;
  LONG LStack_40;
  LONG LStack_3c;
  undefined1 local_38 [16];
  tagRECT local_28;
  ulonglong local_18;
  
  local_18 = DAT_140c095f0 ^ (ulonglong)auStack_88;
  if ((*(int *)(param_1 + 0x98) == 0) && (*(longlong *)(param_1 + 0x18) != 0)) {
    local_28.left = 0;
    local_28.top = 0;
    local_28.right = 0;
    local_28.bottom = 0;
    GetClientRect(*(HWND *)(*(longlong *)(param_1 + 0x18) + 0x40),&local_28);
    CDC::FillSolidRect(param_2,&local_28,DAT_140dad270);
    uVar1 = FUN_140333ca0(&DAT_1410f4580,param_2,0xc);
    local_48 = local_28.left;
    LStack_44 = local_28.top;
    LStack_40 = local_28.right;
    LStack_3c = local_28.bottom;
    if (DAT_140c69e18 == 0) {
      local_58 = &DAT_140a550e8;
    }
    else {
      local_58 = &DAT_140a550c8;
    }
    local_60 = 0x25;
    local_68 = DAT_140dad294;
    FUN_1403380e0(&DAT_1410f4580,local_38,param_2,&local_48);
    FUN_140333ce0(&DAT_1410f4580,param_2,uVar1);
  }
  return 1;
}

