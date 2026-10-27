
ulonglong FUN_140641a80(CWnd *param_1)

{
  ulonglong uVar1;
  
  uVar1 = CWnd::Default(param_1);
  if ((int)uVar1 == -1) {
    return uVar1 & 0xffffffff;
  }
  FUN_140640ff0(*(undefined8 *)(param_1 + 0xd8));
  *(undefined4 *)(param_1 + 0xe0) = 1;
  return 0;
}

