
/* public: void __cdecl CMainCalcInterface::RegisterCallBackFunc(long (__cdecl*)(char *
   __ptr64,short,short,void * __ptr64,short,struct tag_NTime,struct tag_NTime,unsigned char,unsigned
   long),long (__cdecl*)(char * __ptr64,short,char * __ptr64,long,short,short,unsigned long),long
   (__cdecl*)(int,void * __ptr64,int,void * __ptr64,int & __ptr64,long)) __ptr64 */

void __thiscall
CMainCalcInterface::RegisterCallBackFunc
          (CMainCalcInterface *this,
          _func_long_char_ptr_short_short_void_ptr_short_tag_NTime_tag_NTime_uchar_ulong *param_1,
          _func_long_char_ptr_short_char_ptr_long_short_short_ulong *param_2,
          _func_long_int_void_ptr_int_void_ptr_int_ptr_long *param_3)

{
                    /* 0xa34a0  30
                       ?RegisterCallBackFunc@CMainCalcInterface@@QEAAXP6AJPEADFFPEAXFUtag_NTime@@2EK@ZP6AJ0F0JFFK@ZP6AJH1H1AEAHJ@Z@Z
                        */
  DAT_180339930 = param_1;
  DAT_180339938 = param_2;
  DAT_180339940 = param_3;
  return;
}

