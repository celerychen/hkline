
undefined8 * FUN_14063daa0(undefined8 *param_1)

{
  undefined4 uVar1;
  undefined8 uVar2;
  
  uVar2 = 0xfffffffffffffffe;
  FUN_140636180();
  *param_1 = UBigVol::vftable;
  *(undefined1 *)((longlong)param_1 + 0x25f) = 0xff;
  *(undefined1 *)(param_1 + 0x49) = 0;
  param_1[0x4c] = 0xffffffffffffffff;
  *(undefined8 *)((longlong)param_1 + 0x26c) = 0;
  *(undefined4 *)(param_1 + 0x4d) = 0;
  *(undefined8 *)((longlong)param_1 + 0x274) = 0xffffffffffffffff;
  *(undefined4 *)(param_1 + 0x51) = 0xffffffff;
  param_1[0x50] = 0;
  *(undefined4 *)((longlong)param_1 + 0x27c) = 0;
  *(undefined8 *)((longlong)param_1 + 0x28c) = 0;
  uVar1 = 0x10;
  if (DAT_1410058e4 != 0) {
    uVar1 = 0x12;
  }
  *(undefined4 *)((longlong)param_1 + 0x294) = uVar1;
  *(undefined4 *)((longlong)param_1 + 0x29c) = 0;
  *(undefined4 *)(param_1 + 0x54) = DAT_1412deed8;
  *(undefined4 *)((longlong)param_1 + 0x2a4) = 0;
  uVar1 = DAT_140d1bee1;
  *(undefined4 *)(param_1 + 0x55) = DAT_140d1bee1;
  *(undefined4 *)(param_1 + 0xc) = 0xffffffff;
  param_1[0x57] = 0;
  uVar1 = FUN_1401bb7c0(param_1 + 0x57,uVar1,param_1 + 0xc,0,uVar2);
  *(undefined4 *)((longlong)param_1 + 0x2ac) = uVar1;
  param_1[0x58] = 0;
  uVar1 = FUN_1401bb7c0(param_1 + 0x58,4,param_1 + 0xc,0);
  *(undefined4 *)(param_1 + 0x56) = uVar1;
  *(undefined4 *)(param_1 + 0x53) = 0;
  return param_1;
}

