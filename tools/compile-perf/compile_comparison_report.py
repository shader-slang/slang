"""Render matched compile studies without mixing them into older CLI-only history."""
import datetime
import html
import json
from pathlib import Path
import shutil

from breakdown import render_stacked_svg


def esc(value):
    return html.escape(str(value), quote=True)


def comparison(row):
    """Show cold/warm API and process/service samples on one shared millisecond axis."""
    implementations = ['slang', row['reference']]
    reference_name = 'HLSL / DXC' if row['reference'] == 'dxc' else 'CUDA / NVRTC'
    categories = [('cold', 'api_ms', 'Cold API'), ('warm', 'api_ms', 'Warm API'),
                  ('cold', 'command_ms', 'Cold command'), ('warm', 'command_ms', 'Warm service')]
    values = [[row['implementations'][impl][mode]['timers'][timer]['median'] for impl in implementations]
              for mode,timer,_ in categories]
    maximum = max(value for pair in values for value in pair) * 1.1
    colors = ['#1769aa', '#d47315']
    svg = ['<div class="chart"><svg viewBox="0 0 1000 340" role="img" aria-label="Matched compile time comparison">',
           '<text x="20" y="24" font-size="17">Compilation time (ms): Slang vs ' + esc(reference_name) + '</text>']
    for i,implementation in enumerate(implementations):
        svg.append(f'<text x="{510+i*170}" y="24" fill="{colors[i]}">{esc('Slang' if i == 0 else reference_name)}</text>')
    for index, ((mode,timer,label), pair) in enumerate(zip(categories,values)):
        y = 55 + index*65
        svg.append(f'<text x="12" y="{y+20}" font-size="14">{label}</text>')
        for i,value in enumerate(pair):
            width = value/maximum*650
            samples = row['implementations'][implementations[i]][mode]['timers'][timer]
            svg.append(f'<rect x="160" y="{y+i*24}" width="{width:.2f}" height="19" fill="{colors[i]}"><title>'
                       f'{esc(implementations[i])}: {value:.3f} ms; MAD {samples["relative_mad"]:.1%}; '
                       f'{len(samples["samples"])} samples</title></rect><text x="{166+width:.2f}" y="{y+i*24+15}" font-size="13">{value:.3f}</text>')
    svg.append('</svg></div>')
    body=''.join(svg)+'<table><tr><th>Boundary</th><th>Slang ms</th><th>Reference ms</th><th>Slang / reference</th><th>MAD Slang / reference</th></tr>'
    for (mode,timer,label),pair in zip(categories,values):
        spreads=[row['implementations'][impl][mode]['timers'][timer]['relative_mad'] for impl in implementations]
        body+=f'<tr><td>{label}</td><td>{pair[0]:.3f}</td><td>{pair[1]:.3f}</td><td>{pair[0]/pair[1]:.2f}×</td><td>{spreads[0]:.1%} / {spreads[1]:.1%}</td></tr>'
    body += '</table>'
    if any(row['implementations'][impl][mode]['timers'][timer]['relative_mad'] > 0.05
           for impl in implementations for mode,timer,_ in categories):
        body += '<p class="note">Some samples have more than 5% relative MAD. Treat small ratio differences as inconclusive; process-start wall time includes scheduler and startup variability.</p>'
    return body


def write_reports(root, output, page):
    """Publish completed studies and return subtest sections for the main report."""
    sections={}
    body=('<p>Repeated, interleaved Slang vs NVRTC/DXC compilation of the six sensitive workloads. '
          'Cold means a fresh process/compiler context; warm uses a resident compiler context with fresh compilation requests. '
          'OS file caches are not flushed. Command timings use the same benchmark harness, not stock slangc/nvcc/dxc. '
          'Cold command includes startup and teardown; warm service includes IPC and file I/O. '
          'API timing includes source-to-output work and request cleanup, excluding source/output file I/O and GPU JIT. '
          'Ratios above 1 mean Slang took longer. MAD is sample dispersion, not a confidence interval.</p>')
    for path in sorted(Path(root).glob('compile-comparisons/*/results.json'), reverse=True):
        data=json.loads(path.read_text(encoding='utf-8'))
        if data.get('schema_version') not in (1, 2) or not data.get('complete'): continue
        if data['schema_version'] == 2 and data.get('measurement_mode') != 'lean_comparison': continue
        mode = 'Lean compiler comparison (no phase logging)' if data['schema_version'] == 2 else 'Legacy comparison (successful diagnostics processed)'
        label=path.parent.name
        stamp=datetime.datetime.fromtimestamp(data['created_unix'],datetime.timezone.utc).isoformat()
        raw='compile-study-'+label+'.json'
        shutil.copyfile(path, output/raw)
        context=(f'<h3>Matched cold/warm compilation</h3><h4>{esc(mode)}</h4><p>Study {esc(label)} · {esc(stamp)} · Slang {esc(data["compiler"])} · '
                 f'{esc(data["environment"]["host"])} · {data["policy"]["samples"]*data["policy"]["rounds"]} samples per condition. '
                 f'<a href="{esc(raw)}">Raw measurements and toolchain hashes</a></p>')
        body+='<h2>'+esc(label)+'</h2>'+context
        body+='<p>API median milliseconds, shown as Slang / reference. Both cold and warm runs compile fresh source; cold also initializes the compiler.</p>'
        body+='<table><tr><th>Workload</th><th>CUDA cold</th><th>CUDA warm</th><th>HLSL cold</th><th>HLSL warm</th></tr>'
        by_case={}
        for row in data['cases']:
            by_case.setdefault(row['case'],{})[row['backend']]=row
        for name,backends in by_case.items():
            body+='<tr><td>'+esc(name.removeprefix('sensitive_'))+'</td>'
            for backend in ['cuda','d3d12']:
                for mode in ['cold','warm']:
                    row=backends.get(backend)
                    if row and all(v.get('validated') for impl in row['implementations'].values() for v in impl.values()):
                        slang=row['implementations']['slang'][mode]['timers']['api_ms']['median']
                        reference=row['implementations'][row['reference']][mode]['timers']['api_ms']['median']
                        body+=f'<td>{slang:.2f} / {reference:.2f} ({slang/reference:.2f}×)</td>'
                    else:
                        body+='<td>Unavailable</td>'
            body+='</tr>'
        body+='</table>'
        for row in data['cases']:
            if not all(v.get('validated') for impl in row['implementations'].values() for v in impl.values()):
                continue
            plot=comparison(row)
            body+=f'<h3>{esc(row["case"])} / {esc(row["backend"])}</h3>'+plot
            sections.setdefault((row['case'],row['backend']),[]).append(context+plot)
    profiles, profile_link = write_profiles(root, output, page)
    for key, values in profiles.items():
        sections.setdefault(key, []).extend(values)
    body += profile_link
    if not sections: return {}, ''
    page(output/'compile-comparisons.html','Matched cold/warm compilation',body)
    return sections, '<p><a href="compile-comparisons.html">Slang vs CUDA/HLSL: matched cold/warm compile measurements</a></p>' + profile_link


def profile_plot(runs, label):
    """Use compile-perf's exclusive phase buckets, including unnamed residuals."""
    return '<div class="chart">' + render_stacked_svg(runs, label, 'median', sort_by_time=False) + '</div>'


def write_profiles(root, output, page):
    """Publish instrumented profiles separately, never as compiler race totals."""
    sections = {}
    explanation = ('<p>Separate instrumented Slang CLI runs. Stacked slices sum to compileInner, '
                   'not process wall time or lean API time. Nested timers are allocated exclusively '
                   'with the same buckets as compile-perf; unnamed work appears as self/residual. '
                   'Initialization outside compileInner is excluded; generateOutput self can include downstream compiler work. '
                   'Do not compare these totals with the lean compiler ratios. Detailed and coarse '
                   'timer schemas are labeled separately.</p>')
    body = explanation
    for path in sorted(Path(root).glob('compile-profiles/*/results.json'), reverse=True):
        data = json.loads(path.read_text(encoding='utf-8'))
        if (data.get('schema_version') != 1 or not data.get('complete') or
                data.get('measurement_mode') != 'slang_phase_profile'):
            continue
        label = path.parent.name
        raw = 'compile-profile-' + label + '.json'
        shutil.copyfile(path, output / raw)
        context = (f'<h4>Slang phase profiling: {esc(label)}</h4><p>{esc(data["compiler"])} · '
                   f'{esc(data["environment"]["host"])} · <a href="{esc(raw)}">Raw profile data</a></p>')
        body += context
        for row in data['cases']:
            run = row['run']
            if not run.get('ok') or not run.get('timers', {}).get('compileInner'):
                continue
            timers = {key: value['median'] for key, value in run['timers'].items() if value}
            plot = profile_plot([(row['case'].removeprefix('sensitive_'), run['size'], timers)],
                                row['backend'] + ' / ' + run['timer_schema'])
            body += plot
            sections.setdefault((row['case'], row['backend']), []).append(context + explanation + plot)
    if not sections:
        return {}, ''
    page(output / 'compile-profiles.html', 'Slang compiler phase profiles', body)
    return sections, '<p><a href="compile-profiles.html">Slang compiler phases: separate stacked profiles</a></p>'
