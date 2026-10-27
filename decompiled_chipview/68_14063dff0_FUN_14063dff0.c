
void FUN_14063dff0(longlong param_1,undefined8 param_2)

{
  undefined2 uVar1;
  int iVar2;
  int iVar3;
  int iVar4;
  undefined4 uVar5;
  longlong lVar6;
  longlong lVar7;
  undefined4 uVar8;
  char cVar9;
  int iVar10;
  int local_28;
  int iStack_24;
  int iStack_20;
  int iStack_1c;
  
  iVar3 = *(int *)(param_1 + 0x50);
  iStack_24 = *(undefined4 *)(param_1 + 0x54);
  iVar4 = *(int *)(param_1 + 0x58);
  uVar5 = *(undefined4 *)(param_1 + 0x5c);
  if (iVar4 - iVar3 < 0x15f) {
    if ((0x122 < iVar4 - iVar3) || (uVar8 = 0x10, DAT_1410058e4 != 0)) {
      uVar8 = 0x12;
    }
  }
  else {
    uVar8 = 0x16;
  }
  *(undefined4 *)(param_1 + 0x294) = uVar8;
  cVar9 = '\0';
  if (*(int *)(param_1 + 0x29c) != 0) {
    cVar9 = (*(int *)(param_1 + 0x2a0) != 0) + '\x01';
  }
  iVar10 = *(int *)(param_1 + 0x2a8);
  local_28 = iVar3;
  iStack_20 = iVar4;
  if (((iVar10 == 0) && (DAT_140d1ca59 != '\0')) &&
     ((iVar2 = *(int *)(param_1 + 0x2c), iVar2 == 0 || (DAT_140d1739c == '\x02')))) {
    if ((DAT_140d1739c != '\x01') && (*(int *)(param_1 + 0x2a4) < 1)) {
      if (DAT_140d1739c == '\0') {
        iVar10 = *(int *)(param_1 + 0x5c) * 2;
        iStack_1c = iVar10 / 3 + (iVar10 >> 0x1f) +
                    (int)(((longlong)iVar10 / 3 + ((longlong)iVar10 >> 0x3f) & 0xffffffffU) >> 0x1f)
        ;
        FUN_1401bc700(1,0,iVar2,0,*(undefined4 *)(param_1 + 0x2ac),*(undefined8 *)(param_1 + 0x2b8),
                      0,param_2,&local_28,param_1 + 0x264,param_1 + 0x274,param_1 + 0x26c,
                      param_1 + 0x270,param_1 + 0x268,uVar8,cVar9,0);
        iStack_1c = *(int *)(param_1 + 0x5c);
        iVar10 = (iStack_1c * 2) / 3;
        local_28 = iVar3;
        iStack_24 = iVar10;
        iStack_20 = iVar4;
        FUN_1401bc700(0,0,*(undefined4 *)(param_1 + 0x2c),1,*(undefined4 *)(param_1 + 0x2b0),
                      *(undefined8 *)(param_1 + 0x2c0),*(undefined4 *)(param_1 + 0x2a8),param_2,
                      &local_28,param_1 + 0x278,param_1 + 0x288,param_1 + 0x280,param_1 + 0x284,
                      param_1 + 0x27c,*(undefined4 *)(param_1 + 0x294),cVar9,
                      0 < *(int *)(param_1 + 0x2a4));
        *(int *)(param_1 + 0x290) = iVar10;
      }
      else if (DAT_140d1739c == '\x02') {
        iStack_1c = *(undefined4 *)(param_1 + 0x5c);
        iStack_24 = 0x15;
        FUN_1401bc700(1,0,iVar2,1,*(undefined4 *)(param_1 + 0x2b0),*(undefined8 *)(param_1 + 0x2c0),
                      0,param_2,&local_28,param_1 + 0x278,param_1 + 0x288,param_1 + 0x280,
                      param_1 + 0x284,param_1 + 0x27c,uVar8,cVar9,0);
        *(undefined4 *)(param_1 + 0x290) = 0x15;
      }
      goto LAB_14063e3fc;
    }
    iVar3 = *(int *)(param_1 + 0x2a4);
    iVar10 = 0;
  }
  else {
    iVar3 = *(int *)(param_1 + 0x2a4);
    iVar2 = *(int *)(param_1 + 0x2c);
  }
  iStack_1c = uVar5;
  FUN_1401bc700(1,0,iVar2,0,*(undefined4 *)(param_1 + 0x2ac),*(undefined8 *)(param_1 + 0x2b8),iVar10
                ,param_2,&local_28,param_1 + 0x264,param_1 + 0x274,param_1 + 0x26c,param_1 + 0x270,
                param_1 + 0x268,uVar8,cVar9,0 < iVar3);
  *(undefined4 *)(param_1 + 0x290) = uVar5;
LAB_14063e3fc:
  iVar3 = *(int *)(param_1 + 0x264);
  if ((iVar3 < 0) || (*(int *)(param_1 + 0x2ac) <= iVar3)) {
    iVar3 = *(int *)(param_1 + 0x278);
    if (iVar3 < 0) {
      return;
    }
    if (*(int *)(param_1 + 0x2b0) <= iVar3) {
      return;
    }
    lVar6 = *(longlong *)(param_1 + 0x2c0);
  }
  else {
    lVar6 = *(longlong *)(param_1 + 0x2b8);
  }
  lVar7 = (longlong)iVar3 * 0x34;
  *(undefined1 *)(param_1 + 0x25f) = *(undefined1 *)(lVar7 + 4 + lVar6);
  *(undefined8 *)(param_1 + 0x248) = *(undefined8 *)(lVar7 + 6 + lVar6);
  *(undefined8 *)(param_1 + 0x250) = *(undefined8 *)(lVar7 + 0xe + lVar6);
  *(undefined4 *)(param_1 + 600) = *(undefined4 *)(lVar7 + 0x16 + lVar6);
  uVar1 = *(undefined2 *)(lVar7 + 0x1a + lVar6);
  *(undefined1 *)(param_1 + 0x25e) = 0;
  *(undefined2 *)(param_1 + 0x25c) = uVar1;
  return;
}

