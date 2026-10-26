
/* private: void __cdecl CChartAxis::Recalculate(void) __ptr64 */

void __thiscall CChartAxis::Recalculate(CChartAxis *this)

{
                    /* 0x7d20  3743  ?Recalculate@CChartAxis@@AEAAXXZ */
  if (this[0x40] != (CChartAxis)0x0) {
    (**(code **)(*(longlong *)this + 0x58))();
  }
                    /* WARNING: Could not recover jumptable at 0x000180007d40. Too many branches */
                    /* WARNING: Treating indirect jump as call */
  (**(code **)(*(longlong *)this + 0x60))(this);
  return;
}

