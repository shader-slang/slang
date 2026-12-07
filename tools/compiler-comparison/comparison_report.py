"""One compact report for local runs, daily history and main release backfills."""
import hashlib
import html
import json
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/'compile-perf'))
from lib.render import line_panel
from lib.buckets import buckets, BUCKET_ORDER
from runtime_quality import assess_pair, DEFAULT_MAX_ROUND_SPREAD
from machine_identity import environment_contract


def esc(value): return html.escape(str(value), quote=True)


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


def page(path, title, body):
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_text('<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width">'
                   f'<title>{esc(title)}</title><style>body{{font:15px/1.5 system-ui;color:#172b40;background:#fafbfc;margin:32px}}'
                   'main{max-width:1200px;margin:auto}table{border-collapse:collapse;width:100%}td,th{padding:8px;border-bottom:1px solid #ddd;text-align:left}'
                   '.chart{background:white;border:1px solid #ddd;padding:12px;margin:20px 0}.chart svg{width:100%;height:auto;font:12px sans-serif}'
                   'a{color:#075da8}summary{cursor:pointer}</style><main><a href="index.html">Compiler comparisons</a>'
                   f'<h1>{esc(title)}</h1>{body}</main>',encoding='utf-8')


def render(results):
    """Replace index/six case HTML pages from compiler-comparison/kind/label/attempt/results.json.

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
    for case in ('registers_16','registers_48','loops_8','loops_32','material_8','material_32'):
        measured=[]; body='<p>Lean API timings compare Slang with NVRTC (CUDA) or DXC (HLSL). Cold includes library/context initialization; warm uses fresh requests in a resident context. OS caches are not flushed. GPU times are serialized batch throughput, excluding compile, JIT, input buffer uploads and validation. CUDA parameter copies and dispatch gaps are inside the GPU timestamp interval.</p>'
        body+='<p>Slang phases are measured separately with instrumentation. Exclusive slices tile compileInner, not lean API or process time. Initialization outside compileInner is excluded; output residuals may include downstream compiler work.</p>'
        for backend in ('cuda','d3d12'):
            backend_rows=[(d,r) for d in runs for r in d['rows'] if r['case']==case and r['backend']==backend]
            if not backend_rows: continue
            measured.append(backend);body+=f'<h2 id="{backend}">{backend}</h2>'
            for kind,title in (('daily','Daily'),('release','Main releases'),('local','Local')):
                selected=[d for (k,_),d in latest.items() if k==kind]
                selected.sort(key=lambda d: tuple(map(int,d['label'][1:].split('.'))) if kind=='release' else d['label'])
                selected=selected[-(5 if kind=='release' else 30):]
                cohorts={}
                for d in selected:
                    for row in d['rows']:
                        if row['case']==case and row['backend']==backend and row.get('compile_valid', d['complete'] and bool(row.get('compile'))):
                            cohorts.setdefault(contract(d,row),[]).append((d,row))
                if not cohorts: continue
                body+=f'<h3>{title}</h3>'
                for key,points in cohorts.items():
                    elements=element_count(*points[0])
                    body+=f'<p>Comparison contract {key} · {elements:,} elements / batch {points[0][1].get("batch",points[0][0]["config"].get("batch"))}</p>'
                    for d,r in points:
                        if r.get('errors'):
                            body+='<p>'+esc(d['label'])+' — failed stages: '+esc(r['errors'])+'</p>'
                    body+=f'<p>Compiler cache policy: {esc(points[0][0].get("cache_policy", {}).get("requested", "legacy/default-or-unrecorded"))}. Cold means process-cold; OS caches are not flushed.</p>'
                    body+=f'<p>GPU warmup policy: {esc(points[0][0].get("runtime_policy", "legacy/unrecorded"))}. Conditioning is outside measured GPU samples.</p>'
                    indexed={d['label']:(d,r) for d,r in points}; labels=[d['label'] for d in selected]
                    series=[]
                    ref=points[0][1]['reference']
                    for mode,colors in (('cold',('#1769aa','#d47315')),('warm',('#659eca','#f1b878'))):
                        for impl,color in zip(('slang',ref),colors):
                            series.append((impl+' '+mode,color,[indexed[l][1]['compile'][impl][mode]['timers']['api_ms']['median'] if l in indexed else None for l in labels]))
                    body+=panel(labels,series,'Lean compilation — API only','ms', configurations=kind=='local')
                    quality={d['label']:assess_pair(r['runtime'],d['config'],r.get('batch',d['config'].get('batch'))) for d,r in points}
                    qualified={d['label']:r.get('stable') is True and bool(r.get('runtime_summary')) and all(v['stable'] for v in quality[d['label']].values()) for d,r in points}
                    runtime=[(impl,color,[indexed[l][1]['runtime_summary'][impl]['median']*1000 if l in indexed and qualified[l] else None for l in labels]) for impl,color in (('slang','#1769aa'),(ref,'#d47315'))]
                    body+=panel(labels,runtime,'GPU runtime per iteration','µs', configurations=kind=='local')
                    body+='<p>Runtime quality is reassessed from archived samples without changing them. Both implementations must pass pooled and within-round MAD, minimum batch duration in every round, and between-round median spread. Failed quality checks leave both runtime series and the ratio unavailable; compile results remain visible.</p>'
                    cfg=points[0][0]['config']
                    body+=f'<p>Limits: MAD {cfg["max_mad"]:.1%}; round spread {cfg.get("max_round_spread",DEFAULT_MAX_ROUND_SPREAD):.1%}; each round’s median batch ≥ {cfg["min_batch_ms"]:g} ms. Round spread is (maximum − minimum round median) / median of round medians. These are repeatability checks, not regression thresholds.</p>'
                    body+=phase_graph(points)
                    body+='<details><summary>API lifecycle attribution: Slang and reference</summary><p>Each stack uses arithmetic means of disjoint phase durations, so it tiles mean API time. Other includes bookkeeping and profiler overhead. Global-context teardown and file I/O are outside the API boundary. Do not add these stacks to CLI phases or lean totals. API time is already contained in command/service time; never add them.</p>'
                    for d,r in points:
                        if "lifecycle" in r: body+=lifecycle_graph(d,r)
                        if "reference_lifecycle" in r: body+=lifecycle_graph(d,r,reference=True)
                    body+='</details>'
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
                    body+='</table></details>'
        page(root/(case+'.html'),case,body if measured else '<p>No results yet.</p>')
        links.append(f'<tr><td><a href="{case}.html">{case}</a></td><td>'+ ' · '.join(f'<a href="{case}.html#{b}">{b}</a>' for b in measured)+'</td></tr>')
    body='<p>Slang versus equivalent CUDA/NVRTC and HLSL/DXC shaders. Compile and runtime history plus separate Slang phase stacks. Ratios above 1 mean Slang is slower. Failed/unstable points leave gaps; changed contracts are not connected. Cold/warm command timings and raw samples are retained in each run JSON.</p><table><tr><th>Test</th><th>Backends</th></tr>'+''.join(links)+'</table>'
    body+='<h2>Runs</h2><ul>'+''.join(f'<li><a href="{esc(d["href"])}">{esc(d["kind"]+" / "+d["label"])}</a> — {"complete" if d["complete"] else "FAILED: "+esc(d.get("error","interrupted"))}</li>' for d in reversed(runs))+'</ul>'
    page(root/'index.html','CUDA/HLSL compiler comparisons',body)
