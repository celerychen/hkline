
void FUN_14063dbc0(undefined8 *param_1)

{
  *param_1 = UBigVol::vftable;
  if ((void *)param_1[0x57] != (void *)0x0) {
    operator_delete((void *)param_1[0x57]);
    param_1[0x57] = 0;
  }
  if ((void *)param_1[0x58] != (void *)0x0) {
    operator_delete((void *)param_1[0x58]);
    param_1[0x58] = 0;
  }
  DAT_140d1bee1 = *(undefined4 *)(param_1 + 0x55);
  DAT_1412deed8 = *(undefined4 *)(param_1 + 0x54);
  if (*(int *)(param_1 + 0x53) != 0) {
    *(undefined4 *)(param_1 + 0x53) = 0;
    DAT_1410052f8 = DAT_1410052f8 + -1;
  }
  FUN_140636000(param_1);
  return;
}

