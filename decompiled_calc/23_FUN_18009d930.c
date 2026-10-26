
void FUN_18009d930(longlong *param_1,longlong param_2)

{
  code *pcVar1;
  ulonglong uVar2;
  ulonglong uVar3;
  
  uVar3 = (param_1[1] - *param_1) / 3;
  if (0x5555555555555555U - param_2 < uVar3) {
    std::_Xlength_error("vector<T> too long");
    pcVar1 = (code *)swi(3);
    (*pcVar1)();
    return;
  }
  uVar3 = uVar3 + param_2;
  uVar2 = (param_1[2] - *param_1) / 3;
  if (uVar2 < uVar3) {
    if (0x5555555555555555 - (uVar2 >> 1) < uVar2) {
      uVar2 = 0;
    }
    else {
      uVar2 = uVar2 + (uVar2 >> 1);
    }
    if (uVar2 < uVar3) {
      uVar2 = uVar3;
    }
    FUN_18009d830(param_1,uVar2);
  }
  return;
}

