const echarts = require('./echarts.min.js');
const fs = require('fs');

function run(file, label){
  const raw = JSON.parse(fs.readFileSync(file,'utf8'));
  const dates = raw.map(r=>r.date);
  const data = raw.map(r=>({open:r.open,high:r.high,low:r.low,close:r.close}));
  const supertrendData = raw.map(r=>({date:r.date,SUPERTREND:r.SUPERTREND,SUPERTREND_DIR:r.SUPERTREND_DIR}));
  const d2i={}; dates.forEach((d,i)=>d2i[d]=i);

  const stMap={}, dirMap={};
  supertrendData.forEach(d=>{
    if(d.SUPERTREND!=null&&d.SUPERTREND!=undefined)stMap[d.date]=d.SUPERTREND;
    if(d.SUPERTREND_DIR!=null&&d.SUPERTREND_DIR!=undefined)dirMap[d.date]=Math.round(d.SUPERTREND_DIR);
  });
  const stPts=dates.map(date=>{const v=stMap[date],dir=dirMap[date]; if(v!==undefined&&dir!==undefined)return[date,v,dir]; return null;}).filter(Boolean);
  const runs=[]; let cur=null;
  for(const pt of stPts){ if(!cur||pt[2]!==cur.dir){ if(cur)runs.push(cur); cur={dir:pt[2],pts:[pt]}; } else cur.pts.push(pt); }
  if(cur)runs.push(cur);
  for(let j=1;j<runs.length;j++){ runs[j].pts=[runs[j-1].pts[runs[j-1].pts.length-1],...runs[j].pts]; }
  const series=[];
  for(const run of runs){ const col=run.dir===1?'#f85149':'#3fb950'; series.push({name:'SuperTrend',type:'line',data:run.pts,symbol:'none',step:'start',lineStyle:{color:col,width:2,type:'dashed'},connectNulls:true,z:11}); }
  const downBase=dates.map(date=>{const dd=dirMap[date],s=stMap[date]; if(dd===-1&&s!==undefined){const di=d2i[date],o=data[di].open,c=data[di].close;return[date,Math.max(o,c)];} return[date,'-'];});
  const downArea=dates.map(date=>{const dd=dirMap[date],s=stMap[date]; if(dd===-1&&s!==undefined){const di=d2i[date],o=data[di].open,c=data[di].close,b=Math.max(o,c);return[date,Math.abs(s-b)];} return[date,'-'];});
  series.push({name:'ST空头下界',type:'line',data:downBase,stack:'stdown',symbol:'none',step:'start',lineStyle:{opacity:0},areaStyle:{opacity:0},silent:true,z:3});
  series.push({name:'ST空头填充',type:'line',data:downArea,stack:'stdown',symbol:'none',step:'start',lineStyle:{opacity:0},areaStyle:{color:'rgba(63,185,80,0.22)'},silent:true,z:3});
  const upBase=dates.map(date=>{const dd=dirMap[date],s=stMap[date]; if(dd===1&&s!==undefined){return[date,s];} return[date,'-'];});
  const upArea=dates.map(date=>{const dd=dirMap[date],s=stMap[date]; if(dd===1&&s!==undefined){const di=d2i[date],o=data[di].open,c=data[di].close,lo=Math.min(o,c);return[date,lo-s];} return[date,'-'];});
  series.push({name:'ST多头下界',type:'line',data:upBase,stack:'stup',symbol:'none',step:'start',lineStyle:{opacity:0},areaStyle:{opacity:0},silent:true,z:3});
  series.push({name:'ST多头填充',type:'line',data:upArea,stack:'stup',symbol:'none',step:'start',lineStyle:{opacity:0},areaStyle:{color:'rgba(248,81,73,0.22)'},silent:true,z:3});
  series.push({name:'K线',type:'candlestick',data:data.map(d=>[d.open,d.close,d.low,d.high])});

  let _yLo=Infinity,_yHi=-Infinity;
  for(const _d of data){ if(_d.low<_yLo)_yLo=_d.low; if(_d.high>_yHi)_yHi=_d.high; }
  let _yMin,_yMax;
  if(isFinite(_yLo)&&isFinite(_yHi)&&_yHi>_yLo){
    const _kspan=_yHi-_yLo;
    let _extra=0;
    if(supertrendData&&supertrendData.length){
      for(const _d of supertrendData){ const _v=_d.SUPERTREND; if(_v!=null&&_v!==undefined){ const _d2=Math.max(_yLo-_v,_v-_yHi); if(_d2>_extra)_extra=_d2; } }
    }
    _extra=Math.min(_extra,_kspan*0.15);
    const _pad=Math.max(_kspan*0.06,_extra);
    _yMin=_yLo-_pad; _yMax=_yHi+_pad;
  }

  const chart=echarts.init(null,null,{renderer:'svg',ssr:true,width:1000,height:600});
  chart.setOption({
    backgroundColor:'#0d1117',animation:false,
    grid:{left:60,right:60,top:12,bottom:48},
    xAxis:{type:'category',data:dates,axisLabel:{show:false}},
    yAxis:{type:'value',position:'right',min:_yMin,max:_yMax,axisLabel:{show:false}},
    series
  });
  const svg=chart.renderToSVGString(); chart.dispose();

  // candlestick 在 SSR 里渲染成 path（每根 K 线一个 path，含 y 坐标）。
  // 收集所有 path 的 y 数值，统计落在网格区(12..552)的，取极值 = K 线实际像素范围。
  const gridTop=12, gridBot=600-48;
  const ys=[...svg.matchAll(/y="(-?[\d.]+)"/g)].map(m=>+m[1]).filter(y=>y>=gridTop-2&&y<=gridBot+2);
  let share=0;
  if(ys.length){
    const yMin=Math.min(...ys), yMax=Math.max(...ys);
    share=(yMax-yMin)/(gridBot-gridTop)*100;
  }
  const redFill=svg.includes('rgb(248,81,73)');
  const greenFill=svg.includes('rgb(63,185,80)');
  console.log(`${label}: 轴=[${_yMin.toFixed(1)},${_yMax.toFixed(1)}] K线像素占=${share.toFixed(1)}% 红带=${redFill} 绿带=${greenFill}  (占比>60% 即不压扁)`);
}
run('C:/work/hqaiquant/combo_sh600519_day.json','日线(尾250)');
run('C:/work/hqaiquant/combo_sh600519_min5.json','分钟线(尾250)');
console.log('DONE');
