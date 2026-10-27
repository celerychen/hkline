
/* WARNING: Removing unreachable block (ram,0x00014063fce5) */
/* WARNING: Removing unreachable block (ram,0x00014063fcea) */
/* WARNING: Removing unreachable block (ram,0x00014063fcf0) */
/* WARNING: Removing unreachable block (ram,0x00014063fcf9) */
/* WARNING: Removing unreachable block (ram,0x00014063fd1e) */
/* WARNING: Removing unreachable block (ram,0x00014063fd28) */
/* WARNING: Removing unreachable block (ram,0x00014063fd2e) */
/* WARNING: Removing unreachable block (ram,0x00014063fd3b) */
/* WARNING: Removing unreachable block (ram,0x00014063fd03) */
/* WARNING: Removing unreachable block (ram,0x00014063fd10) */
/* WARNING: Removing unreachable block (ram,0x00014063fd1c) */
/* WARNING: Removing unreachable block (ram,0x00014063fd3e) */

int FUN_14063f930(longlong param_1,uint *param_2,int param_3)

{
  char cVar1;
  longlong *plVar2;
  longlong *plVar3;
  uint uVar4;
  undefined8 uVar5;
  undefined8 **ppuVar6;
  undefined8 *puVar7;
  undefined8 *puVar8;
  uint *puVar9;
  undefined8 *puVar10;
  int iVar11;
  longlong lVar12;
  longlong lVar13;
  int iVar14;
  int local_res20;
  undefined1 local_c8 [8];
  undefined8 *local_c0;
  undefined8 local_b8;
  uint *local_a8;
  uint *local_a0;
  int local_98;
  undefined8 *local_90;
  undefined8 *local_88;
  undefined8 *local_80;
  char *local_78;
  undefined8 local_70;
  undefined **local_68 [5];
  
  local_70 = 0xfffffffffffffffe;
  local_res20 = 0;
  local_b8 = 0;
  local_c0 = operator_new(0x28);
  if (local_c0 == (undefined8 *)0x0) {
    local_78 = (char *)0x0;
    std::exception::exception((exception *)local_68,&local_78);
    local_68[0] = std::bad_alloc::vftable;
                    /* WARNING: Subroutine does not return */
    _CxxThrowException(local_68,(ThrowInfo *)&DAT_140bc5930);
  }
  *local_c0 = local_c0;
  local_c0[1] = local_c0;
  local_c0[2] = local_c0;
  *(undefined1 *)(local_c0 + 4) = 1;
  *(undefined1 *)((longlong)local_c0 + 0x21) = 1;
  local_98 = 0;
  if ((((*(int *)(param_1 + 0x2a8) == 0) && (DAT_140d1ca59 != '\0')) &&
      ((*(int *)(param_1 + 0x2c) == 0 || (DAT_140d1739c == '\x02')))) &&
     ((DAT_140d1739c != '\x01' && (*(int *)(param_1 + 0x2a4) < 1)))) {
    if (DAT_140d1739c == '\0') {
      local_98 = 1;
      goto LAB_14063f9f6;
    }
    if (DAT_140d1739c != '\x02') goto LAB_14063fc8e;
  }
  else {
LAB_14063f9f6:
    iVar11 = *(int *)(param_1 + 0x2ac) + -1;
    if (-1 < iVar11) {
      iVar14 = 1;
      lVar13 = (longlong)iVar11 * 0x34;
      lVar12 = (longlong)iVar11 * 0x34;
      puVar9 = param_2;
      local_a0 = param_2;
      do {
        uVar4 = FUN_14002caa0(DAT_141005018,*(longlong *)(param_1 + 0x2b8) + 6 + lVar12,
                              *(undefined2 *)(*(longlong *)(param_1 + 0x2b8) + 4 + lVar13),1);
        if (-1 < (int)uVar4) {
          cVar1 = *(char *)((longlong)local_c0[1] + 0x21);
          puVar7 = (undefined8 *)local_c0[1];
          local_80 = local_c0;
          while (puVar8 = puVar7, cVar1 == '\0') {
            if (*(int *)(puVar8 + 3) < (int)uVar4) {
              puVar7 = (undefined8 *)puVar8[2];
              puVar8 = local_80;
            }
            else {
              puVar7 = (undefined8 *)*puVar8;
            }
            cVar1 = *(char *)((longlong)puVar7 + 0x21);
            local_80 = puVar8;
          }
          if ((local_80 == local_c0) || ((int)uVar4 < *(int *)(local_80 + 3))) {
            local_90 = local_c0;
            ppuVar6 = &local_90;
          }
          else {
            ppuVar6 = &local_80;
          }
          if ((*ppuVar6 == local_c0) && (iVar14 < param_3)) {
            *puVar9 = uVar4;
            cVar1 = *(char *)((longlong)local_c0[1] + 0x21);
            puVar7 = (undefined8 *)local_c0[1];
            puVar8 = local_c0;
            while (puVar10 = puVar7, cVar1 == '\0') {
              if (*(int *)(puVar10 + 3) < (int)uVar4) {
                puVar7 = (undefined8 *)puVar10[2];
                puVar10 = puVar8;
              }
              else {
                puVar7 = (undefined8 *)*puVar10;
              }
              cVar1 = *(char *)((longlong)puVar7 + 0x21);
              puVar8 = puVar10;
            }
            if ((puVar8 == local_c0) || ((int)uVar4 < *(int *)(puVar8 + 3))) {
              local_a8 = (uint *)(ulonglong)uVar4;
              uVar5 = FUN_14063f6d0(local_c8,&local_a8);
              FUN_14063f4b0(local_c8,&local_88,puVar8,uVar5);
              puVar8 = local_88;
            }
            *(uint *)((longlong)puVar8 + 0x1c) = uVar4;
            local_res20 = local_res20 + 1;
            iVar14 = iVar14 + 1;
            puVar9 = local_a0 + 1;
            local_a0 = puVar9;
          }
        }
        lVar12 = lVar12 + -0x34;
        lVar13 = lVar13 + -0x34;
        iVar11 = iVar11 + -1;
      } while (-1 < iVar11);
    }
    if (local_98 == 0) goto LAB_14063fc8e;
  }
  iVar11 = *(int *)(param_1 + 0x2b0) + -1;
  if (-1 < iVar11) {
    iVar14 = local_res20 + 1;
    lVar13 = (longlong)iVar11 * 0x34;
    param_2 = param_2 + local_res20;
    lVar12 = (longlong)iVar11 * 0x34;
    local_a8 = param_2;
    do {
      uVar4 = FUN_14002caa0(DAT_141005018,*(longlong *)(param_1 + 0x2c0) + 6 + lVar12,
                            *(undefined2 *)(*(longlong *)(param_1 + 0x2c0) + 4 + lVar13),1);
      if (-1 < (int)uVar4) {
        cVar1 = *(char *)((longlong)local_c0[1] + 0x21);
        puVar7 = (undefined8 *)local_c0[1];
        local_88 = local_c0;
        while (puVar8 = puVar7, cVar1 == '\0') {
          if (*(int *)(puVar8 + 3) < (int)uVar4) {
            puVar7 = (undefined8 *)puVar8[2];
            puVar8 = local_88;
          }
          else {
            puVar7 = (undefined8 *)*puVar8;
          }
          cVar1 = *(char *)((longlong)puVar7 + 0x21);
          local_88 = puVar8;
        }
        if ((local_88 == local_c0) || ((int)uVar4 < *(int *)(local_88 + 3))) {
          local_90 = local_c0;
          ppuVar6 = &local_90;
        }
        else {
          ppuVar6 = &local_88;
        }
        if ((*ppuVar6 == local_c0) && (iVar14 < param_3)) {
          *param_2 = uVar4;
          cVar1 = *(char *)((longlong)local_c0[1] + 0x21);
          puVar7 = (undefined8 *)local_c0[1];
          puVar8 = local_c0;
          while (puVar10 = puVar7, cVar1 == '\0') {
            if (*(int *)(puVar10 + 3) < (int)uVar4) {
              puVar7 = (undefined8 *)puVar10[2];
              puVar10 = puVar8;
            }
            else {
              puVar7 = (undefined8 *)*puVar10;
            }
            cVar1 = *(char *)((longlong)puVar7 + 0x21);
            puVar8 = puVar10;
          }
          if ((puVar8 == local_c0) || ((int)uVar4 < *(int *)(puVar8 + 3))) {
            local_a0 = (uint *)(ulonglong)uVar4;
            uVar5 = FUN_14063f6d0(local_c8,&local_a0);
            FUN_14063f4b0(local_c8,&local_80,puVar8,uVar5);
            puVar8 = local_80;
          }
          *(uint *)((longlong)puVar8 + 0x1c) = uVar4;
          local_res20 = local_res20 + 1;
          iVar14 = iVar14 + 1;
          param_2 = local_a8 + 1;
          local_a8 = param_2;
        }
      }
      lVar12 = lVar12 + -0x34;
      lVar13 = lVar13 + -0x34;
      iVar11 = iVar11 + -1;
    } while (-1 < iVar11);
  }
LAB_14063fc8e:
  cVar1 = *(char *)((longlong)local_c0[1] + 0x21);
  plVar3 = (longlong *)local_c0[1];
  while (cVar1 == '\0') {
    FUN_14063eda0(local_c8,plVar3[2]);
    plVar2 = (longlong *)*plVar3;
    operator_delete(plVar3);
    plVar3 = plVar2;
    cVar1 = *(char *)((longlong)plVar2 + 0x21);
  }
  local_c0[1] = local_c0;
  *local_c0 = local_c0;
  local_c0[2] = local_c0;
  local_b8 = 0;
  operator_delete(local_c0);
  return local_res20;
}

