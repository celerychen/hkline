
void FUN_14063d470(longlong param_1,int *param_2)

{
  CWnd *this;
  
  this = *(CWnd **)(param_1 + 0x18);
  if ((this != (CWnd *)0x0) && (*(longlong *)(this + 0x40) != 0)) {
    CWnd::MoveWindow(this,*param_2,param_2[1],param_2[2] - *param_2,param_2[3] - param_2[1],0);
  }
  return;
}

