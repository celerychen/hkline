
ulonglong FUN_14063d9e0(CWnd *param_1)

{
  ulonglong uVar1;
  
  uVar1 = CWnd::Default(param_1);
  if ((int)uVar1 == -1) {
    return uVar1 & 0xffffffff;
  }
  FUN_14063d170(*(undefined8 *)(param_1 + 0xd8));
  *(undefined4 *)(param_1 + 0xe0) = 1;
  return 0;
}

