"""One compact report for local runs, daily history and main release backfills."""
import hashlib
import html
import json
import math
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'compile-perf'))
from lib.render import line_panel
from lib.buckets import buckets, BUCKET_ORDER
from runtime_quality import assess_pair, DEFAULT_MAX_ROUND_SPREAD
from machine_identity import environment_contract

CASES = ('registers_16','registers_48','loops_8','loops_32','material_8','material_32')


def esc(value): return html.escape(str(value), quote=True)


def tot_priority(data):
    """Recognize scheduled ToT observations and the preserved local ToT baselines."""
    if data['kind']=='daily':
        return 0
    if data['kind']=='local' and data['label'].startswith(('tot-baseline-','current-baseline-')):
        return 1
    return 2


def latest_tot(latest):
    """Return the newest ToT attempt, including failures; never substitute a release or fix."""
    candidates=sorted((d for d in latest.values() if tot_priority(d)<2),key=lambda d:d['created'],reverse=True)
    candidates.sort(key=tot_priority)
    return candidates[0] if candidates else None


def workload_path(case, backend):
    return f'{case}-{backend}.html'


def configuration_panel(labels, series, title, unit):
    """Use a common scale for independent configurations, with thin reference bars."""
    maximum = max(value for _,_,values in series for value in values if value is not None) or 1
    body = ['<div class="chart"><h4>'+esc(title)+'</h4>']
    for i,label in enumerate(labels):
        body.append('<p><strong>'+esc(label)+'</strong></p>')
        body.append(f'<svg viewBox="0 0 1000 {len(series)*30+8}" role="img" aria-label="{esc(label)}">')
        for j,(name,color,values) in enumerate(series):
            value = values[i]
            y = j*30+4
            body.append(f'<text x="8" y="{y+14}">{esc(name)}</text>')
            if value is None:
                body.append(f'<text x="160" y="{y+14}">Unavailable</text>')
                continue
            height = 18 if name == 'slang' or name.startswith('slang ') else 6
            width = value/maximum*730
            body.append(f'<rect x="160" y="{y+(18-height)//2}" width="{width:.3f}" height="{height}" fill="{color}">'
                        f'<title>{esc(name)}: {value:.3f} {esc(unit)}</title></rect>'
                        f'<text x="{165+width:.3f}" y="{y+14}">{value:.3f} {esc(unit)}</text>')
        body.append('</svg>')
    return ''.join(body)+'</div>'


def panel(labels, series, title, unit, configurations=False):
    if not any(value is not None for _,_,values in series for value in values):
        return ('<div class="chart"><h4>'+esc(title)+'</h4>'
                '<p>No qualified measurements. See the quality results below; compile results remain available.</p></div>')
    if configurations:
        return configuration_panel(labels, series, title, unit)
    # Keep axis labels inside a responsive SVG, including the final release label.
    # Local branch names can exceed the available tick spacing. Number those
    # ticks and retain every full name in a wrapping key beneath the graph.
    numbered = any(len(label) > 14 for label in labels)
    ticks = [str(i+1) for i in range(len(labels))] if numbered else labels
    svg = line_panel(ticks, series, title, unit=unit, width=1000, height=300)
    key = '<ol>'+''.join(f'<li>{esc(label)}</li>' for label in labels)+'</ol>' if numbered else ''
    return '<div class="chart">' + svg.replace('<svg ', '<svg viewBox="0 0 1040 310" ', 1) + key + '</div>'


def element_count(data, row):
    elements = data['config'].get('elements_by_case', {}).get(row['case'], data['config']['elements'])
    if row.get('elements', elements) != elements:
        raise ValueError('Recorded element count differs from configuration')
    return elements


def contract(data, row):
    """Compiler identity may change; hardware, shaders, harness and reference may not."""
    case = row['case']
    elements = element_count(data, row)
    payload = dict(cache_policy=data.get('cache_policy', {'requested': 'legacy/default-or-unrecorded'}), environment=environment_contract(data['environment']), harness=data['harness'],
                   sources={k:v for k,v in data['sources'].items() if f'/{case}/' in k.replace('\\','/')},
                   reference=data['libraries'][row['reference']],
                   policy={k:data['config'][k] for k in ('arch','elements','compile_samples','runtime_samples','profile_samples','rounds','max_mad','min_batch_ms')},
                   runtime={k:v for k,v in next(iter(row.get('runtime', {}).get('slang', [])), {}).items()
                            if k in ('rhi','adapter','timestamp_frequency')},
                   batch=row.get('batch',data['config'].get('batch')), timer_schema=row.get('profile', {}).get('timer_schema'))
    if 'reference_dependencies' in data:
        payload['reference_dependencies'] = data['reference_dependencies'][row['reference']]
    payload['policy']['elements'] = elements
    if 'runtime_policy' in data:
        payload['runtime_policy'] = data['runtime_policy']
    payload['policy']['max_round_spread'] = data['config'].get('max_round_spread',DEFAULT_MAX_ROUND_SPREAD)
    return hashlib.sha256(json.dumps(payload, sort_keys=True).encode()).hexdigest()[:12]


def stacked(values, used, title, thin_rows=()):
    maximum = max((sum(v.values()) for _,v in values), default=1) or 1
    height = 60 + len(values)*28 + len(used)*18
    svg = [f'<svg viewBox="0 0 1000 {height}" role="img"><text x="12" y="22">{esc(title)}</text>']
    return stack_body(values, used, maximum, svg, thin_rows)


def phase_graph(points):
    points = [(d,r) for d,r in points if r.get('profile', {}).get('timers') and r['profile'].get('ok', True)]
    if not points:
        return '<p>Slang phase profiling unavailable; lean compilation remains available.</p>'
    values = [(data['label'], buckets({k:v['median'] for k,v in row['profile']['timers'].items() if v})) for data,row in points]
    used = [(name,color) for name,color in BUCKET_ORDER if any(v.get(name,0)>0 for _,v in values)]
    return stacked(values, used, 'Slang compiler internals: instrumented compileInner (ms)')


def lifecycle_graph(data, row, reference=False):
    values = []
    names = ('dll_load','global_session','compiler_context','program_create','session_create','module_load','entry_point','composition','link','code_generation','output_copy','request_cleanup','other')
    for mode in ('cold','warm'):
        samples = row['reference_lifecycle' if reference else 'lifecycle'][mode]
        values.append((mode, {name:sum(s['phases_ms'].get(name,0) for s in samples)/len(samples) for name in names}))
    colors = ('#636363','#252525','#88419d','#8c96c6','#74c476','#238b45','#a1d99b','#9e9ac8','#756bb1','#e6550d','#fdae6b','#3182bd','#bdbdbd')
    title = data['label'] + ' — ' + (row['reference'] if reference else 'Slang') + ' API lifecycle (instrumented mean ms)'
    return stacked(values, list(zip(names,colors)), title)


def lifecycle_comparison(data, row):
    """Place Slang and reference lifecycle means on the same scale for one run."""
    names = ('dll_load','global_session','compiler_context','program_create','session_create','module_load','entry_point','composition','link','code_generation','output_copy','request_cleanup','other')
    colors = ('#636363','#252525','#88419d','#8c96c6','#74c476','#238b45','#a1d99b','#9e9ac8','#756bb1','#e6550d','#fdae6b','#3182bd','#bdbdbd')
    values, thin = [], []
    for mode in ('cold', 'warm'):
        for label, key in (('Slang', 'lifecycle'), (row['reference'].upper(), 'reference_lifecycle')):
            samples = row.get(key, {}).get(mode, [])
            if not samples:
                continue
            if key == 'reference_lifecycle':
                thin.append(len(values))
            values.append((label+' '+mode, {name:sum(s['phases_ms'].get(name,0) for s in samples)/len(samples) for name in names}))
    used = [(name,color) for name,color in zip(names,colors) if any(v.get(name,0)>0 for _,v in values)]
    return stacked(values, used, 'Cold and warm API lifecycle (instrumented mean ms)', thin_rows=thin) if values else '<p>API lifecycle profiling unavailable.</p>'


def stack_body(values, used, maximum, svg, thin_rows=()):
    label_width = min(420, max(155, 16 + 7 * max((len(label) for label,_ in values), default=0)))
    plot_width = 1000 - label_width - 110
    for i,(label,parts) in enumerate(values):
        y = 42+i*28; x=label_width
        bar_height = 6 if i in thin_rows else 18
        bar_y = y + (18-bar_height)//2
        svg.append(f'<text x="8" y="{y+14}">{esc(label)}</text>')
        for name,color in used:
            value=parts.get(name,0); width=value/maximum*plot_width
            svg.append(f'<rect x="{x:.2f}" y="{bar_y}" width="{width:.2f}" height="{bar_height}" fill="{color}"><title>{esc(name)}: {value:.3f} ms</title></rect>')
            x+=width
        svg.append(f'<text x="{x+5:.2f}" y="{y+14}">{sum(parts.values()):.2f}</text>')
    for i,(name,color) in enumerate(used):
        y=60+len(values)*28+i*18
        svg.append(f'<rect x="12" y="{y-11}" width="10" height="10" fill="{color}"/><text x="28" y="{y}">{esc(name)}</text>')
    return '<div class="chart">'+''.join(svg)+'</svg></div>'


def page(path, title, body, workload=False):
    path.parent.mkdir(parents=True,exist_ok=True)
    ui = (Path(__file__).with_name('report_ui.html').read_text(encoding='utf-8') if workload else '')
    path.write_text('<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width">'
                   f'<title>{esc(title)}</title><style>body{{font:15px/1.5 system-ui;color:#172b40;background:#fafbfc;margin:32px}}'
                   'main{max-width:1200px;margin:auto}table{border-collapse:collapse;width:100%}td,th{padding:8px;border-bottom:1px solid #ddd;text-align:left}'
                   '.chart{background:white;border:1px solid #ddd;padding:12px;margin:20px 0}.chart svg{width:100%;height:auto;font:12px sans-serif}'
                   'a{color:#075da8}summary{cursor:pointer}</style><main><a href="index.html">Compiler comparisons</a>'
                   f'<h1>{esc(title)}</h1>{body}</main>{ui}',encoding='utf-8')


def geometric_summary(points, mode):
    """Use the same positive, finite workload pairs for both compiler means and their ratio."""
    pairs = []
    for data, row in points:
        values = [row['compile'][impl][mode]['timers']['api_ms']['median'] for impl in ('slang',row['reference'])]
        if all(isinstance(v,(int,float)) and not isinstance(v,bool) and math.isfinite(v) and v>0 for v in values):
            pairs.append(values)
    if not pairs:
        return None
    means = [math.exp(sum(math.log(p[i]) for p in pairs)/len(pairs)) for i in (0,1)]
    return dict(slang_ms=means[0], reference_ms=means[1], ratio=means[0]/means[1], count=len(pairs))


def overview_phases(points, mode):
    """Average paired per-workload lifecycle means; arithmetic slices remain additive."""
    paired = [(d,r) for d,r in points if r.get('lifecycle',{}).get(mode) and r.get('reference_lifecycle',{}).get(mode)]
    if not paired:
        return '<p>No paired lifecycle profiles available.</p>'
    # Keep every recorded phase. Coarse API output includes downstream compilation;
    # separate CLI timers must not be spliced into this API measurement.
    groups = (
        ('Compiler DLL load', '#636363', ('dll_load',)),
        ('Global/compiler context', '#252525', ('global_session','compiler_context')),
        ('Module frontend', '#238b45', ('module_load',)),
        ('Generate output / backend', '#e6550d', ('code_generation',)),
        ('Request setup / cleanup', '#756bb1', ('program_create','session_create','entry_point','composition','link','output_copy','request_cleanup')),
        ('Other API work', '#bdbdbd', ('other',)),
    )
    values=[]
    for label,key in (('Slang','lifecycle'),(paired[0][1]['reference'].upper(),'reference_lifecycle')):
        per_case=[]
        for _,row in paired:
            samples=row[key][mode]
            per_case.append({title:sum(sum(s['phases_ms'].get(name,0) for name in phases) for s in samples)/len(samples) for title,_,phases in groups})
        values.append((label,{title:sum(p[title] for p in per_case)/len(per_case) for title,_,_ in groups}))
    used=[(title,color) for title,color,_ in groups if any(v.get(title,0)>0 for _,v in values)]
    return f'<p class="boundary-note">Paired profiles: {len(paired)}/{len(CASES)} workloads. Arithmetic mean of each workload’s phase means; ms.</p>'+stacked(values,used,mode.title()+' API phase attribution',thin_rows=(1,))


def overview(latest):
    """Summarize one archived run at a time without combining unlike machines or contracts."""
    body='<p>Cold and warm compilation against CUDA/NVRTC and HLSL/DXC across six workloads.</p>'
    body+='<p class="boundary-note">Geometric means use paired lean API medians. Slang/reference above 1× means Slang is slower; percentage change is 100 × (ratio − 1). Missing workloads are excluded from both means and coverage is shown.</p>'
    datasets=[]
    for kind in ('daily','release','local'):
        selected=[d for (k,_),d in latest.items() if k==kind]
        selected.sort(key=lambda d:tuple(map(int,d['label'][1:].split('.'))) if kind=='release' else d['label'])
        datasets.extend(selected[-(5 if kind=='release' else 30):])
    datasets.sort(key=lambda d:d['created'],reverse=True)
    datasets.sort(key=tot_priority)
    for i,data in enumerate(datasets):
        body+=f'<section class="overview-run" data-run="{i}" data-label="{esc(data["kind"]+" / "+data["label"])}">'
        title='Latest recorded ToT' if i==0 and tot_priority(data)<2 else data['kind']+' / '+data['label']
        body+=f'<h2>{esc(title)}</h2><p class="boundary-note">{esc(data["label"])} · {esc(data.get("compiler","Unavailable"))} · {esc(data["created"])}</p>'
        if not data['complete']:
            body+='<p class="failure">Incomplete run: '+esc(data.get('error','interrupted'))+'. Completed compile stages remain visible; no older successful attempt is substituted.</p>'
        summary='<h2>Compile times</h2><table class="overview-summary"><thead><tr><th>Backend / reference</th><th>Mode</th><th>Slang</th><th>Reference</th><th>Slang / reference</th><th>Workloads</th></tr></thead><tbody>'
        phase_cards=''
        for backend,title,reference in (('cuda','CUDA / NVRTC','nvrtc'),('d3d12','D3D12 / HLSL / DXC','dxc')):
            points=[(data,r) for r in data['rows'] if r['backend']==backend and r['case'] in CASES and r.get('compile_valid',data['complete'] and bool(r.get('compile')))]
            for mode in ('cold','warm'):
                stats=geometric_summary(points,mode)
                if stats:
                    summary+=f'<tr><th>{title}</th><td>{mode.title()}</td><td>{stats["slang_ms"]:.3f} ms</td><td>{stats["reference_ms"]:.3f} ms</td><td><strong>{stats["ratio"]:.2f}×</strong> ({100*(stats["ratio"]-1):+.1f}%)</td><td>{stats["count"]}/{len(CASES)}</td></tr>'
                else:
                    summary+=f'<tr><th>{title}</th><td>{mode.title()}</td><td colspan="3">No valid paired measurements</td><td>0/{len(CASES)}</td></tr>'
            phase_cards+=f'<section class="overview-backend"><h2>{title} — API phase breakdown</h2>'
            for mode in ('cold','warm'):
                phase_cards+=f'<div class="overview-phase" data-mode="{mode}">'+overview_phases(points,mode)+'</div>'
            phase_cards+='</section>'
        body+=summary+'</tbody></table><p class="boundary-note">Phase bars below use separate instrumented API profiles. Arithmetic phase means add to the total; they are not the geometric means above. Generate output includes downstream compiler work.</p>'+phase_cards
        body+='<h2>Individual measurements</h2><table><thead><tr><th>Workload</th><th>CUDA</th><th>D3D12</th></tr></thead><tbody>'
        for case in CASES:
            body+=f'<tr><th>{esc(case)}</th>'
            for backend in ('cuda','d3d12'):
                row=next((r for r in data['rows'] if r['case']==case and r['backend']==backend),None)
                status='Open measurements' if row else 'No measurements in this run'
                anchor='tot' if data is latest_tot(latest) else 'history-'+data['kind']
                body+=f'<td><a href="{workload_path(case,backend)}#{anchor}">{status}</a></td>'
            body+='</tr>'
        body+=f'</tbody></table><p><a href="{esc(data["href"])}">Raw measurements and provenance for this run</a></p></section>'
    return body


def tot_sections(data, case, backend):
    """Render the current ToT pair and its separately measured phases without hiding history."""
    body='<section id="tot"><h2>Latest recorded ToT</h2>'
    phases='<section id="phases"><h2>ToT compile phases</h2>'
    if data is None:
        return body+'<p>No ToT measurements recorded.</p></section>', phases+'<p>No ToT profiles recorded.</p></section>'
    body+=f'<p class="boundary-note">{esc(data["label"])} · {esc(data.get("compiler","Unavailable"))} · {esc(data["created"])}</p>'
    body+=f'<p><a href="{esc(data["href"])}">Raw ToT measurements</a></p>'
    row=next((r for r in data['rows'] if r['case']==case and r['backend']==backend),None)
    if not data['complete']:
        body+='<p class="failure">Incomplete ToT run: '+esc(data.get('error','interrupted'))+'</p>'
    if row is None or not row.get('compile_valid',data['complete'] and bool(row.get('compile'))):
        body+='<p>ToT compile results unavailable. Older measurements remain in history.</p>'
        return body+'</section>',phases+'<p>No valid ToT profiles available.</p></section>'
    ref=row['reference']
    quality=assess_pair(row.get('runtime',{}),data['config'],row.get('batch',data['config'].get('batch')))
    qualified=row.get('stable') is True and bool(row.get('runtime_summary')) and all(v['stable'] for v in quality.values())
    body+=f'<table class="tot-summary"><thead><tr><th>Measurement</th><th>Slang</th><th>{ref.upper()}</th><th>Slang / reference</th></tr></thead><tbody>'
    series=[]
    for mode,colors in (('cold',('#1769aa','#d47315')),('warm',('#659eca','#f1b878'))):
        a,b=[row['compile'][impl][mode]['timers']['api_ms']['median'] for impl in ('slang',ref)]
        ratio=f'{a/b:.2f}× ({100*(a/b-1):+.1f}%)' if b>0 else 'Unavailable'
        body+=f'<tr><th>{mode.title()} compile</th><td>{a:.3f} ms</td><td>{b:.3f} ms</td><td>{ratio}</td></tr>'
        for impl,color,value in zip(('slang',ref),colors,(a,b)):
            series.append((impl+' '+mode,color,[value]))
    if qualified:
        a,b=[row['runtime_summary'][impl]['median']*1000 for impl in ('slang',ref)]
        body+=f'<tr><th>GPU runtime</th><td>{a:.3f} µs</td><td>{b:.3f} µs</td><td>{a/b:.3f}× ({100*(a/b-1):+.2f}%)</td></tr>'
    else:
        body+='<tr><th>GPU runtime</th><td colspan="3">Unavailable — runtime quality checks did not pass.</td></tr>'
    body+='</tbody></table><p class="boundary-note">Compile values are lean API medians. Cold includes initialization; warm uses a resident context and a fresh request. GPU runtime is the conditioned execution median. Above 1× means Slang is slower.</p>'
    body+=panel(['ToT'],series,'ToT cold and warm compilation','ms',configurations=True)
    runtime=[(impl,color,[row['runtime_summary'][impl]['median']*1000 if qualified else None]) for impl,color in (('slang','#1769aa'),(ref,'#d47315'))]
    body+=panel(['ToT'],runtime,'ToT GPU runtime per iteration','µs',configurations=True)
    phases+='<p class="boundary-note">Separate instrumented measurements. API lifecycle includes startup; CLI compileInner excludes DLL/global-session setup. Neither is added to the lean API measurements.</p>'
    phases+=lifecycle_comparison(data,row)+phase_graph([(data,row)])+'</section>'
    return body+'</section>',phases


def render(results):
    """Render overview and per-workload/backend pages from archived results.json files.

    Read schemas 1 and 2, retaining raw JSON links. The latest attempt for a label
    suppresses older successes even if it failed. Completed compile stages remain
    visible in partial attempts; missing/failed runtime and profiles are withheld.
    """
    root = Path(results)/'compiler-comparison'; root.mkdir(parents=True,exist_ok=True)
    runs = []
    for path in root.glob('*/*/*/results.json'):
        data=json.loads(path.read_text(encoding='utf-8'))
        if data.get('schema_version') in (1, 2):
            data['href']=path.relative_to(root).as_posix(); runs.append(data)
    runs.sort(key=lambda d:d['created'])
    # The latest attempt remains visible even if it failed; never substitute an older success.
    latest = {}
    for data in runs: latest[(data['kind'],data['label'])] = data
    links=[]
    tot=latest_tot(latest)
    for case in CASES:
        measured=[]
        for backend in ('cuda','d3d12'):
            backend_rows=[(d,r) for d in runs for r in d['rows'] if r['case']==case and r['backend']==backend]
            if backend_rows: measured.append(backend)
            reference='CUDA / NVRTC' if backend=='cuda' else 'HLSL / DXC'
            body=f'<p class="report-intro">Slang versus {reference}. Lower times are better.</p><nav class="workload-nav"><a href="#tot">ToT results</a> · <a href="#history">History</a> · <a href="#phases">ToT compile phases</a></nav>'
            current,phases=tot_sections(tot,case,backend)
            body+=current+'<section id="history"><h2>History</h2>'
            for kind,title in (('daily','Daily'),('release','Main releases'),('local','Local')):
                selected=[d for (k,_),d in latest.items() if k==kind]
                selected.sort(key=lambda d: tuple(map(int,d['label'][1:].split('.'))) if kind=='release' else d['label'])
                selected=selected[-(5 if kind=='release' else 30):]
                cohorts={}
                for d in selected:
                    for row in d['rows']:
                        if row['case']==case and row['backend']==backend and row.get('compile_valid', d['complete'] and bool(row.get('compile'))):
                            cohorts.setdefault(contract(d,row),[]).append((d,row))
                body+=f'<h3 id="history-{kind}">{title if kind!="local" else "Local configurations"}</h3>'
                if not cohorts:
                    body+='<p>No valid measurements recorded.</p>'
                    continue
                for key,points in cohorts.items():
                    elements=element_count(*points[0])
                    body+=f'<section class="comparison-group" data-backend="{backend}" data-history="{kind}" data-contract="{key}">'
                    if len(cohorts)>1:
                        body+=f'<p class="boundary-note">Measurement set {key}; settings differ between sets, so their histories are kept separate.</p>'
                    metadata=f'<p>Comparison contract {key} · {elements:,} elements / batch {points[0][1].get("batch",points[0][0]["config"].get("batch"))}</p>'
                    for d,r in points:
                        if r.get('errors'):
                            body+='<p>'+esc(d['label'])+' — failed stages: '+esc(r['errors'])+'</p>'
                    metadata+=f'<p>Compiler cache policy: {esc(points[0][0].get("cache_policy", {}).get("requested", "legacy/default-or-unrecorded"))}. Cold means process-cold; OS caches are not flushed.</p>'
                    metadata+=f'<p>GPU warmup policy: {esc(points[0][0].get("runtime_policy", "legacy/unrecorded"))}. Conditioning is outside measured GPU samples.</p>'
                    indexed={d['label']:(d,r) for d,r in points}; labels=[d['label'] for d in selected]
                    series=[]
                    ref=points[0][1]['reference']
                    for mode,colors in (('cold',('#1769aa','#d47315')),('warm',('#659eca','#f1b878'))):
                        for impl,color in zip(('slang',ref),colors):
                            series.append((impl+' '+mode,color,[indexed[l][1]['compile'][impl][mode]['timers']['api_ms']['median'] if l in indexed else None for l in labels]))
                    body+='<h4>Compile time</h4>'
                    body+=panel(labels,series,'Lean compilation — API only','ms', configurations=kind=='local')
                    quality={d['label']:assess_pair(r.get('runtime',{}),d['config'],r.get('batch',d['config'].get('batch'))) for d,r in points}
                    qualified={d['label']:r.get('stable') is True and bool(r.get('runtime_summary')) and all(v['stable'] for v in quality[d['label']].values()) for d,r in points}
                    runtime=[(impl,color,[indexed[l][1]['runtime_summary'][impl]['median']*1000 if l in indexed and qualified[l] else None for l in labels]) for impl,color in (('slang','#1769aa'),(ref,'#d47315'))]
                    body+='<h4>GPU runtime</h4><p class="boundary-note">Median time per iteration; compilation, JIT, input uploads and validation are excluded. Both implementations must pass the runtime quality checks.</p>'
                    body+=panel(labels,runtime,'GPU runtime per iteration','µs', configurations=kind=='local')
                    metadata+='<p>Runtime quality is reassessed from archived samples without changing them. Both implementations must pass pooled and within-round MAD, minimum batch duration in every round, and between-round median spread. Failed quality checks leave both runtime series and the ratio unavailable; compile results remain visible. CUDA parameter copies and dispatch gaps remain inside the GPU timestamp interval.</p>'
                    cfg=points[0][0]['config']
                    metadata+=f'<p>Limits: MAD {cfg["max_mad"]:.1%}; round spread {cfg.get("max_round_spread",DEFAULT_MAX_ROUND_SPREAD):.1%}; each round’s median batch ≥ {cfg["min_batch_ms"]:g} ms. Round spread is (maximum − minimum round median) / median of round medians. These are repeatability checks, not regression thresholds.</p>'
                    body+='<details class="measurement-details"><summary>Measurement details, quality and raw data</summary>'+metadata
                    body+='<table><tr><th>Run</th><th>Compiler</th><th>GPU quality</th><th>Slang/reference GPU ratio</th><th>Pooled MAD Slang/reference</th><th>Round spread Slang/reference</th></tr>'
                    for d,r in points:
                        a,b=(r.get('runtime_summary', {}).get(i, {}) for i in ('slang',ref))
                        q=quality[d['label']]
                        ratio=f'{a["median"]/b["median"]:.3f}×' if qualified[d['label']] else 'Unavailable'
                        reasons=[impl+': '+', '.join(v['reasons']) for impl,v in q.items() if not v['stable']]
                        status='Stable' if qualified[d['label']] else '; '.join(reasons) or 'Collection quality gate failed'
                        spread=' / '.join(f'{q[i]["relative_round_spread"]:.2%}' if q[i]['relative_round_spread'] is not None else 'Missing' for i in ('slang',ref))
                        mad=' / '.join(f'{q[i]["pooled_relative_mad"]:.1%}' if q[i]['pooled_relative_mad'] is not None else 'Missing' for i in ('slang',ref))
                        body+=f'<tr><td><a href="{esc(d["href"])}">{esc(d["label"])}</a></td><td>{esc(d["compiler"])}</td><td>{esc(status)}</td><td>{ratio}</td><td>{mad}</td><td>{spread}</td></tr>'
                    body+='</table>'
                    body+='<details><summary>Runtime samples by round</summary><table><tr><th>Run</th><th>Implementation</th><th>Round medians µs</th><th>Round MADs</th><th>Shortest median batch ms</th></tr>'
                    for d,r in points:
                        for impl,q in quality[d['label']].items():
                            medians=', '.join(f'{v*1000:.3f}' for v in q['round_medians_ms']) or 'Missing'
                            mads=', '.join(f'{v:.1%}' for v in q['round_relative_mads']) or 'Missing'
                            batch=f'{q["shortest_batch_ms"]:.2f}' if q['shortest_batch_ms'] is not None else 'Missing'
                            body+=f'<tr><td>{esc(d["label"])}</td><td>{esc(impl)}</td><td>{medians}</td><td>{mads}</td><td>{batch}</td></tr>'
                    body+='</table></details></details></section>'
            body+='</section>'+phases
            page(root/workload_path(case,backend),case+' — '+reference,body,workload=True)
        # Keep old workload URLs as small link pages; all result pages are compiler-specific.
        destinations=' · '.join(f'<a href="{workload_path(case,b)}">'+('CUDA / NVRTC' if b=='cuda' else 'HLSL / DXC')+'</a>' for b in ('cuda','d3d12'))
        page(root/(case+'.html'),case,'<p>'+destinations+'</p>')
        links.append(f'<tr><td>{case}</td><td>'+destinations+'</td></tr>')
    body=overview(latest) if latest else '<p>No results yet.</p><table><tr><th>Test</th><th>Backends</th></tr>'+''.join(links)+'</table>'
    body+='<details><summary>All archived attempts</summary><ul>'+''.join(f'<li><a href="{esc(d["href"])}">{esc(d["kind"]+" / "+d["label"])}</a> — {"complete" if d["complete"] else "FAILED: "+esc(d.get("error","interrupted"))}</li>' for d in reversed(runs))+'</ul></details>'
    body+=(Path(__file__).with_name('overview_ui.html').read_text(encoding='utf-8'))
    page(root/'index.html','CUDA/HLSL compiler comparisons',body)
