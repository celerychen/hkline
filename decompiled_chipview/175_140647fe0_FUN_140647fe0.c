
undefined8 * FUN_140647fe0(undefined8 *param_1)

{
  FUN_140636180();
  *param_1 = UCdp::vftable;
  param_1[0x77] = 0;
  param_1[0x78] = 0;
  FUN_1403aa6f0(param_1 + 0x7c);
  *(undefined4 *)(param_1 + 0x49) = 1;
  *(undefined8 *)((longlong)param_1 + 0x374) = 0;
  memset((void *)((longlong)param_1 + 0x24c),0,0x9a);
  memset((void *)((longlong)param_1 + 0x2e6),0,0x8c);
  param_1[0x76] = 0;
  param_1[0x75] = 0;
  param_1[0x74] = 0;
  param_1[0x73] = 0;
  param_1[0x72] = 0;
  param_1[0x71] = 0;
  param_1[0x70] = 0;
  param_1[0x7a] = 0;
  param_1[0x79] = 0;
  SetRectEmpty((LPRECT)(param_1 + 0x77));
  FUN_1403ab110(param_1 + 0x7c,param_1[3],1);
  param_1[0x7b] = 1;
  return param_1;
}

