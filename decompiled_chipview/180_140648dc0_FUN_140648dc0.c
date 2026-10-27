
/* WARNING: Function: __security_check_cookie replaced with injection: security_check_cookie */
/* WARNING: Globals starting with '_' overlap smaller symbols at the same address */

void FUN_140648dc0(longlong param_1,undefined8 param_2)

{
  int iVar1;
  uint uVar2;
  float fVar3;
  float fVar4;
  ulonglong uVar5;
  ushort uVar6;
  int iVar7;
  CSimpleStringT<char,1> *pCVar8;
  char *pcVar9;
  char *pcVar10;
  longlong lVar11;
  undefined8 uVar12;
  undefined8 uVar13;
  int iVar14;
  int iVar15;
  undefined *puVar16;
  float fVar17;
  double dVar18;
  undefined1 auVar19 [16];
  undefined1 auVar20 [16];
  undefined1 auVar21 [16];
  undefined1 auVar22 [16];
  undefined1 auStackY_2c8 [32];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_268 [8];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_260 [8];
  int local_258;
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_250 [8];
  CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_> local_248 [8];
  undefined8 local_240;
  undefined8 local_238;
  undefined1 local_230;
  undefined8 local_22f;
  undefined4 local_227;
  undefined2 local_223;
  undefined4 local_221;
  undefined4 local_21d;
  undefined8 local_219;
  undefined1 local_211;
  undefined8 local_210;
  undefined8 local_208;
  undefined4 local_200;
  undefined2 local_1fc;
  undefined4 local_1fa;
  undefined4 local_1f6;
  char *local_1f2;
  undefined8 local_1ea;
  undefined1 local_1e2;
  undefined8 local_1e1;
  undefined4 local_1d9;
  undefined2 local_1d5;
  undefined4 local_1d3;
  undefined4 local_1cf;
  undefined8 local_1cb;
  undefined1 local_1c3;
  undefined8 local_1c2;
  undefined8 local_1ba;
  undefined4 local_1b2;
  undefined2 local_1ae;
  undefined4 local_1ac;
  undefined4 local_1a8;
  undefined8 local_1a4;
  char local_198;
  undefined1 local_197 [255];
  ulonglong local_98;
  undefined8 extraout_XMM0_Qb;
  undefined8 extraout_XMM0_Qb_00;
  
  local_240 = 0xfffffffffffffffe;
  local_98 = DAT_140c095f0 ^ (ulonglong)auStackY_2c8;
  *(undefined4 *)(param_1 + 0x378) = 0;
  if (*(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc) < 0x14) {
    return;
  }
  if (*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8) < 0xa0) {
    return;
  }
  if (*(longlong *)(param_1 + 0x68) == 0) {
    return;
  }
  SetRectEmpty((LPRECT)(param_1 + 0x3b8));
  fVar17 = DAT_14097e61c;
  *(uint *)(param_1 + 0x248) =
       (uint)(*(float *)(param_1 + 0x260) <= DAT_14097e61c &&
             DAT_14097e61c != *(float *)(param_1 + 0x260));
  fVar4 = DAT_140987428;
  dVar18 = DAT_140984ab0;
  iVar1 = *(int *)(param_1 + 0x58) / 2 + 3;
  iVar14 = 3;
  if ((*(int *)(param_1 + 0x200) != 0) && (uVar2 = *(uint *)(param_1 + 0x347), 0 < (int)uVar2)) {
    local_198 = '\0';
    memset(local_197,0,0xfe);
    sprintf(&local_198,"%d",(ulonglong)uVar2);
    local_238 = DAT_140a56748;
    local_230 = DAT_140a56750;
    local_22f = 0;
    local_227 = 0;
    local_223 = 0x2c;
    local_221 = 0;
    local_21d = 0;
    local_219 = 0;
    local_211 = 0;
    local_210 = 0;
    local_208 = 0;
    local_200 = 0;
    local_1fc = 0x114;
    local_1fa = 0;
    local_1f6 = 0;
    local_1f2 = &local_198;
    local_1ea = DAT_140a56738;
    local_1e2 = DAT_140a56740;
    local_1e1 = 0;
    local_1d9 = 0;
    local_1d5 = 0x2c;
    local_1d3 = 0;
    local_1cf = 0;
    local_1cb = 0;
    local_1c3 = 0;
    local_1c2 = 0;
    local_1ba = 0;
    local_1b2 = 0;
    local_1ae = 0x125;
    local_1ac = *(undefined4 *)(param_1 + 0x34b);
    local_1a8 = 0;
    local_1a4 = 0;
    FUN_1402288c0(param_2,*(int *)(param_1 + 0x10) - *(int *)(param_1 + 8),
                  (*(int *)(param_1 + 0x14) - *(int *)(param_1 + 0xc)) * 10,0);
    return;
  }
  if (*(int *)(param_1 + 0xf4) == 0) {
    FUN_140337960(&DAT_1410f4580,param_2,1,0);
    if ((*(int *)(param_1 + 0x158) == 0) && (*(int *)(param_1 + 0x15c) == 0)) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,3);
    }
    else {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    }
    FUN_140334390(&DAT_1410f4580,param_2,0,0x14);
    iVar14 = 0x18;
    if (fVar17 < *(float *)(param_1 + 0x250)) {
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_250);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_260);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_248);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                (local_250,"%%.%df",(ulonglong)*(uint *)(param_1 + 0xdc));
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      if (*(float *)(param_1 + 0x3c8) <= fVar4) {
        FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      else {
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                  (local_260,"%.1f",
                   ((double)(*(float *)(param_1 + 0x3c8) - *(float *)(param_1 + 0x250)) * dVar18) /
                   (double)*(float *)(param_1 + 0x250));
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::operator+=
                  (local_260,"%%");
        pCVar8 = (CSimpleStringT<char,1> *)FUN_14002f700(local_268,local_250," (%s)");
        pcVar9 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                           ((CSimpleStringT<char,1> *)local_260);
        fVar3 = *(float *)(param_1 + 0x3c8);
        pcVar10 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(pCVar8);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                  (local_248,pcVar10,(double)fVar3,pcVar9);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_268);
        ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                  ((CSimpleStringT<char,1> *)local_248);
        FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      if (fVar4 < *(float *)(param_1 + 0x3d0)) {
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                  (local_260,"%.1f",
                   ((double)(*(float *)(param_1 + 0x250) - *(float *)(param_1 + 0x3d0)) * dVar18) /
                   (double)*(float *)(param_1 + 0x250));
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::operator+=
                  (local_260,"%%");
        pCVar8 = (CSimpleStringT<char,1> *)FUN_14002f700(local_268,local_250," (%s)");
        pcVar9 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                           ((CSimpleStringT<char,1> *)local_260);
        fVar3 = *(float *)(param_1 + 0x3d0);
        pcVar10 = ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(pCVar8);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                  (local_248,pcVar10,(double)fVar3,pcVar9);
        ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
        ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_268);
        ATL::CSimpleStringT<char,1>::operator_char_const____ptr64
                  ((CSimpleStringT<char,1> *)local_248);
      }
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar14 = 0x3e;
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_248);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_260);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_250);
    }
    if (((DAT_1410e7fd7 == '\0') &&
        ((((*(int *)(param_1 + 0x1a4) != 0 || (*(int *)(param_1 + 0x1a8) != 0)) ||
          (*(int *)(param_1 + 0x1ac) != 0)) || (*(int *)(param_1 + 0x1b0) != 0)))) &&
       ((fVar17 < *(float *)(param_1 + 0x250) && (*(longlong *)(param_1 + 0x70) != 0)))) {
      FUN_140334390(&DAT_1410f4580,param_2,0,iVar14);
      if (((*(int *)(param_1 + 0x1ac) == 0) ||
          (fVar17 < *(float *)(param_1 + 0x3d0) || fVar17 == *(float *)(param_1 + 0x3d0))) ||
         (((uVar6 = *(ushort *)(param_1 + 0x2d8) >> 2 & 0xf, uVar6 != 2 && (uVar6 != 4)) &&
          (uVar6 != 8)))) {
        FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        uVar13 = 0;
        FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        uVar6 = *(ushort *)(param_1 + 0x2d8) >> 2 & 0xf;
        if (((uVar6 == 2) || (uVar6 == 4)) ||
           ((*(short *)(param_1 + 0xd8) == 2 && (iVar7 = FUN_14021e670(0), iVar7 != 0)))) {
          FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
        }
        else {
          if ((0 < *(int *)(param_1 + 0x19c)) ||
             ((uVar12 = uVar13, *(int *)(param_1 + 0x170) != 0 && (*(short *)(param_1 + 0xd8) == 1))
             )) {
            uVar12 = 1;
          }
          FUN_140648340(*(short *)(param_1 + 0xd8) == 2,uVar12,*(undefined4 *)(param_1 + 0x3c8),
                        param_1 + 0x24c);
          FUN_140338490(&DAT_1410f4580,local_268,param_2,iVar1);
        }
        FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        uVar6 = *(ushort *)(param_1 + 0x2d8) >> 2 & 0xf;
        if (((uVar6 != 2) && (uVar6 != 4)) &&
           ((*(short *)(param_1 + 0xd8) != 2 || (iVar7 = FUN_14021e670(0), iVar7 == 0)))) {
          if ((0 < *(int *)(param_1 + 0x19c)) ||
             ((*(int *)(param_1 + 0x170) != 0 && (*(short *)(param_1 + 0xd8) == 1)))) {
            uVar13 = 1;
          }
          FUN_1406487f0(*(short *)(param_1 + 0xd8) == 2,uVar13,*(undefined4 *)(param_1 + 0x3d0),
                        param_1 + 0x24c);
          goto LAB_140649794;
        }
        FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      else {
        FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        if ((*(byte *)(param_1 + 0x2d8) & 0x3c) == 8) {
          FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        }
        else {
          FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        }
        FUN_140338490(&DAT_1410f4580,local_268,param_2,iVar1);
        if ((*(byte *)(param_1 + 0x2d8) & 0x3c) == 8) {
          if (*(short *)(param_1 + 0xd8) == 1) {
            FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
          }
          else {
            FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
          }
        }
        else {
          FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        }
LAB_140649794:
        FUN_140338490(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      FUN_140334390(&DAT_1410f4580,param_2,0,iVar14 + 0x3b);
      iVar14 = iVar14 + 0x3d;
    }
    if (((*(longlong *)(param_1 + 0x70) != 0) &&
        (*(char *)(*(longlong *)(param_1 + 0x70) + 0x14) == '\0')) &&
       (fVar17 < *(float *)(param_1 + 0x250))) {
      FUN_140334390(&DAT_1410f4580,param_2,0,iVar14);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      iVar15 = iVar14 + 0x15;
      iVar7 = FUN_14021e600();
      if (((iVar7 != 0) && (fVar17 < *(float *)(param_1 + 0x3cc))) &&
         (fVar17 < *(float *)(param_1 + 0x3d4))) {
        FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        FUN_140338490(&DAT_1410f4580,local_268,param_2,iVar1);
        FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
        FUN_140338490(&DAT_1410f4580,local_268,param_2,iVar1);
        iVar15 = iVar14 + 0x3b;
      }
      FUN_140334390(&DAT_1410f4580,param_2,0,iVar15);
      iVar14 = iVar15 + 2;
    }
    if ((('\0' < DAT_140d14058) && (DAT_140d0c73a != 0)) && (*(int *)(param_1 + 0x19c) == 0)) {
      SetRect((LPRECT)(param_1 + 0x3b8),0,iVar14,*(int *)(param_1 + 0x58),iVar14 + 0x13);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_14033bd30(&DAT_1410f4580,param_2,*(int *)(param_1 + 0x58) + -0xf,iVar14);
      FUN_140334390(&DAT_1410f4580,param_2,0,iVar14 + 0x13);
      iVar14 = iVar14 + 0x15;
    }
    local_258 = 0;
    dVar18 = (double)FUN_1406cbe20(*(undefined8 *)(param_1 + 0x68),param_1 + 0x24c,1);
    if (0 < local_258) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)(float)dVar18);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar14 = iVar14 + 0x13;
    }
    dVar18 = (double)FUN_1406cbe20(*(undefined8 *)(param_1 + 0x68),param_1 + 0x24c,0,0);
    if (0 < local_258) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      pCVar8 = (CSimpleStringT<char,1> *)FUN_140210bf0(local_268,(double)(float)dVar18,2);
      ATL::CSimpleStringT<char,1>::operator_char_const____ptr64(pCVar8);
      FUN_140337f70(&DAT_1410f4580,local_250,param_2,iVar1);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
      ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_268);
      iVar14 = iVar14 + 0x13;
      FUN_140334390(&DAT_1410f4580,param_2,0,iVar14);
    }
    iVar14 = iVar14 + 2;
  }
  if (*(int *)(param_1 + 0xf4) != 0) {
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_260);
    fVar17 = DAT_140988cb4;
    dVar18 = DAT_1409873c0;
    if (((((*(int *)(param_1 + 0x104) != 0) || (*(char **)(param_1 + 0x68) == (char *)0x0)) ||
         (iVar7 = _stricmp(*(char **)(param_1 + 0x68),"999999"), iVar7 == 0)) ||
        ((iVar7 = _stricmp(*(char **)(param_1 + 0x68),"000001"), iVar7 == 0 ||
         (iVar7 = _stricmp(*(char **)(param_1 + 0x68),"399001"), iVar7 == 0)))) ||
       ((iVar7 = _stricmp(*(char **)(param_1 + 0x68),"899050"), iVar7 == 0 ||
        ((*(longlong *)(param_1 + 0x70) == 0 ||
         (*(float *)(*(longlong *)(param_1 + 0x70) + 0x15) <= fVar17)))))) {
      if (*(int *)(param_1 + 0x17c) == 0) {
        if (*(short *)(param_1 + 0xd8) == 0) {
          puVar16 = &DAT_1409b3994;
        }
        else {
          puVar16 = &DAT_1409b3984;
          if (*(short *)(param_1 + 0xd8) == 2) {
            puVar16 = &DAT_1409b398c;
          }
        }
      }
      else {
        puVar16 = &DAT_1409e7424;
      }
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                (local_260,&DAT_140a564d8,puVar16);
      ATL::CSimpleStringT<char,1>::operator_char_const____ptr64((CSimpleStringT<char,1> *)local_260)
      ;
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140334390(&DAT_1410f4580,param_2,0);
      auVar19._0_8_ = FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      auVar19._8_8_ = extraout_XMM0_Qb;
      auVar20._4_12_ = auVar19._4_12_;
      auVar20._0_4_ = (float)*(double *)(param_1 + 0x380);
      FUN_14021acb0(auVar20._0_8_);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      auVar21._0_8_ = FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      auVar21._8_8_ = extraout_XMM0_Qb_00;
      auVar22._4_12_ = auVar21._4_12_;
      auVar22._0_4_ = (float)*(double *)(param_1 + 0x388);
      FUN_14021acb0(auVar22._0_8_);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0(*(undefined8 *)(param_1 + 0x390));
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0(*(undefined8 *)(param_1 + 0x398));
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar14 = iVar14 + 0x8a;
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    }
    else {
      iVar7 = _stricmp(*(char **)(param_1 + 0x68),"399006");
      if (iVar7 == 0) {
        puVar16 = &DAT_1409dc9c0;
      }
      else {
        iVar7 = _stricmp(*(char **)(param_1 + 0x68),"000688");
        puVar16 = &DAT_1409e7444;
        if (iVar7 == 0) {
          puVar16 = &DAT_1409dca04;
        }
      }
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                (local_260,&DAT_140a56538,puVar16);
      ATL::CSimpleStringT<char,1>::operator_char_const____ptr64((CSimpleStringT<char,1> *)local_260)
      ;
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140334390(&DAT_1410f4580,param_2,0);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_14021acb0();
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_14021acb0();
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x70) + 0x15) * dVar18);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x70) + 0x19) * dVar18);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar14 = iVar14 + 0x75;
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    }
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar7 = iVar14 + 0x13;
    if ((((*(int *)(param_1 + 0x104) != 0) && (*(longlong *)(param_1 + 0x68) != 0)) &&
        (*(longlong *)(param_1 + 0x70) != 0)) &&
       (fVar17 < *(float *)(*(longlong *)(param_1 + 0x70) + 0x15))) {
      FUN_140334390(&DAT_1410f4580,param_2,0,iVar7);
      ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::Format
                (local_260,&DAT_140a56448,*(longlong *)(param_1 + 0x68) + 0x1f);
      ATL::CSimpleStringT<char,1>::operator_char_const____ptr64((CSimpleStringT<char,1> *)local_260)
      ;
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140334390(&DAT_1410f4580,param_2,0);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_14021acb0();
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_14021acb0();
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x70) + 0x15) * dVar18);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x70) + 0x19) * dVar18);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar7 = iVar14 + 0x9f;
    }
    *(int *)(param_1 + 0x378) = iVar7;
    ATL::CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>::
    ~CStringT<char,StrTraitMFC_DLL<char,ATL::ChTraitsCRT<char>_>_>(local_260);
    return;
  }
  FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
  FUN_1402722f0(1,*(undefined8 *)(param_1 + 0x68),0,0);
  FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
  iVar7 = iVar14 + 0x13;
  if ((*(int *)(param_1 + 0x188) != 0) || (*(int *)(param_1 + 0x18c) != 0)) {
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_14026a5d0(*(undefined8 *)(param_1 + 0x68));
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar7 = iVar14 + 0x26;
  }
  dVar18 = DAT_1409873c0;
  fVar3 = *(float *)(param_1 + 0x260);
  if (fVar3 < fVar17) {
    fVar3 = *(float *)(*(longlong *)(param_1 + 0x68) + 0x114);
  }
  if ((*(int *)(param_1 + 0x188) == 0) && (*(int *)(param_1 + 0x18c) == 0)) {
    iVar14 = *(int *)(param_1 + 0xfc);
    if ((((iVar14 == 0) || (iVar14 == 0xb)) || (iVar14 == 8)) ||
       (((iVar14 == 9 || (iVar14 == 0x13)) || (iVar14 == 0x15)))) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)(*(float *)(*(longlong *)(param_1 + 0x68) + 0x84) -
                            *(float *)(*(longlong *)(param_1 + 0x68) + 0x98)) * dVar18 *
                    (double)fVar3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    }
    else {
      if ((iVar14 != 7) && (iVar14 != 0x12)) goto LAB_14064b0f4;
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x68) + 0x84) * dVar18 *
                    (double)fVar3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    }
  }
  else {
    FUN_140334390(&DAT_1410f4580,param_2,0);
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_14021acb0();
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x68) + 0x84) * dVar18 * (double)fVar3)
    ;
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar7 = iVar7 + 0x28;
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_14021eef0(*(undefined8 *)(param_1 + 0x68),param_1 + 0x24c,1);
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
  }
  iVar7 = iVar7 + 0x13;
LAB_14064b0f4:
  iVar14 = *(int *)(param_1 + 0xfc);
  if ((((iVar14 == 0) || (iVar14 == 0xb)) || (iVar14 == 8)) ||
     (((iVar14 == 9 || (iVar14 == 0x13)) ||
      ((iVar14 == 0x15 || ((iVar14 == 7 || (iVar14 == 0x12)))))))) {
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x68) + 0x56) * dVar18 * (double)fVar3)
    ;
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar14 = iVar7 + 0x13;
    if ((*(longlong *)(param_1 + 0x70) != 0) &&
       (fVar4 < *(float *)(*(longlong *)(param_1 + 0x70) + 0x26c))) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)*(float *)(*(longlong *)(param_1 + 0x70) + 0x26c) * dVar18 *
                    (double)fVar3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar14 = iVar7 + 0x26;
    }
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_14021eef0(*(undefined8 *)(param_1 + 0x68),param_1 + 0x24c,1);
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar7 = iVar14 + 0x13;
  }
  iVar15 = iVar7 + 2;
  FUN_140334390(&DAT_1410f4580,param_2,0);
  iVar14 = *(int *)(param_1 + 0xfc);
  if (((((iVar14 == 0) || (iVar14 == 0xb)) || (iVar14 == 8)) || ((iVar14 == 9 || (iVar14 == 0x13))))
     || (iVar14 == 0x15)) {
    FUN_140191fb0(DAT_141005018,*(undefined8 *)(param_1 + 0x68),&local_238,0);
    fVar4 = DAT_1409ab100;
    if (((*(longlong *)(param_1 + 0x70) != 0) &&
        (DAT_140988cb4 < *(float *)(*(longlong *)(param_1 + 0x70) + 0x26c))) &&
       ((_DAT_140a5635c < *(float *)(*(longlong *)(param_1 + 0x68) + 0xb0) &&
        (DAT_140988cb4 < *(float *)(*(longlong *)(param_1 + 0x68) + 0x56))))) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      fVar3 = (float)CONCAT13((undefined1)local_221,CONCAT21(local_223,local_227._3_1_));
      if (fVar17 < fVar3) {
        local_238._4_4_ = fVar3;
      }
      FUN_1402077a0((double)(((*(float *)(*(longlong *)(param_1 + 0x68) + 0x94) +
                              *(float *)(*(longlong *)(param_1 + 0x70) + 0x26c)) * fVar4 *
                             local_238._4_4_) / *(float *)(*(longlong *)(param_1 + 0x68) + 0xb0)));
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar15 = iVar7 + 0x28;
    }
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_140207bb0((double)(*(float *)(*(longlong *)(param_1 + 0x68) + 0xa0) * fVar4),0);
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_140207bb0((double)(*(float *)(*(longlong *)(param_1 + 0x68) + 0xc0) * fVar4),0);
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_140207bb0((double)(*(float *)(*(longlong *)(param_1 + 0x68) + 0xbc) * fVar4),0);
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar14 = iVar15 + 0x39;
    lVar11 = FUN_140189d40(DAT_141005018,*(undefined2 *)(*(longlong *)(param_1 + 0x68) + 0x118),
                           *(undefined4 *)(*(longlong *)(param_1 + 0x68) + 0x1b));
    uVar5 = DAT_140a95f50;
    if (lVar11 != 0) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      if ((float)(double)((ulonglong)(double)*(float *)(lVar11 + 0x79) & uVar5) <= fVar17) {
        FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      else {
        FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      if ((float)(double)((ulonglong)(double)*(float *)(lVar11 + 0x7d) & uVar5) <= fVar17) {
        FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      else {
        FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      }
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140207bb0((double)(*(float *)(lVar11 + 0x274) * fVar4),0);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar14 = iVar15 + 0x72;
    }
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_140207bb0((double)(*(float *)(*(longlong *)(param_1 + 0x68) + 0xd4) * fVar4),0);
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar7 = iVar14 + 0x13;
    if (lVar11 != 0) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_1402077a0((double)*(float *)(lVar11 + 0x278) * dVar18);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar7 = iVar14 + 0x39;
    }
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_140210ae0((int)*(float *)(*(longlong *)(param_1 + 0x68) + 0xf8));
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    FUN_140210ae0((int)*(float *)(*(longlong *)(param_1 + 0x68) + 0xf8));
    FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    iVar14 = iVar7 + 0x26;
    if (lVar11 != 0) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar14 = iVar7 + 0x39;
    }
    iVar15 = iVar14 + 2;
    FUN_140334390(&DAT_1410f4580,param_2,0);
    fVar17 = (float)FUN_1401575b0(DAT_141005038,
                                  *(undefined1 *)(*(longlong *)(param_1 + 0x68) + 0x118),
                                  *(undefined4 *)(*(longlong *)(param_1 + 0x68) + 0x17));
    if (DAT_1409acb08 < fVar17) {
      FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
      iVar15 = iVar14 + 0x15;
    }
    iVar15 = iVar15 + 2;
    FUN_140334390(&DAT_1410f4580,param_2,0);
  }
  if (0 < DAT_1410e86e4) {
    FUN_140337e20(&DAT_1410f4580,local_268,param_2,3);
    if (*(int *)(param_1 + 0x264) != 0) {
      FUN_1402091d0();
      FUN_140337f70(&DAT_1410f4580,local_268,param_2,iVar1);
    }
    iVar15 = iVar15 + 0x15;
    FUN_140334390(&DAT_1410f4580,param_2,0);
  }
  *(int *)(param_1 + 0x378) = iVar15 + 2;
  return;
}

