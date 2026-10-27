
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_14063d5e0(void)

{
  undefined8 uVar1;
  undefined1 auStack_78 [32];
  undefined2 local_58 [4];
  undefined1 local_50;
  undefined8 local_4f;
  undefined8 local_47;
  undefined8 local_3f;
  undefined8 local_37;
  undefined8 local_2f;
  undefined8 local_27;
  undefined2 local_1f;
  ulonglong local_18;
  
  local_18 = DAT_140c095f0 ^ (ulonglong)auStack_78;
  if ((DAT_140c47d60 != (code *)0x0) && (DAT_141005018 != 0)) {
    local_50 = 0;
    local_58[0] = 0xffff;
    local_4f = 0;
    local_47 = 0;
    local_3f = 0;
    local_37 = 0;
    local_2f = 0;
    local_27 = 0;
    local_1f = 0;
    (*DAT_140c47d60)(local_58,&local_50,0x32);
    uVar1 = FUN_14002caa0(DAT_141005018,&local_50,local_58[0],1);
    return uVar1;
  }
  return 0xffffffff;
}

