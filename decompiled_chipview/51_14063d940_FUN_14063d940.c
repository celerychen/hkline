
CWnd * FUN_14063d940(CWnd *param_1,undefined8 param_2)

{
  CWnd::CWnd(param_1);
  *(undefined8 *)(param_1 + 0xd8) = param_2;
  *(undefined8 *)(param_1 + 0xe0) = 0;
  *(undefined ***)param_1 = CUBigDataCtrlWnd::vftable;
  return param_1;
}

