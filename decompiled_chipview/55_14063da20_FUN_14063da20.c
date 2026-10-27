
void FUN_14063da20(longlong param_1)

{
  if (*(int *)(param_1 + 0xe0) != 0) {
    FUN_14063d180(*(undefined8 *)(param_1 + 0xd8));
    InvalidateRect(*(HWND *)(param_1 + 0x40),(RECT *)0x0,1);
  }
  return;
}

