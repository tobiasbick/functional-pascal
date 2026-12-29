// [Documentation](../../../docs/pascal/program-structure/compiler/web-widgets.md)

// Read only one page of large series per frame. Recompute the mark from the
// current data before returning its flat CUI index to the FPAS hit handler.
export function charts(imports,watch,tree,{core,caption}) {
  let interactive = false;
  const ui = imports.web_ui;
  imports.web_ui = (op,arg,p,n) => {
    if (op !== 11) return ui(op,arg,p,n);
    interactive = !!arg;
    return 0;
  };
  function series(w,count,mark,select=interactive,focus) {
    interactive = false;
    const id = core.cui_make_id(w.ui,w.values[0]);
    let result = w.result;
    w.page(count,i => {
      const item = mark(i);
      if (select) {
        if (w.choose(id,i,item)) result = i;
      } else tree.add({text:item.label});
    },{id:focus});
    return result;
  }

  watch('heatmap_ex calendar_heatmap_ex',w => {
    const [,a,b,c,opts] = w.values;
    if (w.kind === 'calendar_heatmap_ex') {
      const date = new Date(0);
      const unit = opts && w.title(opts+16);
      return series(w,c,i => {
        date.setUTCFullYear(w.read(a),w.read(a+4)-1,w.read(a+8)+i);
        const day = Number.isFinite(date.getTime()) ? date.toISOString().slice(0,10) : 'Day '+(i+1);
        return {label:day+', '+number(w,b+4*i)+(unit ? ' '+unit : '')};
      });
    }
    const rows = opts && w.read(opts+4), cols = opts && w.read(opts+8);
    return series(w,b*c,i => {
      const y = Math.floor(i/c), x = i%c;
      const row = rows && w.title(rows+4*y) || 'Row '+(y+1);
      const col = cols && w.title(cols+4*x) || 'Column '+(x+1);
      return {label:row+', '+col+', '+number(w,a+4*i)};
    });
  },{layout:false});

  watch('treemap_ex funnel_ex waffle_ex split_bar_ex bar_list_ex activity_rings_ex',w => {
    const [,items,count,opts] = w.values;
    const selected = w.kind === 'treemap_ex' && opts && w.read(opts+20);
    return series(w,count,i => {
      const p = items+12*i;
      return {label:w.title(p)+', '+number(w,p+4),
        pressed:selected ? w.view.getInt32(selected,true) === i : undefined};
    });
  },{layout:false});

  watch('sankey_ex',w => {
    const [,nodes,count,links,length] = w.values;
    const node = i => w.title(nodes+4*i);
    return series(w,count+length,i => {
      if (i<count) return {label:node(i)};
      const p = links+12*(i-count);
      return {label:node(w.read(p))+' to '+node(w.read(p+4))+', '+number(w,p+8)};
    });
  },{layout:false});

  watch('radar_chart_ex line_chart_ex bar_chart_ex',w => {
    const [,data,count,opts,n] = w.values;
    const radar = w.kind === 'radar_chart_ex';
    const labels = radar ? opts : opts && w.read(opts+16);
    const length = radar ? n : opts && w.read(opts+20);
    let total = 0;
    for (let j=0;j<count;j++) total = Math.max(total,w.read(data+16*j+8));
    return series(w,radar ? n : total,i => {
      const row = [labels && i < length && w.title(labels+4*i) || 'Point '+(i+1)];
      for (let j=0;j<count;j++) {
        const p = data+16*j;
        if (i < w.read(p+8)) row.push(w.title(p)+' '+number(w,w.read(p+4)+i*4));
      }
      return {label:row.join(', ')};
    },radar && interactive);
  },{layout:false});

  watch('scatter_chart_ex',w => {
    const [,layers,count] = w.values;
    let length = 0, layer = 0, first = 0;
    for (let i=0;i<count;i++) length += w.read(layers+20*i+12);
    return series(w,length,i => {
      while (layer+1 < count && i >= first+w.read(layers+20*layer+12)) {
        first += w.read(layers+20*layer+12);
        layer++;
      }
      const p = layers+20*layer;
      const point = w.read(p+4)+8*(i-first);
      return {label:w.title(p)+', x '+number(w,point)+', y '+number(w,point+4)};
    });
  },{layout:false});

  watch('candlestick_ex',w => {
    const [,candles,count,opts] = w.values;
    const labels = opts && w.read(opts+16);
    return series(w,count,i => {
      const label = labels && w.title(labels+4*i) || 'Period '+(i+1);
      const values = ['open','high','low','close','volume'].map((name,k) =>
        name+' '+number(w,candles+20*i+4*k));
      return {label:[label,...values].join(', '),current:w.result === i || undefined};
    },interactive,w.last);
  },{layout:false});

  watch('donut_chart_ex pattern_meter_ex',w => {
    const [,parts,n,k] = w.values;
    const donut = w.kind === 'donut_chart_ex';
    return series(w,donut ? k : n,i => {
      const label = donut ? n && w.title(n+4*i) : w.title(parts+16*i);
      return {label:(label || 'Part '+(i+1))+', '+number(w,parts+(donut ? 4*i : 16*i+4))};
    },false);
  },{layout:false});

  watch('radial_gauge_ex gauge',w => {
    const [key,value,low,high,opts] = w.values;
    interactive = false;
    const label = w.name(key,opts && w.title(opts+4));
    const unit = opts && w.title(opts+12);
    tree.add({role:'meter',label,min:opts ? low : 0,max:opts ? high : 1,value,
      valuetext:unit ? value+' '+unit : undefined});
  },{layout:false});

  watch('metric_ex readout_ex dot_display_ex',w => {
    interactive = false;
    const [key,text,opts] = w.values;
    if (w.kind === 'dot_display_ex') tree.add({text:w.name(key)});
    else {
      const metric = w.kind === 'metric_ex';
      const detail = opts && w.title(opts+8);
      const unit = opts && (metric ? number(w,opts+4) : w.title(opts+4));
      tree.add({role:'status',label:w.name(key),
        text:[caption(text),unit,detail].filter(Boolean).join(' ')});
    }
  },{layout:false});

  watch('dot_chart_ex',w => {
    const [,layers,count,samples,opts] = w.values;
    const hovered = w.view.getInt32(w.output,true);
    const first = w.view.getFloat64(opts+16,true), last = w.view.getFloat64(opts+24,true);
    const chosen = series(w,samples,i => {
      const values = [];
      for (let k=0;k<count;k++) {
        const p = layers+12*k;
        const name = w.title(p+4) || 'Series '+(k+1);
        values.push(name+' '+number(w,w.read(p)+4*i));
      }
      return {label:'Point '+(i+1)+', '+values.join(', '),current:hovered === i || undefined,focusId:w.last};
    },true,w.last);
    if (chosen === undefined) return;
    let total = 0;
    for (let k=0;k<count;k++)
      total = Math.fround(total+w.view.getFloat32(w.read(layers+12*k)+4*chosen,true));
    const x = samples > 1 ? first+(last-first)*chosen/(samples-1) : first;
    w.view.setInt32(w.output,chosen,true);
    w.view.setFloat64(w.output+8,x,true);
    w.view.setFloat32(w.output+16,total,true);
    w.view.setUint8(w.output+20,1);
  },{layout:false});

  watch('event_track_ex',w => {
    const [,times,count,,,,opts] = w.values;
    const selected = w.read(opts+40);
    const index = w.view.getInt32(selected,true);
    const chosen = series(w,w.read(count),i => ({
      label:'Event '+(i+1)+', '+w.view.getFloat64(times+8*i,true),
      pressed:index === i,focusId:w.last
    }),true,w.last);
    if (chosen !== undefined) {
      w.view.setInt32(selected,chosen,true);
      w.view.setInt32(w.output+12,chosen,true);
    }
  },{layout:false});

  return () => {
    interactive = false;
  };
}

function number(w,p) {
  return String(Number(w.view.getFloat32(p,true).toPrecision(7)));
}
