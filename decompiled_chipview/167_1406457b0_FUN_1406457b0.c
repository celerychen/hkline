
/* WARNING: Removing unreachable block (ram,0x0001406457eb) */
/* WARNING: Removing unreachable block (ram,0x0001406457f0) */

void FUN_1406457b0(longlong *param_1,ulonglong param_2)

{
  longlong lVar1;
  code *pcVar2;
  ulonglong uVar3;
  ulonglong uVar4;
  undefined1 local_res8;
  
  lVar1 = *param_1;
  uVar4 = param_1[1] - lVar1 >> 3;
  if (param_2 < uVar4) {
    lVar1 = lVar1 + param_2 * 8;
    if (lVar1 != param_1[1]) {
      param_1[1] = lVar1;
      return;
    }
  }
  else if (uVar4 < param_2) {
    if (0x1fffffffffffffff - (param_2 - uVar4) < uVar4) {
      std::_Xlength_error("vector<T> too long");
      pcVar2 = (code *)swi(3);
      (*pcVar2)();
      return;
    }
    uVar4 = uVar4 + (param_2 - uVar4);
    uVar3 = param_1[2] - lVar1 >> 3;
    if (uVar3 < uVar4) {
      if (0x1fffffffffffffff - (uVar3 >> 1) < uVar3) {
        uVar3 = 0;
      }
      else {
        uVar3 = uVar3 + (uVar3 >> 1);
      }
      if (uVar3 < uVar4) {
        uVar3 = uVar4;
      }
      FUN_140645620(param_1,uVar3);
    }
    FUN_1406454b0(param_1[1],param_2 - (param_1[1] - *param_1 >> 3),0,param_1 + 3,0,local_res8);
    param_1[1] = param_1[1] + (param_2 - (param_1[1] - *param_1 >> 3)) * 8;
  }
  return;
}

