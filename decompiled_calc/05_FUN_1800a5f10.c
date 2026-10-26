
/* WARNING: Function: __chkstk replaced with injection: alloca_probe */
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

void FUN_1800a5f10(short *param_1)

{
  char cVar1;
  int iVar2;
  undefined1 *puVar3;
  undefined8 *puVar4;
  undefined8 *puVar5;
  ulonglong uVar6;
  char *pcVar7;
  undefined1 auStack_10d8 [32];
  undefined8 *local_10b8;
  undefined8 *local_10b0;
  undefined1 local_10a8 [4176];
  char local_58 [64];
  ulonglong local_18;
  undefined8 uStack_10;
  
  uStack_10 = 0x1800a5f20;
  local_18 = DAT_1803397c8 ^ (ulonglong)auStack_10d8;
  uVar6 = (longlong)*param_1 * 0x13e0 + (&DAT_1804345e8)[*(byte *)(param_1 + 1)];
  cVar1 = *(char *)((longlong)DAT_180339eb8[1] + 0x29);
  puVar4 = (undefined8 *)DAT_180339eb8[1];
  local_10b0 = DAT_180339eb8;
  while (puVar5 = puVar4, cVar1 == '\0') {
    if (uVar6 < (ulonglong)puVar5[3]) {
      puVar4 = (undefined8 *)puVar5[2];
      puVar5 = local_10b0;
    }
    else {
      puVar4 = (undefined8 *)*puVar5;
    }
    cVar1 = *(char *)((longlong)puVar4 + 0x29);
    local_10b0 = puVar5;
  }
  if ((local_10b0 == DAT_180339eb8) || ((ulonglong)local_10b0[3] < uVar6)) {
    local_10b8 = DAT_180339eb8;
    puVar3 = &stack0x00000018;
  }
  else {
    puVar3 = &stack0x00000020;
  }
  if (*(undefined8 **)(puVar3 + -0x10d0) != DAT_180339eb8) {
    iVar2 = *(int *)(*(undefined8 **)(puVar3 + -0x10d0) + 4);
    if (iVar2 < 1) {
      *(uint *)(param_1 + 0x9ee) = *(uint *)(param_1 + 0x9ee) & 0xfffffffb;
    }
    else if (*(longlong *)(param_1 + 0x9de) != 0) {
      if ((*(byte *)(param_1 + 0x9ee) & 4) != 0) {
        FUN_1800a1d30(param_1 + 0x9d4);
      }
      *(undefined1 *)((longlong)param_1 + 0x13bb) = 0;
      local_58[0] = '\0';
      local_58[1] = '\0';
      local_58[2] = '\0';
      local_58[3] = '\0';
      local_58[4] = '\0';
      local_58[5] = '\0';
      local_58[6] = '\0';
      local_58[7] = '\0';
      local_58[8] = '\0';
      local_58[9] = '\0';
      local_58[10] = '\0';
      local_58[0xb] = '\0';
      local_58[0xc] = '\0';
      local_58[0xd] = '\0';
      local_58[0xe] = '\0';
      local_58[0xf] = '\0';
      local_58[0x10] = '\0';
      local_58[0x11] = '\0';
      local_58[0x12] = '\0';
      local_58[0x13] = '\0';
      local_58[0x14] = '\0';
      local_58[0x15] = '\0';
      local_58[0x16] = '\0';
      local_58[0x17] = '\0';
      local_58[0x18] = '\0';
      local_58[0x19] = '\0';
      local_58[0x1a] = '\0';
      local_58[0x1b] = '\0';
      local_58[0x1c] = '\0';
      local_58[0x1d] = '\0';
      local_58[0x1e] = '\0';
      local_58[0x1f] = '\0';
      local_58[0x20] = '\0';
      local_58[0x21] = '\0';
      local_58[0x22] = '\0';
      local_58[0x23] = '\0';
      local_58[0x24] = '\0';
      local_58[0x25] = '\0';
      local_58[0x26] = '\0';
      local_58[0x27] = '\0';
      local_58[0x28] = '\0';
      local_58[0x29] = '\0';
      local_58[0x2a] = '\0';
      local_58[0x2b] = '\0';
      local_58[0x2c] = '\0';
      local_58[0x2d] = '\0';
      local_58[0x2e] = '\0';
      local_58[0x2f] = '\0';
      local_58[0x30] = '\0';
      local_58[0x31] = '\0';
      local_58[0x32] = '\0';
      local_58[0x33] = '\0';
      local_58[0x34] = '\0';
      local_58[0x35] = '\0';
      local_58[0x36] = '\0';
      local_58[0x37] = '\0';
      local_58[0x38] = '\0';
      local_58[0x39] = '\0';
      local_58[0x3a] = '\0';
      local_58[0x3b] = '\0';
      local_58[0x3c] = '\0';
      local_58[0x3d] = '\0';
      local_58[0x3e] = '\0';
      local_58[0x3f] = 0;
      sprintf(local_58,"iwld%s");
      uVar6 = 0xffffffffffffffff;
      pcVar7 = local_58;
      do {
        if (uVar6 == 0) break;
        uVar6 = uVar6 - 1;
        cVar1 = *pcVar7;
        pcVar7 = pcVar7 + 1;
      } while (cVar1 != '\0');
      FUN_180052de0(local_10a8,local_58,~uVar6 - 1);
      iVar2 = iVar2 + -1;
      FUN_180052d00(local_10a8,*(undefined8 *)(param_1 + 0x9de),
                    (iVar2 >> 0x1f & 7U) + iVar2 & 0xfffffff8);
      FUN_1800a1d50(param_1 + 0x9d4);
    }
  }
  return;
}

