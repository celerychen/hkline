
void FUN_140641c10(longlong param_1)

{
  if (*(void **)(param_1 + 4) != (void *)0x0) {
    operator_delete(*(void **)(param_1 + 4));
    *(undefined8 *)(param_1 + 4) = 0;
  }
  if (*(void **)(param_1 + 0xc) != (void *)0x0) {
    operator_delete(*(void **)(param_1 + 0xc));
    *(undefined8 *)(param_1 + 0xc) = 0;
  }
  return;
}

