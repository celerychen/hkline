
/* public: long __cdecl CMainCalcInterface::GetTreeInfo(void * __ptr64,int,int) __ptr64 */

long __thiscall
CMainCalcInterface::GetTreeInfo(CMainCalcInterface *this,void *param_1,int param_2,int param_3)

{
  char cVar1;
  longlong lVar2;
  int iVar3;
  char *pcVar4;
  longlong lVar5;
  longlong lVar6;
  longlong *plVar7;
  longlong lVar8;
  
                    /* 0xa4630  22  ?GetTreeInfo@CMainCalcInterface@@QEAAJPEAXHH@Z */
  if (param_2 == 0) {
    plVar7 = &DAT_180587f88;
  }
  else if (param_2 == 1) {
    plVar7 = &DAT_180587fa8;
  }
  else {
    if (param_2 != 4) {
      return -1;
    }
    plVar7 = &DAT_180588008;
  }
  iVar3 = (int)((plVar7[1] - *plVar7) / 0x2c);
  if (param_1 != (void *)0x0) {
    if ((param_2 == 4) && (-1 < param_3)) {
      if (DAT_1801433f8 < param_3) {
        return -1;
      }
      pcVar4 = &DAT_1801441ab + (longlong)param_3 * 0x57;
      do {
        cVar1 = *pcVar4;
        pcVar4 = pcVar4 + 1;
        pcVar4[(longlong)param_1 + (-1 - (longlong)(&DAT_1801441ab + (longlong)param_3 * 0x57))] =
             cVar1;
      } while (cVar1 != '\0');
      *(undefined2 *)param_1 = 0x20;
      lVar8 = DAT_180144317;
      if (DAT_180144317 != 0) {
        lVar5 = -1;
        do {
          pcVar4 = param_1;
          if (lVar5 == 0) break;
          lVar5 = lVar5 + -1;
          pcVar4 = (char *)((longlong)param_1 + 1);
          cVar1 = *(char *)param_1;
          param_1 = pcVar4;
        } while (cVar1 != '\0');
        lVar5 = 0;
        do {
          cVar1 = *(char *)(lVar8 + lVar5);
          pcVar4[lVar5 + -1] = cVar1;
          lVar5 = lVar5 + 1;
        } while (cVar1 != '\0');
      }
      return DAT_1801442fd;
    }
    lVar8 = (longlong)iVar3;
    if (0 < iVar3) {
      lVar5 = 0;
      do {
        lVar2 = *plVar7;
        lVar6 = lVar5 + 0x2c;
        lVar8 = lVar8 + -1;
        *(undefined8 *)(lVar5 + (longlong)param_1) = *(undefined8 *)(lVar2 + -0x2c + lVar6);
        *(undefined8 *)(lVar5 + 8 + (longlong)param_1) = *(undefined8 *)(lVar2 + -0x24 + lVar6);
        *(undefined8 *)(lVar5 + 0x10 + (longlong)param_1) = *(undefined8 *)(lVar2 + -0x1c + lVar6);
        *(undefined8 *)(lVar5 + 0x18 + (longlong)param_1) = *(undefined8 *)(lVar2 + -0x14 + lVar6);
        *(undefined8 *)(lVar5 + 0x20 + (longlong)param_1) = *(undefined8 *)(lVar2 + -0xc + lVar6);
        *(undefined4 *)(lVar5 + 0x28 + (longlong)param_1) = *(undefined4 *)(lVar2 + -4 + lVar6);
        lVar5 = lVar6;
      } while (lVar8 != 0);
    }
  }
  return iVar3;
}

