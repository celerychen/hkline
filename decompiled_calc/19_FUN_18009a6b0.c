
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */

undefined8 FUN_18009a6b0(longlong param_1,short param_2,char *param_3,short param_4)

{
  char cVar1;
  int iVar2;
  undefined8 uVar3;
  longlong lVar4;
  short sVar5;
  longlong lVar6;
  short sVar7;
  byte bVar8;
  char *pcVar9;
  longlong lVar10;
  bool bVar11;
  undefined1 auStack_d8 [32];
  char local_b8 [112];
  ulonglong local_48;
  
  local_48 = DAT_1803397c8 ^ (ulonglong)auStack_d8;
  lVar10 = (longlong)param_2 * 0x20;
  sVar7 = *(short *)(lVar10 + 0x10 + param_1);
  if (sVar7 == 6) {
    iVar2 = 0;
    sVar7 = 1;
  }
  else if (sVar7 == 7) {
    iVar2 = 1;
    sVar7 = 10;
  }
  else {
    if (sVar7 != 8) {
      *(undefined4 *)(param_1 + 8) = 1;
      return 0;
    }
    iVar2 = 2;
    sVar7 = 8;
  }
  bVar8 = 0;
  lVar6 = (longlong)(*(int *)(lVar10 + 0x13 + param_1) + -30000) * 0x13e0 + (&DAT_1804345e8)[iVar2];
  bVar11 = *(char *)(lVar6 + 0x889) == '\0';
  if (*(char *)(lVar6 + 0x889) != '\0') {
    do {
      iVar2 = _stricmp(param_3,(char *)((ulonglong)bVar8 * 0x1c + 0x88a + lVar6));
      if (iVar2 == 0) {
        *(byte *)(lVar10 + 0x18 + param_1) = bVar8;
        break;
      }
      bVar8 = bVar8 + 1;
    } while (bVar8 < *(byte *)(lVar6 + 0x889));
    bVar11 = bVar8 == *(byte *)(lVar6 + 0x889);
  }
  if (bVar11) {
    sprintf(local_b8,"%s");
    sprintf((char *)(param_1 + 0x151df0),&DAT_180124848);
    *(undefined4 *)(param_1 + 8) = 1;
    uVar3 = 0;
  }
  else {
    lVar4 = -1;
    pcVar9 = (char *)(lVar6 + 3);
    do {
      if (lVar4 == 0) break;
      lVar4 = lVar4 + -1;
      cVar1 = *pcVar9;
      pcVar9 = pcVar9 + 1;
    } while (cVar1 != '\0');
    lVar6 = -1;
    do {
      if (lVar6 == 0) break;
      lVar6 = lVar6 + -1;
      cVar1 = *param_3;
      param_3 = param_3 + 1;
    } while (cVar1 != '\0');
    uVar3 = 1;
    sVar5 = sVar7 + ~(ushort)lVar4 + (~(ushort)lVar6 - 2);
    sVar7 = *(short *)(*(longlong *)(param_1 + 0x14a796) + 0x13bc);
    *(short *)(lVar10 + 0x1e + param_1) = sVar5;
    *(short *)(lVar10 + 0x1c + param_1) = (param_4 - sVar7) - sVar5;
  }
  return uVar3;
}

