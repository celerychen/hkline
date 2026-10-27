
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_1406444e0(undefined8 *param_1)

{
  *param_1 = UCb::vftable;
  _DAT_140d1629c = (int)*(short *)(param_1 + 0xe2);
  FUN_140641d80();
  FUN_140642de0(param_1);
  _eh_vector_destructor_iterator_(param_1 + 0xac,0x1c,6,FUN_140641c10);
  _eh_vector_destructor_iterator_(param_1 + 0x97,0x1c,6,FUN_140641c10);
  FUN_140636000(param_1);
  return;
}

