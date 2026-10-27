
undefined8 FUN_140641150(longlong param_1)

{
  if (((*(int *)(param_1 + 0xa0) != 0) && (*(longlong *)(param_1 + 0x18) != 0)) &&
     (*(int *)(param_1 + 0xa4) == 0)) {
    (*DAT_141152be0)(*(undefined8 *)(*(longlong *)(param_1 + 0x18) + 0x40));
    return 1;
  }
  return 0;
}

