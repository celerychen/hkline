
void FUN_140641ac0(longlong param_1)

{
  if (*(int *)(param_1 + 0xe0) != 0) {
    FUN_1406412e0(*(undefined8 *)(param_1 + 0xd8));
    InvalidateRect(*(HWND *)(param_1 + 0x40),(RECT *)0x0,1);
  }
  return;
}

